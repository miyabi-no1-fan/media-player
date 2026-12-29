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
#include "assets.hpp"

#include <aglea/model.hpp>
#include <memory>
#include <span>
#include <spanstream>

#define shader_impl(name)                                                                         \
    std::span<const char> Assets::get_##name##_vertex_shader() { return shaders::name##_vertex; } \
    std::span<const char> Assets::get_##name##_fragment_shader() {                                \
        return shaders::name##_fragment;                                                          \
    }

#define model_impl(name)                                                                    \
    std::shared_ptr<aglea::Model> Assets::get_##name##_model(const aglea::Device& device) { \
        if (this->name##_model != nullptr) return this->name##_model;                       \
        auto strm = std::ispanstream(models::name);                                         \
        return this->name##_model = aglea::Model::create_model_from_file(device, strm);     \
    }

namespace shaders {

static constexpr const char video_vertex[] = {
#embed "../assets/shaders/dist/video.vert.spv"
};
static constexpr const char video_fragment[] = {
#embed "../assets/shaders/dist/video.frag.spv"
};

static constexpr const char ui_background_vertex[] = {
#embed "../assets/shaders/dist/ui/background.vert.spv"
};
static constexpr const char ui_background_fragment[] = {
#embed "../assets/shaders/dist/ui/background.frag.spv"
};

static constexpr const char ui_progress_bar_vertex[] = {
#embed "../assets/shaders/dist/ui/progress_bar.vert.spv"
};
static constexpr const char ui_progress_bar_fragment[] = {
#embed "../assets/shaders/dist/ui/progress_bar.frag.spv"
};

}  // namespace shaders

namespace models {

static constexpr const char unit_square[] = {
#embed "../assets/models/unit_square.obj"
};

}  // namespace models

shader_impl(video);
shader_impl(ui_progress_bar);
shader_impl(ui_background);

model_impl(unit_square);
