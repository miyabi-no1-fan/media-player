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
#include "video.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
extern "C" {
#include <libavutil/avutil.h>
#include <libavutil/mathematics.h>
}

#include "decoder.hpp"
#include "matrix.hpp"
#include "state.hpp"
#include "textures.hpp"
#include "textures/progress_bar.hpp"
#include "textures/video_texture.hpp"

void Video::play() {
    state.init();
    if (!has_video) state.close_queue();

    GLFWwindow* w = window.get_window();

    bool key_space_locked = false;
    bool click_left_locked = false;
    bool hold_left_locked = false;

    std::int64_t key_cooldown_us = 0;
    constexpr std::int64_t COOLDOWN = AV_TIME_BASE * 2 / 10;  // 0.2s

    while (render()) {
        if (window.should_close()) {
            state.quit();
            return;
        }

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
                if (try_handle_mouse_hold_left(hold_left_locked)) hold_left_locked = true;
                else if (!click_left_locked) toggle_pause();
                click_left_locked = true;
            }

            if (click_left == GLFW_RELEASE) {
                click_left_locked = false;
                hold_left_locked = false;
            }
        }

        if (key_cooldown_us == 0 && state.is_seek_available()) {
            int key_right = glfwGetKey(w, GLFW_KEY_RIGHT);

            if (key_right == GLFW_PRESS) {
                seek(state.current_us() + 10 * AV_TIME_BASE);
                show_progress_bar();
                key_cooldown_us = COOLDOWN;
            }
        }

        if (key_cooldown_us == 0 && state.is_seek_available()) {
            int key_left = glfwGetKey(w, GLFW_KEY_LEFT);

            if (key_left == GLFW_PRESS) {
                seek(state.current_us() - 10 * AV_TIME_BASE);
                show_progress_bar();
                key_cooldown_us = COOLDOWN;
            }
        }

        {
            float diff = get_cursor_absdiff();
            if (diff <= std::numeric_limits<float>::epsilon() * 2) {
                static_cursor_us += frame_time_us;
                if (static_cursor_us >= 3 * AV_TIME_BASE) {
                    hide_cursor();
                    hide_progress_bar();
                }
            } else {
                show_cursor();
                show_progress_bar();
            }
        }

        key_cooldown_us = std::max(key_cooldown_us - frame_time_us, std::int64_t(0));
    }

    state.wait_until_all_queue_ended();
    state.quit();
}

void Video::toggle_pause() {
    if (!state.is_paused()) {
        show_progress_bar();
        state.pause();
    } else {
        state.play();
    }
}

void Video::seek(std::int64_t target_us) {
    state.seek(std::clamp(target_us, std::int64_t(0), duration_us));

    // if we're pausing, this flag mean we'll just take the next frame
    // and render it anyway
    if (has_video) should_render_anyway = true;

    pending_frame = nullptr;

    // seek will re-open the queue, so we need to close it again
    if (!has_video) state.close_queue();
}

bool Video::render() {
    window.poll_events();

    UniqueAVFrame decoded = nullptr;
    if ((!state.is_paused() && has_video) || should_render_anyway) {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::microseconds(frame_time_us);
        while (1) {
            UniqueAVFrame frame;

            if (pending_frame) {
                frame = std::move(pending_frame);
            } else {
                auto res = state.recv_deadline(deadline);

                if (!res) {
                    if (res.error() == std::cv_status::timeout) {
                        state.audio_should_wait(true);
                        break;
                    } else {
                        state.audio_should_wait(false);
                        return false;
                    }
                }

                frame = std::move(res.value());
            }

            std::int64_t pts = av_rescale_q(frame->pts, frame->time_base, AV_TIME_BASE_Q);

            std::int64_t target = state.current_us();

            if (should_render_anyway) {
                should_render_anyway = false;
                decoded = std::move(frame);
            } else if (pts < target - frame_time_us) {
                // underrun
                state.audio_should_wait(true);
                continue;
            } else if (pts > target + frame_time_us) {
                // overrun
                pending_frame = std::move(frame);
            } else {
                decoded = std::move(frame);
            }

            // in case audio is waiting because of underrun
            state.audio_should_wait(false);
            break;
        }
    }

    if (!has_video) {
        // seek automatically set this flag to true
        // we need to reset it.
        state.audio_should_wait(false);
        // We skipped receive because of no video,
        // so we won't receive any EndOfInput signal from decoder.
        // This is the fallback
        if (state.has_all_queue_ended()) return false;
    }

    float progress = static_cast<float>(state.current_us()) / static_cast<float>(duration_us);

    if (!decoded &&
        !window.was_window_resized() &&
        progress == prev_progress &&
        should_hide_progress_bar == prev_should_hide_progress_bar)
        return true;

    prev_progress = progress;
    prev_should_hide_progress_bar = should_hide_progress_bar;

    if (auto i = renderer.acquire_next_frame()) {
        if (tx_video) tx_video->update(decoded.get(), transformation, *i);
        if (tx_progress) tx_progress->update(progress, should_hide_progress_bar, *i);
        renderer.record_command_buffer(*i);
        renderer.submit_frame(*i);
    }

    return true;
}

