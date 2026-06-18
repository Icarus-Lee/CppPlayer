#ifndef VIDEO_RENDER_H
#define VIDEO_RENDER_H

#include <SDL2/SDL.h>

#include "../common/FrameQueue.hpp"

extern "C" {
#include <libavutil/frame.h>
}

class VideoRender {
   private:
    FrameQueue*   frame_queue_ = nullptr;
    SDL_Window*   window_      = nullptr;
    SDL_Renderer* renderer_    = nullptr;
    SDL_Texture*  texture_     = nullptr;

    int video_width_  = 0;
    int video_height_ = 0;

   public:
    VideoRender(FrameQueue* frame_queue);

    ~VideoRender();

    bool Init(int width, int height);
    void RenderLoop();
};

#endif
