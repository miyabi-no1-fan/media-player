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
#include <aglea/buffer.hpp>
#include <aglea/descriptors.hpp>
#include <aglea/device.hpp>
#include <aglea/matrix.hpp>
#include <aglea/object.hpp>
#include <aglea/render_system.hpp>
#include <aglea/renderer.hpp>
#include <aglea/swap_chain.hpp>
#include <array>
#include <cstdint>
#include <vulkan/vulkan.hpp>

class UiRenderSystem {
    class ProgressBar {
        std::array<aglea::Buffer, aglea::SwapChain::MAX_FRAMES_IN_FLIGHT> ubo_buffer;
        aglea::DescriptorSetLayout descriptor_set_layout;
        std::array<vk::UniqueDescriptorSet, aglea::SwapChain::MAX_FRAMES_IN_FLIGHT> descriptor_set;
        aglea::RenderSystem render_system;

        aglea::Object::Map objects;
        aglea::Object::Id progress_bar_object_id;

        struct Ubo {
            float progress;
            std::uint32_t should_hide;
        };

       public:
        ProgressBar(const aglea::Device& device, const vk::UniqueRenderPass& render_pass,
                    const aglea::DescriptorPool& descriptor_pool);
        void render(aglea::Renderer& renderer, float progress, bool should_hide);
    } progress_bar;

    class Background {
        std::array<aglea::Buffer, aglea::SwapChain::MAX_FRAMES_IN_FLIGHT> ubo_buffer;
        aglea::DescriptorSetLayout descriptor_set_layout;
        std::array<vk::UniqueDescriptorSet, aglea::SwapChain::MAX_FRAMES_IN_FLIGHT> descriptor_set;
        aglea::RenderSystem render_system;

        aglea::Object::Map objects;
        aglea::Object::Id background_object_id;

        struct Ubo {
            std::uint32_t should_hide;
        };

       public:
        Background(const aglea::Device& device, const vk::UniqueRenderPass& render_pass,
                   const aglea::DescriptorPool& descriptor_pool);
        void render(aglea::Renderer& renderer, bool should_hide);
    } background;

    float progress = 0.0;
    bool should_hide = false;

   public:
    UiRenderSystem(const aglea::Device& device, const vk::UniqueRenderPass& render_pass,
                   const aglea::DescriptorPool& descriptor_pool);

    // after begin render pass
    void render(aglea::Renderer& renderer, float progress, bool should_hide);

    bool should_render(float progress, bool should_hide) const {
        if (should_hide && this->should_hide) return false;
        if (should_hide != this->should_hide || progress != this->progress) return true;
        return false;
    }
};
