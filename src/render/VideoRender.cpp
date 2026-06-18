#include "VideoRender.h"

#include <iostream>
#include <thread>

VideoRender::VideoRender(FrameQueue* frame_queue) : frame_queue_(frame_queue) {}

VideoRender::~VideoRender() {
    if (texture_) SDL_DestroyTexture(texture_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    SDL_Quit();
    std::cout << "[VideoRender] Success: Video render window destroyed." << std::endl;
}

bool VideoRender::Init(int width, int height) {
    video_width_  = width;
    video_height_ = height;

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "[VideoRender] Error: Could not initialize SDL video subsystem." << std::endl;
        return false;
    }

    // 强制限制在一个优雅的 720P 桌面窗口，严禁盲目进入强制全屏
    window_ = SDL_CreateWindow("GeekPlayer v1.0", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               1280, 720,
                               // 🚀 核心：允许窗口自由缩放，完美兼容 Windows 物理系统缩放
                               SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);

    if (!window_) {
        std::cerr << "[VideoRender] Error: Could not create SDL window." << std::endl;
        return false;
    }

    renderer_ =
        SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        std::cerr << "[VideoRender] Error: Could not create accelerated renderer." << std::endl;
        return false;
    }

    texture_ = SDL_CreateTexture(renderer_,
                                 SDL_PIXELFORMAT_IYUV,  // 对应标准的 AV_PIX_FMT_YUV420P
                                 SDL_TEXTUREACCESS_STREAMING, video_width_, video_height_);

    if (!texture_) {
        std::cerr << "[VideoRender] Error: Could not create streaming texture." << std::endl;
        return false;
    }

    std::cout << "[VideoRender] Success: Video render hall window established." << std::endl;
    return true;
}

void VideoRender::RenderLoop() {
    std::cout << "[VideoRender Loop] Main thread took over GPU rendering event loop." << std::endl;
    SDL_Event event;
    bool      is_quit = false;

    while (!is_quit) {
        // 核心：无条件拉取 Windows UI 消息队列，彻底免除未响应隐患
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                is_quit = true;
                break;
            }
        }

        if (is_quit) {
            break;
        }

        AVFrame* frame = nullptr;
        if (!frame_queue_->pop(frame)) {
            // 如果仓库暂时缺货，休眠 10ms，防止主线程强推 CPU 造成死锁挂起
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        // 硬件贴图大搬运
        SDL_UpdateYUVTexture(texture_, nullptr, frame->data[0], frame->linesize[0],  // Y
                             frame->data[1], frame->linesize[1],                     // U
                             frame->data[2], frame->linesize[2]                      // V
        );

        av_frame_free(&frame);  // 压榨完像素体价值后当场火化

        SDL_RenderClear(renderer_);
        SDL_RenderCopy(renderer_, texture_, nullptr, nullptr);
        SDL_RenderPresent(renderer_);  // GPU 垂直同步冲洗翻页
    }
    std::cout << "[VideoRender Loop] Video rendering event loop exited." << std::endl;
}
