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
#include "video_render_system.hpp"

#include <aglea/buffer.hpp>
#include <aglea/descriptors.hpp>
#include <aglea/device.hpp>
#include <aglea/frame_info.hpp>
#include <aglea/matrix.hpp>
#include <aglea/object.hpp>
#include <aglea/render_system.hpp>
#include <aglea/renderer.hpp>
#include <aglea/swap_chain.hpp>
#include <aglea/texture.hpp>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vulkan/vulkan.hpp>

#include "assets.hpp"
#include "decoder.hpp"

template <typename A, typename B = A, typename C = A>
static inline constexpr C div_ceil(const A& a, const B& b) {
    return (a / b) + (a % b != 0);
}

VideoRenderSystem::VideoRenderSystem(const aglea::Device* device,
                                     const vk::UniqueRenderPass& render_pass,
                                     aglea::DescriptorPool& descriptor_pool)
    : device(device), set(*device, descriptor_pool) {
    create_objects();
    create_textures(descriptor_pool);
    for (std::size_t i = 0; i < aglea::SwapChain::MAX_FRAMES_IN_FLIGHT; i++)
        create_textures_images(i);
    create_render_system(render_pass);
    create_staging_buffers();
}

void VideoRenderSystem::render(aglea::Renderer& renderer, const UniqueAVFrame& frame,
                               const aglea::mat2& transformation) {
    current_ubo.transformation = transformation;
    auto frame_index = renderer.current_frame_index();

    if (frame) {
        current_ubo.is_color_range_jpeg = frame->color_range == AVCOL_RANGE_JPEG;
        current_ubo.is_color_space_bt709 = frame->colorspace == AVCOL_SPC_BT709;

        if (static_cast<std::uint32_t>(frame->width) != width ||
            static_cast<std::uint32_t>(frame->height) != height) {
            width = frame->width;
            height = frame->height;
            create_staging_buffers();
        }
        write_frame_to_staging_buffer(frame);
    }

    if (texture.get_image(frame_index, 0).get_extent() != get_extent(0) ||
        texture.get_image(frame_index, 1).get_extent() != get_extent(1) ||
        texture.get_image(frame_index, 2).get_extent() != get_extent(2)) {
        create_textures_images(frame_index);
    }
    write_staging_buffer_to_texture_image(frame_index);

    set.write(frame_index, current_ubo);

    renderer.letterbox(get_transformed_aspect_ratio(transformation));

    render_system.render(aglea::FrameInfo{
        { *set.get_descriptor_set(frame_index), *texture.get_descriptor_set(frame_index) },
        renderer.current_command_buffer(),
        objects,
        frame_index,
    });
}

void VideoRenderSystem::write_frame_to_staging_buffer(const UniqueAVFrame& frame) {
    if (frame->format == AV_PIX_FMT_YUV420P) {
        for (std::size_t plane = 0; plane < 3; plane++) {
            std::uint8_t* dst =
                static_cast<std::uint8_t*>(staging_buffer.at(plane).get_mapped_memory());
            std::size_t dst_stride = get_width(plane);
            std::uint8_t* src = frame->data[plane];
            std::size_t src_stride = static_cast<std::size_t>(frame->linesize[plane]);
            for (std::size_t i = 0; i < get_height(plane); i++) {
                std::memcpy(dst + i * dst_stride, src + i * src_stride, dst_stride);
            }
        }
    } else if (frame->format == AV_PIX_FMT_NV12) {
        {
            std::uint8_t* dst =
                static_cast<std::uint8_t*>(staging_buffer.at(0).get_mapped_memory());
            std::size_t dst_stride = get_width(0);
            std::uint8_t* src = frame->data[0];
            std::size_t src_stride = static_cast<std::size_t>(frame->linesize[0]);
            for (std::size_t i = 0; i < get_height(0); i++) {
                std::memcpy(dst + i * dst_stride, src + i * src_stride, dst_stride);
            }
        }
        {
            std::uint8_t* U = static_cast<std::uint8_t*>(staging_buffer.at(1).get_mapped_memory());
            std::uint8_t* V = static_cast<std::uint8_t*>(staging_buffer.at(2).get_mapped_memory());
            std::size_t dst_stride = get_width(1);
            std::uint8_t* src = frame->data[1];
            std::size_t src_stride = static_cast<std::size_t>(frame->linesize[1]);
            for (std::size_t i = 0; i < get_height(1); i++) {
                for (std::size_t j = 0; j < dst_stride; j++) {
                    U[i * dst_stride + j] = src[i * src_stride + j * 2 + 0];
                    V[i * dst_stride + j] = src[i * src_stride + j * 2 + 1];
                }
            }
        }
    } else {
        throw std::runtime_error("Unknown pixel format.");
    }
    valid = {};
}

