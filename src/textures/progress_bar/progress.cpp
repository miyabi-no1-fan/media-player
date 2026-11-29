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
#include "textures/progress_bar/progress.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vulkan/vulkan.hpp>

#include "buffer.hpp"
#include "descriptors.hpp"
#include "pipeline.hpp"
#include "renderer.hpp"

static constexpr std::uint8_t vertex_shader[] = {
#embed "../../shaders/dist/progress_bar/progress.vert.spv"
};
static constexpr std::uint8_t fragment_shader[] = {
#embed "../../shaders/dist/progress_bar/progress.frag.spv"
};
static_assert(sizeof(vertex_shader) % sizeof(std::uint32_t) == 0);
static_assert(sizeof(fragment_shader) % sizeof(std::uint32_t) == 0);

namespace aglea {

void Progress::init() {
    create_ubo();
    create_descriptors();
    create_pipeline();
}

void Progress::create_ubo() {
    ubo.clear();
    ubo.resize(renderer.swap_chain->image_count());
    for (auto&& v : ubo) {
        v = std::make_unique<Buffer>(
            renderer.ctx,
            sizeof(UBO),
            1,
            vk::BufferUsageFlagBits::eUniformBuffer,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        v->map();
        auto* m = static_cast<UBO*>(v->get_mapped_memory());
        m->progress = 0.f;
        m->should_hide = true;
    }
}

void Progress::create_descriptors() {
    descriptor_set_layout =
        DescriptorSetLayout::Builder(renderer.ctx)
            .add_binding(0, vk::DescriptorType::eUniformBuffer,
                         vk::ShaderStageFlagBits::eFragment | vk::ShaderStageFlagBits::eVertex)
            .build();

    descriptor_sets.clear();
    descriptor_sets.resize(renderer.swap_chain->image_count());
    for (std::size_t i = 0; i < renderer.swap_chain->image_count(); i++) {
        descriptor_sets[i] =
            DescriptorWriter(renderer.ctx, *descriptor_set_layout, *renderer.descriptor_pool)
                .write_buffer(0, ubo[i]->descriptor_info())
                .build();
    }
}

void Progress::create_pipeline() {
    pipeline_layout =
        renderer.ctx.device->createPipelineLayoutUnique(vk::PipelineLayoutCreateInfo(
            vk::PipelineLayoutCreateFlags(),
            *descriptor_set_layout->get_descriptor_set_layout()));

    auto pipeline_config = GraphicsPipeline::default_config();
    pipeline_config.input_assembly.setTopology(vk::PrimitiveTopology::eTriangleStrip);

    pipeline = std::make_unique<GraphicsPipeline>(
        renderer.ctx,
        pipeline_layout,
        renderer.swap_chain->get_render_pass(),
        0,
        std::span<const std::uint32_t>(
            reinterpret_cast<const std::uint32_t*>(vertex_shader),
            sizeof(vertex_shader) / sizeof(std::uint32_t)),
        std::span<const std::uint32_t>(
            reinterpret_cast<const std::uint32_t*>(fragment_shader),
            sizeof(fragment_shader) / sizeof(std::uint32_t)),
        pipeline_config);
}

void Progress::update(float progress, bool should_hide, std::uint32_t i) {
    static_cast<UBO*>(ubo[i]->get_mapped_memory())->progress = progress;
    static_cast<UBO*>(ubo[i]->get_mapped_memory())->should_hide = should_hide;
}

void Progress::pre(const vk::UniqueCommandBuffer&, std::uint32_t) {}

void Progress::draw(const vk::UniqueCommandBuffer& cmd, std::uint32_t i) {
    pipeline->bind(cmd);
    cmd->bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics,
        *pipeline_layout,
        0,
        *descriptor_sets[i],
        {});
    cmd->draw(4, 1, 0, 0);
}

}  // namespace aglea
