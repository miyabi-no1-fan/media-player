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

layout(location = 0) in vec2 frag_texcoord;

layout(location = 0) out vec4 out_color;

layout(set = 0, binding = 0, std140) uniform UBO {
    vec4 _transformation;
    bool is_color_range_jpeg;
    bool is_color_space_bt709;
};
layout(set = 1, binding = 0) uniform sampler2D plane0;
layout(set = 1, binding = 1) uniform sampler2D plane1;
layout(set = 1, binding = 2) uniform sampler2D plane2;

void main() {
    const float y_offset = is_color_range_jpeg ? 0.0f : 16.0f / 255.f;
    const float y_scale = is_color_range_jpeg ? 1.0f : 255.f / 219.0f;
    const float c_scale = is_color_range_jpeg ? 1.0f : 255.f / 224.0f;
    const mat3 M = transpose(
        is_color_space_bt709 ? mat3(vec3(1.0f, 0.0f, 1.5748f), vec3(1.0f, -0.187324f, -0.468124f),
                                    vec3(1.0f, 1.8556f, 0.0f))  // BT.709
                             : mat3(vec3(1.0f, 0.0f, 1.402f), vec3(1.0f, -0.344136f, -0.714136f),
                                    vec3(1.0f, 1.772f, 0.0f)));  // BT.601
    float Y = texture(plane0, frag_texcoord).r;
    float U = texture(plane1, frag_texcoord).r;
    float V = texture(plane2, frag_texcoord).r;
    Y = (Y - y_offset) * y_scale;
    U = (U - 128.f / 255.f) * c_scale;
    V = (V - 128.f / 255.f) * c_scale;
    vec3 rgb = M * vec3(Y, U, V);
    rgb = clamp(rgb, vec3(0.f), vec3(1.f));
    out_color = vec4(rgb, 1.f);
}