void VideoRenderSystem::write_staging_buffer_to_texture_image(std::uint32_t frame_index) {
    if (valid.at(frame_index)) return;
    device->single_time_commands([&](const vk::UniqueCommandBuffer& cmd) {
        for (std::size_t i = 0; i < 3; i++) {
            const auto& image = texture.get_image(frame_index, i);

            vk::ImageMemoryBarrier image_before(
                vk::AccessFlagBits::eNone, vk::AccessFlagBits::eTransferWrite,
                vk::ImageLayout::eShaderReadOnlyOptimal, vk::ImageLayout::eTransferDstOptimal,
                device->get_graphics_family_index(), device->get_graphics_family_index(),
                *image.get_image(),
                vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1));

            cmd->pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe,
                                 vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, image_before);

            cmd->copyBufferToImage(
                *staging_buffer.at(i).get_buffer(), *image.get_image(),
                vk::ImageLayout::eTransferDstOptimal,
                vk::BufferImageCopy(
                    0, 0, 0, vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, 0, 0, 1),
                    {}, image.get_extent()));

            vk::ImageMemoryBarrier image_after(
                vk::AccessFlagBits::eTransferWrite, vk::AccessFlagBits::eNone,
                vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal,
                device->get_graphics_family_index(), device->get_graphics_family_index(),
                *image.get_image(),
                vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1));

            cmd->pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
                                 vk::PipelineStageFlagBits::eBottomOfPipe, {}, {}, {}, image_after);
        }
    });
    valid.at(frame_index) = true;
}

void VideoRenderSystem::create_textures(aglea::DescriptorPool& descriptor_pool) {
    texture = aglea::Texture(*device, descriptor_pool,
                             { { 0, vk::ShaderStageFlagBits::eFragment },
                               { 1, vk::ShaderStageFlagBits::eFragment },
                               { 2, vk::ShaderStageFlagBits::eFragment } });
}

void VideoRenderSystem::create_textures_images(std::uint32_t frame_index) {
    texture.create_image(
        *device, frame_index,
        { { 0,
            aglea::Texture::CreateImageInfo(vk::ImageType::e2D, vk::Format::eR8Unorm, get_extent(0))
                .add_usage_flags(vk::ImageUsageFlagBits::eTransferDst) },
          { 1,
            aglea::Texture::CreateImageInfo(vk::ImageType::e2D, vk::Format::eR8Unorm, get_extent(1))
                .add_usage_flags(vk::ImageUsageFlagBits::eTransferDst) },
          { 2,
            aglea::Texture::CreateImageInfo(vk::ImageType::e2D, vk::Format::eR8Unorm, get_extent(2))
                .add_usage_flags(vk::ImageUsageFlagBits::eTransferDst) } });
    valid.at(frame_index) = false;
}

vk::Extent3D VideoRenderSystem::get_extent(int plane) const {
    std::uint32_t W = width;
    std::uint32_t H = height;
    std::uint32_t w = div_ceil(W, 2);
    std::uint32_t h = div_ceil(H, 2);
    switch (plane) {
        case 0: return { W, H, 1 };
        case 1: return { w, h, 1 };
        case 2: return { w, h, 1 };
        default: throw std::logic_error("which plane?");
    }
}

std::size_t VideoRenderSystem::get_width(int plane) const {
    return static_cast<std::size_t>(get_extent(plane).width);
}

