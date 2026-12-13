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
#include "controller.hpp"

#include <algorithm>
#include <chrono>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

void Controller::handle_user_input() {
    auto current_time_point = std::chrono::steady_clock::now();
    std::int64_t dt_us = std::chrono::duration_cast<std::chrono::microseconds>(
                             current_time_point - previous_time_point.value_or(current_time_point))
                             .count();
    previous_time_point = current_time_point;

    GLFWwindow* w = window.get_window();

    {
        int key_space = glfwGetKey(w, GLFW_KEY_SPACE);

        if (key_space == GLFW_PRESS) {
            if (!key_space_locked) toggle_pause();
            key_space_locked = true;
        }

        if (key_space == GLFW_RELEASE) {
            key_space_locked = false;
        }
    }

    {
        int click_left = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT);

        if (click_left == GLFW_PRESS) {
            if (try_handle_mouse_hold_left()) hold_left_locked = true;
            else if (!click_left_locked) toggle_pause();
            click_left_locked = true;
        }

        if (click_left == GLFW_RELEASE) {
            click_left_locked = false;
            hold_left_locked = false;
        }
    }

    if (key_cooldown_us == 0) {
        int key_right = glfwGetKey(w, GLFW_KEY_RIGHT);

        if (key_right == GLFW_PRESS) {
            seek_callback(state.current_us() + 10 * AV_TIME_BASE);
            show_progress_bar();
            key_cooldown_us = COOLDOWN;
        }
    }

    if (key_cooldown_us == 0) {
        int key_left = glfwGetKey(w, GLFW_KEY_LEFT);

        if (key_left == GLFW_PRESS) {
            seek_callback(state.current_us() - 10 * AV_TIME_BASE);
            show_progress_bar();
            key_cooldown_us = COOLDOWN;
        }
    }

    {
        float diff = get_cursor_absdiff();
        if (diff <= std::numeric_limits<float>::epsilon() * 2) {
            static_cursor_us += dt_us;
            if (static_cursor_us >= 3 * AV_TIME_BASE) {
                hide_cursor();
                hide_progress_bar();
            }
        } else {
            show_cursor();
            show_progress_bar();
        }
    }

    key_cooldown_us = std::max(key_cooldown_us - dt_us, std::int64_t(0));
}

void Controller::toggle_pause() {
    if (!state.is_paused()) {
        show_progress_bar();
        state.pause();
    } else {
        state.play();
    }
}

void Controller::get_cursor() {
    double x, y;
    glfwGetCursorPos(window.get_window(), &x, &y);
    cursor_x = static_cast<float>(x);
    cursor_y = static_cast<float>(y);
}

void Controller::hide_cursor() {
    glfwSetInputMode(window.get_window(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void Controller::show_cursor() {
    glfwSetInputMode(window.get_window(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

float Controller::get_cursor_absdiff() {
    float prev_x = cursor_x;
    float prev_y = cursor_y;
    get_cursor();
    float diff_x = prev_x - cursor_x;
    float diff_y = prev_y - cursor_y;
    return diff_x * diff_x + diff_y * diff_y;
}

void Controller::show_progress_bar() {
    static_cursor_us = 0;
    should_hide_ui_flag = false;
}

void Controller::hide_progress_bar() {
    static_cursor_us = 0;
    should_hide_ui_flag = true;
}

/**
 *  @return true if the event was handled by this function,
 *          false if the event was not handled by this function.
 */
bool Controller::try_handle_mouse_hold_left() {
    if (!should_hide_ui_flag) {
        double x, y;
        glfwGetCursorPos(window.get_window(), &x, &y);
        x = x * 2.0 / window.get_width() - 1.0;
        y = y * 2.0 / window.get_height() - 1.0;

        double rx = std::round(x * 100.0) / 100.0;
        double ry = std::round(y * 100.0) / 100.0;

        // progress bar hit box
        // x range: -0.98 -> 0.98
        // y range: 0.94 -> 0.96
        if (-0.98 <= rx && rx <= 0.98 && (hold_left_locked || (0.94 <= ry && ry <= 0.96))) {
            // -0.98 * a + b = 0
            //  0.98 * a + b = 1
            // => a = 25 / 49, b = 1 / 2
            double progress = x * 25.0 / 49.0 + 0.5;
            double target_us = static_cast<double>(duration_us) * progress;
            seek_callback(static_cast<std::int64_t>(target_us));
            return true;
        }

        // ui background hit box
        // x range: -1 -> 1
        // y range: 0.9 -> 1
        if (-1.0 <= rx && rx <= 1.0 && (hold_left_locked || (0.9 <= ry && ry <= 1.0))) {
            return true;
        }
    }
    return false;
}
