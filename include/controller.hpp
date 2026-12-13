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
#include <aglea/window.hpp>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>
extern "C" {
#include <libavutil/avutil.h>
}

#include "state.hpp"

class Controller {
    const aglea::Window& window;
    VideoState& state;
    std::function<void(std::int64_t)> seek_callback;
    std::int64_t duration_us;

    float cursor_x = 0.0f;
    float cursor_y = 0.0f;
    std::int64_t static_cursor_us = 0;
    bool should_hide_ui_flag = false;

    bool key_space_locked = false;
    bool click_left_locked = false;
    bool hold_left_locked = false;

    std::int64_t key_cooldown_us = 0;
    static constexpr std::int64_t COOLDOWN = AV_TIME_BASE * 2 / 10;  // 0.2s

    std::optional<std::chrono::time_point<std::chrono::steady_clock>> previous_time_point;

   public:
    Controller(const aglea::Window& window, VideoState& state,
               std::function<void(std::int64_t)> seek_callback, std::int64_t duration_us)
        : window(window),
          state(state),
          seek_callback(std::move(seek_callback)),
          duration_us(duration_us) {}

    void handle_user_input();

    bool should_hide_ui() { return should_hide_ui_flag; }

   private:
    void toggle_pause();
    bool try_handle_mouse_hold_left();
    void get_cursor();
    void hide_cursor();
    void show_cursor();
    void show_progress_bar();
    void hide_progress_bar();
    float get_cursor_absdiff();
};
