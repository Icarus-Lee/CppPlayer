#ifndef DEMUXER_H
#define DEMUXER_H

#include <atomic>
#include <string>
#include <thread>

#include "../common/PacketQueue.hpp"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

class Demuxer {
   private:
    std::string  video_path_;
    PacketQueue* video_packet_queue_ = nullptr;
    PacketQueue* audio_packet_queue_ = nullptr;

    AVFormatContext* format_ctx_         = nullptr;
    int              video_stream_index_ = -1;
    int              audio_stream_index_ = -1;

    std::thread       demux_thread_;
    std::atomic<bool> is_stop_{false};

    void DemuxLoop();

   public:
    Demuxer(const std::string& video_path, PacketQueue* video_queue, PacketQueue* audio_queue);

    ~Demuxer();

    bool Init();
    void Start();
    void Stop();

    AVCodecParameters* GetVideoCodecParameters();
    AVCodecParameters* GetAudioCodecParameters();
};

#endif
