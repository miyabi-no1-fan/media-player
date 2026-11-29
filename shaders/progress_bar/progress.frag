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
#version 450

layout(location = 0) out vec4 out_color;
layout(location = 0) in float color;

layout(set = 0, binding = 0, std140) uniform UBO {
    float progress;
    bool should_hide;
};

void main() {
    if (color > progress) {
        out_color = vec4(0.2, 0.2, 0.2, 1);
    } else {
        out_color = vec4(1, 0, 0, 1);
    }
}
