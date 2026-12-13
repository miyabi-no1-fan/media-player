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

namespace assets {

class AssetsContext {
   public:
    ~AssetsContext();
};

namespace shaders {
std::span<const char> video_frag();
std::span<const char> video_vert();
namespace ui {
std::span<const char> background_frag();
std::span<const char> background_vert();
std::span<const char> progress_bar_frag();
std::span<const char> progress_bar_vert();
}  // namespace ui
}  // namespace shaders

namespace models {
std::shared_ptr<aglea::Model> unit_square(const aglea::Device& device);
}  // namespace models

}  // namespace assets