#ifndef AUDIO_DECODER_H
#define AUDIO_DECODER_H

#include <atomic>
#include <thread>

#include "../common/FrameQueue.hpp"
#include "../common/PacketQueue.hpp"

extern "C" {
#include <libavcodec/avcodec.h>
}

class AudioDecoder {
   private:
    PacketQueue* packet_queue_ = nullptr;
    FrameQueue*  frame_queue_  = nullptr;

    AVCodecContext* codec_ctx_ = nullptr;
    const AVCodec*  codec_     = nullptr;

    std::thread       decode_thread_;
    std::atomic<bool> is_stop_{false};

    void DecodeLoop();

   public:
    AudioDecoder(PacketQueue* packet_queue, FrameQueue* frame_queue);

    ~AudioDecoder();

    bool Init(AVCodecParameters* codec_params);
    void Start();
    void Stop();
};

#endif
