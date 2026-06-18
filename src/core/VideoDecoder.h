#ifndef VIDEO_DECODER_H
#define VIDEO_DECODER_H

#include <atomic>
#include <thread>

#include "../common/FrameQueue.hpp"
#include "../common/PacketQueue.hpp"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
}

class VideoDecoder {
   private:
    PacketQueue* packet_queue_ = nullptr;
    FrameQueue*  frame_queue_  = nullptr;

    AVCodecContext* codec_ctx_ = nullptr;
    const AVCodec*  codec_     = nullptr;

    std::thread       decode_thread_;
    std::atomic<bool> is_stop_{false};

    void DecodeLoop();

   public:
    VideoDecoder(PacketQueue* packet_queue, FrameQueue* frame_queue);

    ~VideoDecoder();

    bool Init(AVCodecParameters* codec_params);
    void Start();
    void Stop();
};

#endif
