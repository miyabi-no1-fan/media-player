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
#include <cstdint>
#include <vulkan/vulkan.hpp>

#include "renderer.hpp"
#include "textures.hpp"
#include "textures/progress_bar/bar.hpp"
#include "textures/progress_bar/progress.hpp"

namespace aglea {

class ProgressBar : public Texture {
    Progress progress;
    Bar bar;

   public:
    ProgressBar(Renderer& renderer) : progress(renderer), bar(renderer) {}

    void init() override {
        progress.init();
        bar.init();
    }

    void update(float progress, bool should_hide, std::uint32_t i) {
        this->progress.update(progress, should_hide, i);
        bar.update(should_hide, i);
    }

    void pre(const vk::UniqueCommandBuffer& cmd, std::uint32_t i) override {
        progress.pre(cmd, i);
        bar.pre(cmd, i);
    }

    void draw(const vk::UniqueCommandBuffer& cmd, std::uint32_t i) override {
        progress.draw(cmd, i);
        bar.draw(cmd, i);
    }
};

}  // namespace aglea