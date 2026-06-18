#ifndef FRAME_QUEUE_HPP
#define FRAME_QUEUE_HPP

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>

extern "C" {
#include <libavutil/frame.h>
}

class FrameQueue {
   private:
    std::queue<AVFrame*>    queue_;
    std::mutex              mutex_;
    std::condition_variable cv_data_available_;   // 物理通知：有货了
    std::condition_variable cv_space_available_;  // 物理通知：有空位了
    std::atomic<bool>       is_clear_{false};

    // 工业级防爆破阀值：原始帧仓库最多容纳 15 帧，防止内存雪崩
    const size_t max_size_ = 15;

   public:
    FrameQueue() = default;

    ~FrameQueue() { clear(); }

    // 🚀 解码线程把算好的帧塞进仓库
    bool push(AVFrame* frame) {
        if (!frame) return false;

        std::unique_lock<std::mutex> lock(mutex_);

        // 满仓控制：如果仓库爆满了，解码线程必须在原地睡过去，让出 CPU
        while (queue_.size() >= max_size_) {
            if (is_clear_) {
                return false;
            }
            cv_space_available_.wait(lock);
        }

        if (is_clear_) {
            return false;
        }

        queue_.push(frame);
        cv_data_available_.notify_one();  // 通知渲染线程赶紧来提货贴图
        return true;
    }

    // 🚀 渲染/声卡硬件线程来仓库提货发声或贴图
    bool pop(AVFrame*& frame) {
        std::unique_lock<std::mutex> lock(mutex_);

        while (queue_.empty()) {
            if (is_clear_) {
                return false;
            }
            cv_data_available_.wait(lock);  // 没货，渲染线程原地等候
        }

        if (is_clear_) {
            return false;
        }

        frame = queue_.front();
        queue_.pop();

        cv_space_available_.notify_one();  // 腾出了空位，震醒解码线程继续生产品牌像素
        return true;
    }

    // 🚀 毁灭清理
    void clear() {
        std::unique_lock<std::mutex> lock(mutex_);
        is_clear_ = true;

        // 震醒两端睡觉的所有 Worker 线程
        cv_data_available_.notify_all();
        cv_space_available_.notify_all();

        while (!queue_.empty()) {
            AVFrame* frame = queue_.front();
            queue_.pop();
            av_frame_free(&frame);  // 绝对不留任何残渣
        }
    }

    size_t size() {
        std::unique_lock<std::mutex> lock(mutex_);
        return queue_.size();
    }
};

#endif
