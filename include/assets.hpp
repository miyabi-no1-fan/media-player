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
#include <aglea/device.hpp>
#include <aglea/model.hpp>
#include <memory>
#include <span>

class Assets {
    /** LOADED MODELS */
    std::shared_ptr<aglea::Model> unit_square_model;

   public:
    Assets() = default;
    Assets(const Assets&) = default;
    Assets& operator=(const Assets&) = default;
    Assets(Assets&&) noexcept = default;
    Assets& operator=(Assets&&) noexcept = default;

    /** SHADERS */
    std::span<const char> get_video_vertex_shader();
    std::span<const char> get_video_fragment_shader();
    std::span<const char> get_ui_background_vertex_shader();
    std::span<const char> get_ui_background_fragment_shader();
    std::span<const char> get_ui_progress_bar_vertex_shader();
    std::span<const char> get_ui_progress_bar_fragment_shader();

    /** MODELS */
    std::shared_ptr<aglea::Model> get_unit_square_model(const aglea::Device& device);
};