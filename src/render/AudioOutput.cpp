#include "AudioOutput.h"

#include <iostream>

AudioOutput::AudioOutput(FrameQueue* frame_queue) : frame_queue_(frame_queue) {}

AudioOutput::~AudioOutput() { Stop(); }

bool AudioOutput::Init(AVCodecParameters* audio_params) {
    if (SDL_Init(SDL_INIT_AUDIO) < 0) {
        std::cerr << "[AudioOutput] Error: Could not initialize SDL audio subsystem." << std::endl;
        return false;
    }

    SDL_AudioSpec wanted_spec;
    SDL_AudioSpec actual_spec;
    SDL_memset(&wanted_spec, 0, sizeof(wanted_spec));

    wanted_spec.freq     = target_sample_rate_;
    wanted_spec.format   = AUDIO_S16SYS;
    wanted_spec.channels = 2;
    wanted_spec.samples  = 1024;
    wanted_spec.callback = AudioOutput::SDL2AudioCallbackBridge;
    wanted_spec.userdata = this;

    audio_device_id_ = SDL_OpenAudioDevice(nullptr, 0, &wanted_spec, &actual_spec, 0);
    if (audio_device_id_ == 0) {
        std::cerr << "[AudioOutput] Error: Could not open system audio device." << std::endl;
        return false;
    }

    AVChannelLayout out_ch_layout;
    av_channel_layout_default(&out_ch_layout, 2);

    int ret =
        swr_alloc_set_opts2(&swr_ctx_, &out_ch_layout, target_sample_fmt_, target_sample_rate_,
                            &(audio_params->ch_layout), (AVSampleFormat)audio_params->format,
                            audio_params->sample_rate, 0, nullptr);

    av_channel_layout_uninit(&out_ch_layout);

    if (ret < 0 || !swr_ctx_ || swr_init(swr_ctx_) < 0) {
        std::cerr << "[AudioOutput] Error: Resampling conversion engine initialization failed."
                  << std::endl;
        return false;
    }

    converted_buffer_capacity_ = 256 * 1024;
    converted_buffer_          = new uint8_t[converted_buffer_capacity_];

    std::cout << "[AudioOutput] Success: Audio hardware terminal initialized." << std::endl;
    return true;
}

void AudioOutput::Start() {
    if (audio_device_id_ > 0) {
        SDL_PauseAudioDevice(audio_device_id_, 0);  // 硬件声卡正式放音起跑
        std::cout << "[AudioOutput] Success: Audio hardware playback unpaused." << std::endl;
    }
}

void AudioOutput::Stop() {
    if (audio_device_id_ > 0) {
        SDL_PauseAudioDevice(audio_device_id_, 1);
        SDL_CloseAudioDevice(audio_device_id_);
        audio_device_id_ = 0;
    }
    if (swr_ctx_) {
        swr_free(&swr_ctx_);
        swr_ctx_ = nullptr;
    }
    if (converted_buffer_) {
        delete[] converted_buffer_;
        converted_buffer_ = nullptr;
    }
    if (current_rendering_frame_) {
        av_frame_free(&current_rendering_frame_);
        current_rendering_frame_ = nullptr;
    }
    std::cout << "[AudioOutput] Success: Audio hardware terminal stopped." << std::endl;
}

void AudioOutput::SDL2AudioCallbackBridge(void* userdata, uint8_t* stream, int len) {
    static_cast<AudioOutput*>(userdata)->AudioCallback(stream, len);
}

void AudioOutput::AudioCallback(uint8_t* stream, int len) {
    SDL_memset(stream, 0, len);
    int stream_filled_bytes = 0;

    while (len > 0) {
        if (current_frame_chunk_remaining_bytes_ <= 0) {
            if (current_rendering_frame_) {
                av_frame_free(&current_rendering_frame_);
                current_rendering_frame_ = nullptr;
            }

            if (!frame_queue_->pop(current_rendering_frame_)) {
                break;
            }

            // 计算重采样转换后的预估样本数
            int dst_nb_samples = av_rescale_rnd(
                swr_get_delay(swr_ctx_, current_rendering_frame_->sample_rate) +
                    current_rendering_frame_->nb_samples,
                target_sample_rate_, current_rendering_frame_->sample_rate, AV_ROUND_UP);

            int converted_samples = swr_convert(swr_ctx_, &converted_buffer_, dst_nb_samples,
                                                (const uint8_t**)current_rendering_frame_->data,
                                                current_rendering_frame_->nb_samples);

            if (converted_samples < 0) {
                continue;
            }

            // 每一个双声道16位采样点占用 2 * 2 = 4 字节
            current_frame_chunk_remaining_bytes_ = converted_samples * 2 * 2;
            current_frame_chunk_ptr_             = converted_buffer_;
        }

        int copy_len = (current_frame_chunk_remaining_bytes_ > len)
                           ? len
                           : current_frame_chunk_remaining_bytes_;
        SDL_MixAudioFormat(stream + stream_filled_bytes, current_frame_chunk_ptr_, AUDIO_S16SYS,
                           copy_len, SDL_MIX_MAXVOLUME);

        stream_filled_bytes += copy_len;
        current_frame_chunk_ptr_ += copy_len;
        current_frame_chunk_remaining_bytes_ -= copy_len;
        len -= copy_len;
    }
}
