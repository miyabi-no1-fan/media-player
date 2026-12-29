/*
    media-player
    Copyright (C) 2026  miyabi-no1-fan

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
#pragma once
#include <aglea.hpp>
#include <cstdint>
#include <string>

#include "assets.hpp"
#include "controller.hpp"
#include "decoder.hpp"
#include "state.hpp"
#include "ui_render_system.hpp"
#include "video_render_system.hpp"

class Video {
    std::int64_t frame_time_us;
    std::int64_t duration_us;
    aglea::mat2x2 transformation = aglea::mat2x2::identity();

    bool has_video = false;
    bool should_render_anyway = false;
    UniqueAVFrame pending_frame = nullptr;

    aglea::Window window;
    aglea::Device device;
    aglea::Renderer renderer;
    aglea::DescriptorPool descriptor_pool;
    Assets assets;
    VideoRenderSystem video_render_system;
    UiRenderSystem ui_render_system;

    VideoState state;

    Controller controller;

   public:
    Video(double fps, std::int64_t duration_us, const std::string& name,
          aglea::mat2x2 transformation, bool has_video)
        : frame_time_us(static_cast<std::int64_t>(static_cast<double>(AV_TIME_BASE) /
                                                  ((std::isnan(fps) || fps < 60.0) ? 60.0 : fps))),
          duration_us(duration_us),
          transformation(transformation),
          has_video(has_video),
          window(1280, 720, name,
                 static_cast<double>(frame_time_us) / static_cast<double>(AV_TIME_BASE)),
          device(window),
          renderer(window, device),
          descriptor_pool(aglea::DescriptorPool::Builder()
                              .set_max_sets(aglea::SwapChain::MAX_FRAMES_IN_FLIGHT * 4)
                              .add_pool_size(vk::DescriptorType::eUniformBuffer,
                                             aglea::SwapChain::MAX_FRAMES_IN_FLIGHT * 3)
                              .add_pool_size(vk::DescriptorType::eCombinedImageSampler,
                                             aglea::SwapChain::MAX_FRAMES_IN_FLIGHT * 3)
                              .build(&device)),
          assets(),
          video_render_system(&device, renderer.render_pass(), descriptor_pool, assets),
          ui_render_system(device, renderer.render_pass(), descriptor_pool, assets),
          controller(window, state, [this](auto v) { seek(v); }, duration_us) {}

    ~Video() { device.get_logical_device()->waitIdle(); }

    Video(const Video&) = delete;
    Video& operator=(const Video&) = delete;
    Video(Video&&) = delete;
    Video& operator=(Video&&) = delete;

    void play();
    bool should_close() { return window.should_close(); }

   private:
    bool render();
    void seek(std::int64_t target_us);
};
