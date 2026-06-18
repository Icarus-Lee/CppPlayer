#include "AudioDecoder.h"

#include <iostream>

AudioDecoder::AudioDecoder(PacketQueue* packet_queue, FrameQueue* frame_queue)
    : packet_queue_(packet_queue), frame_queue_(frame_queue) {}

AudioDecoder::~AudioDecoder() { Stop(); }

bool AudioDecoder::Init(AVCodecParameters* codec_params) {
    if (!codec_params) {
        std::cerr << "[AudioDecoder] Error: Invalid codec parameters." << std::endl;
        return false;
    }

    codec_ = avcodec_find_decoder(codec_params->codec_id);
    if (!codec_) {
        std::cerr << "[AudioDecoder] Error: Unsupported audio codec." << std::endl;
        return false;
    }

    codec_ctx_ = avcodec_alloc_context3(codec_);
    if (!codec_ctx_) {
        std::cerr << "[AudioDecoder] Error: Could not allocate audio codec context."
                  << std::endl;
        return false;
    }

    if (avcodec_parameters_to_context(codec_ctx_, codec_params) < 0) {
        std::cerr << "[AudioDecoder] Error: Could not copy audio codec parameters to context."
                  << std::endl;
        return false;
    }

    if (avcodec_open2(codec_ctx_, codec_, nullptr) < 0) {
        std::cerr << "[AudioDecoder] Error: Could not open audio codec." << std::endl;
        return false;
    }

    std::cout << "[AudioDecoder] Success: Audio decoder initialized. Sample Rate: "
              << codec_ctx_->sample_rate
              << "Hz, Channels: " << codec_ctx_->ch_layout.nb_channels << std::endl;
    return true;
}

void AudioDecoder::Start() {
    is_stop_       = false;
    decode_thread_ = std::thread(&AudioDecoder::DecodeLoop, this);
    std::cout << "[AudioDecoder] Success: Audio decode thread spawned." << std::endl;
}

void AudioDecoder::Stop() {
    is_stop_ = true;
    if (decode_thread_.joinable()) {
        decode_thread_.join();
    }
    if (codec_ctx_) {
        avcodec_free_context(&codec_ctx_);
        codec_ctx_ = nullptr;
    }
    std::cout << "[AudioDecoder] Success: Audio decode thread safely stopped." << std::endl;
}

void AudioDecoder::DecodeLoop() {
    std::cout << "[AudioDecoder Loop] Background audio decoding loop started." << std::endl;

    while (!is_stop_) {
        AVPacket* pkt = nullptr;
        if (!packet_queue_->pop(pkt)) {
            break;
        }

        int ret = avcodec_send_packet(codec_ctx_, pkt);
        av_packet_free(&pkt);
        if (ret < 0) {
            continue;
        }

        while (ret >= 0) {
            AVFrame* frame = av_frame_alloc();
            ret            = avcodec_receive_frame(codec_ctx_, frame);

            if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
                av_frame_free(&frame);
                break;
            }

            if (!frame_queue_->push(frame)) {
                av_frame_free(&frame);
            }
        }
    }
    std::cout << "[AudioDecoder Loop] Background audio decoding loop exited." << std::endl;
}
