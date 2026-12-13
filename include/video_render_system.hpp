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
#include <aglea/texture.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vulkan/vulkan.hpp>

#include "decoder.hpp"

class VideoRenderSystem {
    const aglea::Device* device = nullptr;  // static lifetime
    aglea::RenderSystem render_system;
    aglea::Texture texture;
    aglea::Object::Map objects;
    aglea::Object::Id video_object_id;

    class Set {
        std::array<aglea::Buffer, aglea::SwapChain::MAX_FRAMES_IN_FLIGHT> ubo_buffer;
        aglea::DescriptorSetLayout descriptor_set_layout;
        std::array<vk::UniqueDescriptorSet, aglea::SwapChain::MAX_FRAMES_IN_FLIGHT> descriptor_set;

       public:
        struct Ubo {
            aglea::mat2 transformation = aglea::mat2::identity();
            std::uint32_t is_color_range_jpeg = 1;
            std::uint32_t is_color_space_bt709 = 1;
            Ubo() = default;
            Ubo(aglea::mat2 transformation, bool is_color_range_jpeg, bool is_color_space_bt709)
                : transformation(transformation),
                  is_color_range_jpeg(is_color_range_jpeg),
                  is_color_space_bt709(is_color_space_bt709) {}
        };

        Set(const aglea::Device& device, const aglea::DescriptorPool& descriptor_pool);
        const vk::UniqueDescriptorSetLayout& get_descriptor_set_layout() const;
        const vk::UniqueDescriptorSet& get_descriptor_set(std::uint32_t frame_index) const;
        void write(std::uint32_t frame_index, const Ubo& v);
    } set;

    // staging_buffer[plane]
    std::array<aglea::Buffer, 3> staging_buffer;
    Set::Ubo current_ubo;

    std::uint32_t width = 1;
    std::uint32_t height = 1;

    // flag if this frame_index is already valid and doesn't need update
    // for textures images
    std::array<bool, aglea::SwapChain::MAX_FRAMES_IN_FLIGHT> valid = {};

   public:
    VideoRenderSystem(const aglea::Device* device, const vk::UniqueRenderPass& render_pass,
                      const aglea::DescriptorPool& descriptor_pool);

    // after begin render pass
    void render(aglea::Renderer& renderer, const UniqueAVFrame& frame,
                const aglea::mat2& transformation);

   private:
    void create_objects();
    void create_textures(const aglea::DescriptorPool& descriptor_pool);
    void create_render_system(const vk::UniqueRenderPass& render_pass);
    void create_staging_buffers();

    void create_textures_images(std::uint32_t frame_index);

    void write_frame_to_staging_buffer(const UniqueAVFrame& frame);
    void write_staging_buffer_to_texture_image(std::uint32_t frame_index);

    std::size_t get_width(int plane) const;
    std::size_t get_height(int plane) const;
    vk::Extent3D get_extent(int plane) const;
    float get_transformed_aspect_ratio(const aglea::mat2& transformation) const;
};