Video::Video(double fps, std::int64_t duration_us, const std::string& name, aglea::mat2x2 transformation)
    : frame_time_us(static_cast<std::int64_t>(static_cast<double>(AV_TIME_BASE) / ((std::isnan(fps) || fps < 24.0) ? 24.0 : fps))),
      duration_us(duration_us),
      transformation(transformation),
      window(1280, 720, name, static_cast<double>(frame_time_us) / static_cast<double>(AV_TIME_BASE)),
      renderer(window) {
    has_video = true;
    tx_video = std::make_unique<aglea::VideoTexture>(renderer, 1280, 720);
    tx_progress = std::make_unique<aglea::ProgressBar>(renderer);
    tx_video->init();
    tx_progress->init();
    renderer.textures.push_back(static_cast<aglea::Texture*>(tx_video.get()));
    renderer.textures.push_back(static_cast<aglea::Texture*>(tx_progress.get()));
    renderer.invalidate_command_buffers();
}

Video::Video(std::int64_t duration_us, const std::string& name)
    : frame_time_us(static_cast<std::int64_t>(static_cast<double>(AV_TIME_BASE) / 24.0)),
      duration_us(duration_us),
      window(1280, 720, name, static_cast<double>(frame_time_us) / static_cast<double>(AV_TIME_BASE)),
      renderer(window) {
    tx_progress = std::make_unique<aglea::ProgressBar>(renderer);
    tx_progress->init();
    renderer.textures.push_back(static_cast<aglea::Texture*>(tx_progress.get()));
    renderer.invalidate_command_buffers();
}

Video::~Video() {
    renderer.ctx.device->waitIdle();
}

void Video::get_cursor() {
    double x, y;
    glfwGetCursorPos(window.get_window(), &x, &y);
    cursor_x = static_cast<float>(x);
    cursor_y = static_cast<float>(y);
}

void Video::hide_cursor() {
    glfwSetInputMode(window.get_window(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void Video::show_cursor() {
    glfwSetInputMode(window.get_window(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

float Video::get_cursor_absdiff() {
    float prev_x = cursor_x;
    float prev_y = cursor_y;
    get_cursor();
    float diff_x = prev_x - cursor_x;
    float diff_y = prev_y - cursor_y;
    return diff_x * diff_x + diff_y * diff_y;
}

void Video::show_progress_bar() {
    static_cursor_us = 0;
    should_hide_progress_bar = false;
}

void Video::hide_progress_bar() {
    static_cursor_us = 0;
    should_hide_progress_bar = true;
}

/**
 *  @return true if the event was handled by this function,
 *          false if the event was not handled by this function.
 */
bool Video::try_handle_mouse_hold_left(bool hold_left_locked) {
    if (!should_hide_progress_bar) {
        double x, y;
        glfwGetCursorPos(window.get_window(), &x, &y);
        x = x * 2.0 / window.get_width() - 1.0;
        y = y * 2.0 / window.get_height() - 1.0;

        double rx = std::round(x * 100.0) / 100.0;
        double ry = std::round(y * 100.0) / 100.0;

        // In shaders/progress_bar/progress.vert
        // x range: -0.98 -> 0.98
        // y range: 0.94 -> 0.96
        if (-0.98 <= rx && rx <= 0.98 &&
            (hold_left_locked ||
             (0.94 <= ry && ry <= 0.96))) {
            // -0.98 * a + b = 0
            //  0.98 * a + b = 1
            // => a = 25 / 49, b = 1 / 2
            double progress = x * 25.0 / 49.0 + 0.5;
            double target_us = static_cast<double>(duration_us) * progress;
            seek(static_cast<std::int64_t>(target_us));
            return true;
        }

        // In shaders/progress_bar/bar.vert
        // x range: -1 -> 1
        // y range: 0.9 -> 1
        if (-1.0 <= rx && rx <= 1.0 &&
            (hold_left_locked ||
             (0.9 <= ry && ry <= 1.0))) {
            return true;
        }
    }
    return false;
}
