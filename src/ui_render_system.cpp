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
#include <aglea/object.hpp>
#include <aglea/render_system.hpp>
#include <aglea/swap_chain.hpp>
#include <cstddef>
#include <utility>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "assets.hpp"

UiRenderSystem::UiRenderSystem(const aglea::Device& device, const vk::UniqueRenderPass& render_pass,
                               aglea::DescriptorPool& descriptor_pool, Assets& assets)
    : progress_bar(device, render_pass, descriptor_pool, assets),
      background(device, render_pass, descriptor_pool, assets) {}

void UiRenderSystem::render(aglea::Renderer& renderer, float progress, bool should_hide) {
    this->progress = progress;
    this->should_hide = should_hide;
    renderer.letterbox(renderer.get_swap_chain().aspect_ratio());
    background.render(renderer, should_hide);
    progress_bar.render(renderer, progress, should_hide);
}

void UiRenderSystem::ProgressBar::render(aglea::Renderer& renderer, float progress,
                                         bool should_hide) {
    const auto& cmd = renderer.current_command_buffer();
    const auto fi = renderer.current_frame_index();

    auto ubo = static_cast<Ubo*>(ubo_buffer.at(fi).get_mapped_memory());
    ubo->progress = progress;
    ubo->should_hide = should_hide;

    render_system.render(cmd, { descriptor_set.at(fi) }, { &progress_bar_object });
}

void UiRenderSystem::Background::render(aglea::Renderer& renderer, bool should_hide) {
    const auto& cmd = renderer.current_command_buffer();
    const auto fi = renderer.current_frame_index();

    auto ubo = static_cast<Ubo*>(ubo_buffer.at(fi).get_mapped_memory());
    ubo->should_hide = should_hide;

    render_system.render(cmd, { descriptor_set.at(fi) }, { &background_object });
}

UiRenderSystem::ProgressBar::ProgressBar(const aglea::Device& device,
                                         const vk::UniqueRenderPass& render_pass,
                                         aglea::DescriptorPool& descriptor_pool, Assets& assets)
    : progress_bar_object(aglea::Object::create_object()) {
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
                .overwrite(device, descriptor_set_layout, descriptor_set.at(i));
        }
    }

    render_system = aglea::RenderSystem(device, { descriptor_set_layout.get() }, render_pass,
                                        assets.get_ui_progress_bar_vertex_shader(),
                                        assets.get_ui_progress_bar_fragment_shader());

    progress_bar_object.model = assets.get_unit_square_model(device);
    progress_bar_object.scalar = { 0.98, 0.01, 0.0 };
    progress_bar_object.translation = { 0.0, 0.95, 0.1 };
}

UiRenderSystem::Background::Background(const aglea::Device& device,
                                       const vk::UniqueRenderPass& render_pass,
                                       aglea::DescriptorPool& descriptor_pool, Assets& assets)
    : background_object(aglea::Object::create_object()) {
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
                .overwrite(device, descriptor_set_layout, descriptor_set.at(i));
        }
    }

    render_system = aglea::RenderSystem(device, { descriptor_set_layout.get() }, render_pass,
                                        assets.get_ui_background_vertex_shader(),
                                        assets.get_ui_background_fragment_shader());

    background_object.model = assets.get_unit_square_model(device);
    background_object.scalar = { 1.0, 0.05, 0.0 };
    background_object.translation = { 0.0, 0.95, 0.2 };
}
