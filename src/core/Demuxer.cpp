#include "Demuxer.h"

#include <iostream>

Demuxer::Demuxer(const std::string& video_path, PacketQueue* video_queue,
                 PacketQueue* audio_queue)
    : video_path_(video_path),
      video_packet_queue_(video_queue),
      audio_packet_queue_(audio_queue) {}

Demuxer::~Demuxer() { Stop(); }

bool Demuxer::Init() {
    format_ctx_ = avformat_alloc_context();
    if (!format_ctx_) {
        std::cerr << "[Demuxer] Error: Could not allocate format context." << std::endl;
        return false;
    }

    if (avformat_open_input(&format_ctx_, video_path_.c_str(), nullptr, nullptr) < 0) {
        std::cerr << "[Demuxer] Error: Could not open source file: " << video_path_
                  << std::endl;
        return false;
    }

    if (avformat_find_stream_info(format_ctx_, nullptr) < 0) {
        std::cerr << "[Demuxer] Error: Could not find stream information." << std::endl;
        return false;
    }

    for (unsigned int i = 0; i < format_ctx_->nb_streams; i++) {
        if (format_ctx_->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO &&
            video_stream_index_ < 0) {
            video_stream_index_ = i;
        } else if (format_ctx_->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO &&
                   audio_stream_index_ < 0) {
            audio_stream_index_ = i;
        }
    }

    if (video_stream_index_ == -1 && audio_stream_index_ == -1) {
        std::cerr << "[Demuxer] Error: Could not find any video or audio stream." << std::endl;
        return false;
    }

    std::cout << "[Demuxer] Success: Demuxer workspace established. Video index: "
              << video_stream_index_ << ", Audio index: " << audio_stream_index_ << std::endl;
    return true;
}

void Demuxer::Start() {
    is_stop_      = false;
    demux_thread_ = std::thread(&Demuxer::DemuxLoop, this);
    std::cout << "[Demuxer] Success: Demux thread spawned." << std::endl;
}

void Demuxer::Stop() {
    is_stop_ = true;
    if (demux_thread_.joinable()) {
        demux_thread_.join();
    }
    if (format_ctx_) {
        avformat_close_input(&format_ctx_);
        format_ctx_ = nullptr;
    }
    std::cout << "[Demuxer] Success: Demux thread safely stopped." << std::endl;
}

void Demuxer::DemuxLoop() {
    std::cout << "[Demuxer Loop] Background packet parsing loop started." << std::endl;

    while (!is_stop_) {
        // 容量控制: 限制压缩包缓冲区过度堆积
        if (video_packet_queue_->size() > 50 || audio_packet_queue_->size() > 50) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        AVPacket* pkt = av_packet_alloc();
        int       ret = av_read_frame(format_ctx_, pkt);

        if (ret < 0) {
            av_packet_free(&pkt);
            if (ret == AVERROR_EOF) {
                std::cout << "[Demuxer Loop] End of file reached." << std::endl;
                break;
            }
            std::cerr << "[Demuxer Loop] Error reading packet." << std::endl;
            break;
        }

        if (pkt->stream_index == video_stream_index_) {
            if (!video_packet_queue_->push(pkt)) {
                av_packet_free(&pkt);
            }
        } else if (pkt->stream_index == audio_stream_index_) {
            if (!audio_packet_queue_->push(pkt)) {
                av_packet_free(&pkt);
            }
        } else {
            av_packet_free(&pkt);
        }
    }
    std::cout << "[Demuxer Loop] Background packet parsing loop exited." << std::endl;
}

AVCodecParameters* Demuxer::GetVideoCodecParameters() {
    if (video_stream_index_ >= 0) {
        return format_ctx_->streams[video_stream_index_]->codecpar;
    }
    return nullptr;
}

AVCodecParameters* Demuxer::GetAudioCodecParameters() {
    if (audio_stream_index_ >= 0) {
        return format_ctx_->streams[audio_stream_index_]->codecpar;
    }
    return nullptr;
}
