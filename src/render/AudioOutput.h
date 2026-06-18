#ifndef AUDIO_OUTPUT_H
#define AUDIO_OUTPUT_H

#include <SDL2/SDL.h>

#include "../common/FrameQueue.hpp"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
}

class AudioOutput {
   private:
    FrameQueue*       frame_queue_     = nullptr;
    SDL_AudioDeviceID audio_device_id_ = 0;

    SwrContext* swr_ctx_                   = nullptr;
    uint8_t*    converted_buffer_          = nullptr;
    size_t      converted_buffer_capacity_ = 0;

    int                 target_sample_rate_ = 44100;
    enum AVSampleFormat target_sample_fmt_  = AV_SAMPLE_FMT_S16;

    // 针对 SDL2 硬件驱动的回调缓冲区中转逻辑
    uint8_t* current_frame_chunk_ptr_             = nullptr;
    int      current_frame_chunk_remaining_bytes_ = 0;
    AVFrame* current_rendering_frame_             = nullptr;

    void AudioCallback(uint8_t* stream, int len);

   public:
    AudioOutput(FrameQueue* frame_queue);

    ~AudioOutput();

    bool Init(AVCodecParameters* audio_params);
    void Start();
    void Stop();

    static void SDL2AudioCallbackBridge(void* userdata, uint8_t* stream, int len);
};

#endif
