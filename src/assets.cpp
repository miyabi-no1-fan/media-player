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

namespace assets {

namespace shaders {

namespace src {
static constexpr const char video_vert[] = {
#embed "../assets/shaders/dist/video.vert.spv"
};
static constexpr const char video_frag[] = {
#embed "../assets/shaders/dist/video.frag.spv"
};
namespace ui {
static constexpr const char progress_bar_vert[] = {
#embed "../assets/shaders/dist/ui/progress_bar.vert.spv"
};
static constexpr const char progress_bar_frag[] = {
#embed "../assets/shaders/dist/ui/progress_bar.frag.spv"
};
static constexpr const char background_vert[] = {
#embed "../assets/shaders/dist/ui/background.vert.spv"
};
static constexpr const char background_frag[] = {
#embed "../assets/shaders/dist/ui/background.frag.spv"
};
}  // namespace ui
}  // namespace src

#define shader(name)                                                                  \
    std::span<const char> name##_vert() { return assets::shaders::src::name##_vert; } \
    std::span<const char> name##_frag() { return assets::shaders::src::name##_frag; }

shader(video) shader(ui::progress_bar) shader(ui::background)

}  // namespace shaders

namespace models {

namespace src {
static constexpr const char unit_square[] = {
#embed "../assets/models/unit_square.obj"
};
}  // namespace src

#define model(name)                                                               \
    namespace loaded {                                                            \
    static std::shared_ptr<aglea::Model> name = nullptr;                          \
    }                                                                             \
    std::shared_ptr<aglea::Model> name(const aglea::Device& device) {             \
        if (loaded::name) return loaded::name;                                    \
        auto strm = std::ispanstream(src::name);                                  \
        return loaded::name = aglea::Model::create_model_from_file(device, strm); \
    }

model(unit_square)

}  // namespace models

AssetsContext::~AssetsContext() { models::loaded::unit_square.reset(); }

}  // namespace assets