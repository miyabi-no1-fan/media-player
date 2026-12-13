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

#include <aglea.hpp>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <utility>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
extern "C" {
#include <libavutil/avutil.h>
#include <libavutil/mathematics.h>
}

#include "decoder.hpp"
#include "state.hpp"
#include "video_render_system.hpp"

void Video::play() {
    state.init();
    if (!has_video) state.close_queue();

    while (render()) {
        if (window.should_close()) {
            state.quit();
            return;
        }
        controller.handle_user_input();
    }

    state.wait_until_all_queue_ended();
    state.quit();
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

    if (!decoded && !window.was_window_resized() &&
        !ui_render_system.should_render(progress, controller.should_hide_ui()))
        return true;

    {
        renderer.begin_frame();
        renderer.begin_render_pass();
        ui_render_system.render(renderer, progress, controller.should_hide_ui());
        if (has_video) video_render_system.render(renderer, decoded, transformation);
        renderer.end_render_pass();
        renderer.end_frame();
    }

    return true;
}
