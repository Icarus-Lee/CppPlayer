#ifndef AV_SYNC_H
#define AV_SYNC_H

#include <chrono>
#include <thread>

extern "C" {
#include <libavutil/avutil.h>
#include <libavutil/rational.h>
}

class AVSync {
   private:
    std::chrono::steady_clock::time_point start_time_;
    bool                                  is_initialized_ = false;

   public:
    AVSync()  = default;
    ~AVSync() = default;

    // 🚀 以音频声卡放音开始的一瞬间，锚定系统绝对物理时钟
    void InitClock() {
        start_time_     = std::chrono::steady_clock::now();
        is_initialized_ = true;
    }

    // 获取从开播到现在流逝的真实物理时间(秒)
    double GetCurrentSystemTime() {
        if (!is_initialized_) return 0.0;
        auto                          now     = std::chrono::steady_clock::now();
        std::chrono::duration<double> elapsed = now - start_time_;
        return elapsed.count();
    }

    // 🚀 第七章经典核心: 刹车/追赶制动时钟控制算法
    void SynchronizeVideo(double frame_pts, AVRational time_base) {
        if (!is_initialized_) return;

        // 将 FFmpeg 内部的 pts 刻度物理换算成秒
        double video_current_ts  = frame_pts * av_q2d(time_base);
        double system_current_ts = GetCurrentSystemTime();

        // 计算视频帧和绝对物理时钟的轴差
        double delay = video_current_ts - system_current_ts;

        if (delay > 0.0) {
            // 🎬 画面走快了: 视频解码和贴图太超前，主线程原地踩刹车死等
            if (delay > 1.0) delay = 1.0;  // 阈值保护: 防止死等超过1秒
            int sleep_ms = static_cast<int>(delay * 1000.0);
            std::this_thread::sleep_for(std::chrono::milliseconds(sleep_ms));
        }
        // 如果 delay <= 0.0，说明画面已经落后于声音，主线程拒绝睡觉，一路绿灯疯狂贴图赶超进度
    }
};

#endif
