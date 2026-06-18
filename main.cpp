#include <iostream>
#include <string>

#include "src/common/FrameQueue.hpp"
#include "src/common/PacketQueue.hpp"
#include "src/core/AudioDecoder.h"
#include "src/core/Demuxer.h"
#include "src/core/VideoDecoder.h"
#include "src/render/AudioOutput.h"
#include "src/render/VideoRender.h"

// 🚀 核心核反应堆物理强拆: 轰碎 SDL2 对入口 main
// 的篡改宏，强行把全局控制权还给标准的 int main()
#ifdef main
#undef main
#endif

int main(int argc, char* argv[]) {
    std::cout << "========================================================" << std::endl;
    std::cout << " Welcome to Modern High-Concurrency C++ Multimedia Engine " << std::endl;
    std::cout << "========================================================" << std::endl;

    // 1. 物理检查输入源投喂情况
    std::string video_path = "test_movie.mp4";  // 默认测试预设
    if (argc > 1) {
        video_path = argv[1];  // 接受命令行输入路径
    }
    std::cout << "[Main Context] Target media file path: " << video_path << std::endl;

    // 2. 物理孵化四大中转无锁/防雪崩中转仓库
    PacketQueue* video_packet_queue = new PacketQueue();
    PacketQueue* audio_packet_queue = new PacketQueue();
    FrameQueue*  video_frame_queue  = new FrameQueue();
    FrameQueue*  audio_frame_queue  = new FrameQueue();

    // 3. 构建全流水线实体
    Demuxer*      demuxer = new Demuxer(video_path, video_packet_queue, audio_packet_queue);
    VideoDecoder* video_decoder = new VideoDecoder(video_packet_queue, video_frame_queue);
    AudioDecoder* audio_decoder = new AudioDecoder(audio_packet_queue, audio_frame_queue);
    AudioOutput*  audio_output  = new AudioOutput(audio_frame_queue);
    VideoRender*  video_render  = new VideoRender(video_frame_queue);

    // 4. 全线大合围初始化
    if (!demuxer->Init()) {
        std::cerr << "[Main Error] Fatal: Demuxer initialization failed." << std::endl;
        return -1;
    }

    if (!video_decoder->Init(demuxer->GetVideoCodecParameters())) {
        std::cerr << "[Main Error] Fatal: Video decoder initialization failed." << std::endl;
        return -1;
    }

    if (!audio_decoder->Init(demuxer->GetAudioCodecParameters())) {
        std::cerr << "[Main Error] Fatal: Audio decoder initialization failed." << std::endl;
        return -1;
    }

    if (!audio_output->Init(demuxer->GetAudioCodecParameters())) {
        std::cerr << "[Main Error] Fatal: Audio hardware terminal "
                     "initialization failed."
                  << std::endl;
        return -1;
    }

    // 物理捕捉流参数用以拉起渲染大厅
    AVCodecParameters* v_params = demuxer->GetVideoCodecParameters();
    if (!video_render->Init(v_params->width, v_params->height)) {
        std::cerr << "[Main Error] Fatal: Video render hall window creation failed."
                  << std::endl;
        return -1;
    }

    // 5. 鸣枪起跑: 闪退式异步拉起所有后台 Worker 线程
    std::cout << ">>> Activating background multi-threaded pipelines..." << std::endl;
    demuxer->Start();
    video_decoder->Start();
    audio_decoder->Start();
    audio_output->Start();  // 硬件声卡正式轰鸣放音

    // 6. 主线程强行接管显卡窗口，轰鸣进入 GPU 贴图死循环事件泵
    std::cout << ">>> Main thread successfully took over UI thread. Render "
                 "Loop active."
              << std::endl;
    video_render->RenderLoop();

    // 7. 🚀 第八章最高荣耀: 当用户点击窗口 X 关闭时，物理激活全网安全大撤退机制
    // (Tear-Down)
    std::cout << ">>> Termination signal captured. Initializing industrial "
                 "tear-down workflow..."
              << std::endl;

    // A. 斩断输送带，强制释放所有卡在 pop/push 睡觉的子线程
    video_packet_queue->clear();
    audio_packet_queue->clear();
    video_frame_queue->clear();
    audio_frame_queue->clear();

    // B. 安全回收后台各路 Worker 线程生命周期
    demuxer->Stop();
    video_decoder->Stop();
    audio_decoder->Stop();
    audio_output->Stop();

    // C. 物理释放堆内存，彻底杜绝内存泄漏
    delete video_render;
    delete audio_output;
    delete audio_decoder;
    delete video_decoder;
    delete demuxer;

    delete audio_frame_queue;
    delete video_frame_queue;
    delete audio_packet_queue;
    delete video_packet_queue;

    std::cout << "========================================================" << std::endl;
    std::cout << " Success: Multithreaded core safely destroyed. Clean exit! " << std::endl;
    std::cout << "========================================================" << std::endl;

    return 0;
}