std::size_t VideoRenderSystem::get_height(int plane) const {
    return static_cast<std::size_t>(get_extent(plane).height);
}

float VideoRenderSystem::get_transformed_aspect_ratio(const aglea::mat2& A) const {
    const float w = static_cast<float>(width);
    const float h = static_cast<float>(height);

    const float half_width = (w - 1) / 2;
    const float half_height = (h - 1) / 2;

    // 1    2
    // 3    4
    const float x1 = -half_width * A[0][0] + half_height * A[0][1];
    const float x2 = half_width * A[0][0] + half_height * A[0][1];
    const float x3 = -half_width * A[0][0] - half_height * A[0][1];
    const float x4 = half_width * A[0][0] - half_height * A[0][1];

    const float y1 = -half_width * A[1][0] + half_height * A[1][1];
    const float y2 = half_width * A[1][0] + half_height * A[1][1];
    const float y3 = -half_width * A[1][0] - half_height * A[1][1];
    const float y4 = half_width * A[1][0] - half_height * A[1][1];

    const float xmax = std::max(std::max(std::max(x1, x2), x3), x4);
    const float xmin = std::min(std::min(std::min(x1, x2), x3), x4);
    const float ymax = std::max(std::max(std::max(y1, y2), y3), y4);
    const float ymin = std::min(std::min(std::min(y1, y2), y3), y4);

    const std::uint32_t box_width = static_cast<std::uint32_t>(xmax - xmin + 1);
    const std::uint32_t box_height = static_cast<std::uint32_t>(ymax - ymin + 1);

    return static_cast<float>(box_width) / static_cast<float>(box_height);
}

void VideoRenderSystem::create_objects() {
    auto obj = aglea::Object::create_object();
    obj.model = assets::models::unit_square(*device);
    obj.scalar = { 1.0, 1.0, 0.0 };
    obj.translation = { 0.0, 0.0, 0.9 };
    video_object_id = obj.get_id();
    objects.insert_or_assign(video_object_id, std::move(obj));
}

void VideoRenderSystem::create_render_system(const vk::UniqueRenderPass& render_pass) {
    render_system = aglea::RenderSystem(
        *device, { set.get_descriptor_set_layout(), texture.get_descriptor_set_layout() },
        render_pass, assets::shaders::video_vert(), assets::shaders::video_frag());
}

void VideoRenderSystem::create_staging_buffers() {
    {  // destroy old staging_buffer before create a new one
        auto _ = std::move(staging_buffer);
    }
    for (std::size_t i = 0; i < staging_buffer.size(); i++) {
        staging_buffer.at(i) = aglea::Buffer(
            *device, 1, get_width(i) * get_height(i), vk::BufferUsageFlagBits::eTransferSrc,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        staging_buffer.at(i).map();
        std::uint8_t clear_value = 0;
        switch (i) {
            case 0: clear_value = 0; break;
            case 1: clear_value = 128; break;
            case 2: clear_value = 128; break;
        }
        std::memset(staging_buffer.at(i).get_mapped_memory(), clear_value,
                    staging_buffer.at(i).get_buffer_size());
    }
}

VideoRenderSystem::Set::Set(const aglea::Device& device, aglea::DescriptorPool& descriptor_pool) {
    for (std::size_t i = 0; i < aglea::SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        ubo_buffer.at(i) = aglea::Buffer(
            device, sizeof(Ubo), 1, vk::BufferUsageFlagBits::eUniformBuffer,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        ubo_buffer.at(i).map();
        *static_cast<Ubo*>(ubo_buffer.at(i).get_mapped_memory()) = Ubo();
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
}

vk::DescriptorSetLayout VideoRenderSystem::Set::get_descriptor_set_layout() const noexcept {
    return descriptor_set_layout.get();
}

const vk::UniqueDescriptorSet& VideoRenderSystem::Set::get_descriptor_set(
    std::uint32_t frame_index) const {
    return descriptor_set.at(frame_index);
}

void VideoRenderSystem::Set::write(std::uint32_t frame_index, const Ubo& v) {
    ubo_buffer.at(frame_index).write_to_buffer(&v);
}
