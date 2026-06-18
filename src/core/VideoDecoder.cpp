#include "VideoDecoder.h"

#include <iostream>

VideoDecoder::VideoDecoder(PacketQueue* packet_queue, FrameQueue* frame_queue)
    : packet_queue_(packet_queue), frame_queue_(frame_queue) {}

VideoDecoder::~VideoDecoder() { Stop(); }

bool VideoDecoder::Init(AVCodecParameters* codec_params) {
    if (!codec_params) {
        std::cerr << "[VideoDecoder] Error: Invalid codec parameters." << std::endl;
        return false;
    }

    codec_ = avcodec_find_decoder(codec_params->codec_id);
    if (!codec_) {
        std::cerr << "[VideoDecoder] Error: Unsupported video codec." << std::endl;
        return false;
    }

    codec_ctx_ = avcodec_alloc_context3(codec_);
    if (!codec_ctx_) {
        std::cerr << "[VideoDecoder] Error: Could not allocate video codec context."
                  << std::endl;
        return false;
    }

    if (avcodec_parameters_to_context(codec_ctx_, codec_params) < 0) {
        std::cerr << "[VideoDecoder] Error: Could not copy video codec parameters to context."
                  << std::endl;
        return false;
    }

    if (avcodec_open2(codec_ctx_, codec_, nullptr) < 0) {
        std::cerr << "[VideoDecoder] Error: Could not open video codec." << std::endl;
        return false;
    }

    std::cout << "[VideoDecoder] Success: Video decoder initialized. Resolution: "
              << codec_ctx_->width << "x" << codec_ctx_->height << std::endl;
    return true;
}

void VideoDecoder::Start() {
    is_stop_       = false;
    decode_thread_ = std::thread(&VideoDecoder::DecodeLoop, this);
    std::cout << "[VideoDecoder] Success: Video decode thread spawned." << std::endl;
}

void VideoDecoder::Stop() {
    is_stop_ = true;
    if (decode_thread_.joinable()) {
        decode_thread_.join();
    }
    if (codec_ctx_) {
        avcodec_free_context(&codec_ctx_);
        codec_ctx_ = nullptr;
    }
    std::cout << "[VideoDecoder] Success: Video decode thread safely stopped." << std::endl;
}

void VideoDecoder::DecodeLoop() {
    struct SwsContext* sws_ctx = nullptr;
    std::cout << "[VideoDecoder Loop] Background video decoding loop started." << std::endl;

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

            AVFrame* yuv420p_frame = av_frame_alloc();
            yuv420p_frame->format  = AV_PIX_FMT_YUV420P;
            yuv420p_frame->width   = codec_ctx_->width;
            yuv420p_frame->height  = codec_ctx_->height;
            av_frame_get_buffer(yuv420p_frame, 32);

            sws_ctx = sws_getCachedContext(sws_ctx, codec_ctx_->width, codec_ctx_->height,
                                           codec_ctx_->pix_fmt, codec_ctx_->width,
                                           codec_ctx_->height, AV_PIX_FMT_YUV420P,
                                           SWS_BILINEAR, nullptr, nullptr, nullptr);

            sws_scale(sws_ctx, frame->data, frame->linesize, 0, codec_ctx_->height,
                      yuv420p_frame->data, yuv420p_frame->linesize);

            yuv420p_frame->pts = frame->pts;

            av_frame_free(&frame);
            if (!frame_queue_->push(yuv420p_frame)) {
                av_frame_free(&yuv420p_frame);
            }
        }
    }
    if (sws_ctx) {
        sws_freeContext(sws_ctx);
    }
    std::cout << "[VideoDecoder Loop] Background video decoding loop exited." << std::endl;
}
