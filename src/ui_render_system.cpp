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
#include "ui_render_system.hpp"

#include <aglea/buffer.hpp>
#include <aglea/descriptors.hpp>
#include <aglea/frame_info.hpp>
#include <aglea/object.hpp>
#include <aglea/render_system.hpp>
#include <aglea/swap_chain.hpp>
#include <cstddef>
#include <utility>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "assets.hpp"

UiRenderSystem::UiRenderSystem(const aglea::Device& device, const vk::UniqueRenderPass& render_pass,
                               aglea::DescriptorPool& descriptor_pool)
    : progress_bar(device, render_pass, descriptor_pool),
      background(device, render_pass, descriptor_pool) {}

void UiRenderSystem::render(aglea::Renderer& renderer, float progress, bool should_hide) {
    this->progress = progress;
    this->should_hide = should_hide;
    renderer.letterbox(renderer.get_swap_chain().aspect_ratio());
    background.render(renderer, should_hide);
    progress_bar.render(renderer, progress, should_hide);
}

void UiRenderSystem::ProgressBar::render(aglea::Renderer& renderer, float progress,
                                         bool should_hide) {
    aglea::FrameInfo frame{
        { *descriptor_set.at(renderer.current_frame_index()) },
        renderer.current_command_buffer(),
        objects,
        renderer.current_frame_index(),
    };

    auto ubo = static_cast<Ubo*>(ubo_buffer.at(frame.index).get_mapped_memory());
    ubo->progress = progress;
    ubo->should_hide = should_hide;

    render_system.render(frame);
}

void UiRenderSystem::Background::render(aglea::Renderer& renderer, bool should_hide) {
    aglea::FrameInfo frame{
        { *descriptor_set.at(renderer.current_frame_index()) },
        renderer.current_command_buffer(),
        objects,
        renderer.current_frame_index(),
    };

    auto ubo = static_cast<Ubo*>(ubo_buffer.at(frame.index).get_mapped_memory());
    ubo->should_hide = should_hide;

    render_system.render(frame);
}

UiRenderSystem::ProgressBar::ProgressBar(const aglea::Device& device,
                                         const vk::UniqueRenderPass& render_pass,
                                         aglea::DescriptorPool& descriptor_pool) {
    for (std::size_t i = 0; i < aglea::SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        ubo_buffer.at(i) = aglea::Buffer(
            device, sizeof(Ubo), 1, vk::BufferUsageFlagBits::eUniformBuffer,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        ubo_buffer.at(i).map();
        *static_cast<Ubo*>(ubo_buffer.at(i).get_mapped_memory()) = {};
    }

    descriptor_set_layout = aglea::DescriptorSetLayout::Builder()
                                .add_binding(0, vk::DescriptorType::eUniformBuffer,
                                             vk::ShaderStageFlagBits::eAllGraphics)
                                .build(device);

    {
        auto sets = descriptor_pool.allocate_descriptor_sets(
            std::vector(aglea::SwapChain::MAX_FRAMES_IN_FLIGHT, descriptor_set_layout.get()));
        for (std::size_t i = 0; i < aglea::SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
            descriptor_set.at(i) = std::move(sets.at(i));
            aglea::DescriptorWriter()
                .write_buffer(0, ubo_buffer.at(i).descriptor_info())
                .overwrite(device, descriptor_set.at(i), descriptor_set_layout);
        }
    }

    render_system = aglea::RenderSystem(device, { descriptor_set_layout.get() }, render_pass,
                                        assets::shaders::ui::progress_bar_vert(),
                                        assets::shaders::ui::progress_bar_frag());

    auto obj = aglea::Object::create_object();
    obj.model = assets::models::unit_square(device);
    obj.scalar = { 0.98, 0.01, 0.0 };
    obj.translation = { 0.0, 0.95, 0.1 };
    progress_bar_object_id = obj.get_id();
    objects.insert_or_assign(progress_bar_object_id, std::move(obj));
}

UiRenderSystem::Background::Background(const aglea::Device& device,
                                       const vk::UniqueRenderPass& render_pass,
                                       aglea::DescriptorPool& descriptor_pool) {
    for (std::size_t i = 0; i < aglea::SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        ubo_buffer.at(i) = aglea::Buffer(
            device, sizeof(Ubo), 1, vk::BufferUsageFlagBits::eUniformBuffer,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        ubo_buffer.at(i).map();
        *static_cast<Ubo*>(ubo_buffer.at(i).get_mapped_memory()) = {};
    }

    descriptor_set_layout = aglea::DescriptorSetLayout::Builder()
                                .add_binding(0, vk::DescriptorType::eUniformBuffer,
                                             vk::ShaderStageFlagBits::eAllGraphics)
                                .build(device);

    {
        auto sets = descriptor_pool.allocate_descriptor_sets(
            std::vector(aglea::SwapChain::MAX_FRAMES_IN_FLIGHT, descriptor_set_layout.get()));
        for (std::size_t i = 0; i < aglea::SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
            descriptor_set.at(i) = std::move(sets.at(i));
            aglea::DescriptorWriter()
                .write_buffer(0, ubo_buffer.at(i).descriptor_info())
                .overwrite(device, descriptor_set.at(i), descriptor_set_layout);
        }
    }

    render_system = aglea::RenderSystem(device, { descriptor_set_layout.get() }, render_pass,
                                        assets::shaders::ui::background_vert(),
                                        assets::shaders::ui::background_frag());

    auto obj = aglea::Object::create_object();
    obj.model = assets::models::unit_square(device);
    obj.scalar = { 1.0, 0.05, 0.0 };
    obj.translation = { 0.0, 0.95, 0.2 };
    background_object_id = obj.get_id();
    objects.insert_or_assign(background_object_id, std::move(obj));
}
