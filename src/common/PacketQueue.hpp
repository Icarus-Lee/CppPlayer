#ifndef PACKET_QUEUE_HPP
#define PACKET_QUEUE_HPP

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>

extern "C" {
#include <libavformat/avformat.h>
}

class PacketQueue {
   private:
    std::queue<AVPacket*>   queue_;
    std::mutex              mutex_;
    std::condition_variable cv_;
    std::atomic<bool>       is_clear_{false};

   public:
    PacketQueue() = default;

    ~PacketQueue() { clear(); }

    // 🚀 安全塞入压缩包：由 Demuxer 线程高频调用
    bool push(AVPacket* pkt) {
        if (!pkt) return false;

        std::unique_lock<std::mutex> lock(mutex_);
        if (is_clear_) {
            return false;
        }

        queue_.push(pkt);
        cv_.notify_one();  // 物理震醒卡在 pop 里的解码线程
        return true;
    }

    // 🚀 安全捞出压缩包：由 Video/Audio 解码子线程高频调用
    bool pop(AVPacket*& pkt) {
        std::unique_lock<std::mutex> lock(mutex_);

        while (queue_.empty()) {
            if (is_clear_) {
                return false;  // 如果拉响撤退警报，立刻空手过关退出
            }
            cv_.wait(lock);  // 仓库空了，线程优雅地碎过去
        }

        if (is_clear_) {
            return false;
        }

        pkt = queue_.front();
        queue_.pop();
        return true;
    }

    // 🚀 第八章最高军令：全网两阶段安全大撤退
    void clear() {
        std::unique_lock<std::mutex> lock(mutex_);
        is_clear_ = true;
        cv_.notify_all();  // 1. 强行广播震醒所有卡在 wait() 睡觉的线程！

        // 2. 彻底焚烧清理仓库里残留的压缩包，防止内存泄漏
        while (!queue_.empty()) {
            AVPacket* pkt = queue_.front();
            queue_.pop();
            av_packet_free(&pkt);  // 释放 FFmpeg C 结构体肉体
        }
    }

    size_t size() {
        std::unique_lock<std::mutex> lock(mutex_);
        return queue_.size();
    }
};

#endif
