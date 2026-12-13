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

layout(location = 0) in vec3 position;
// layout(location = 1) in vec3 color;
// layout(location = 2) in vec3 normal;
layout(location = 3) in vec2 texcoord;

layout(location = 0) out vec2 frag_texcoord;

layout(set = 0, binding = 0, std140) uniform UBO {
    vec4 _transformation;
    bool is_color_range_jpeg;
    bool is_color_space_bt709;
};

layout(push_constant, std140, row_major) uniform PushConstant {
    mat4 model_matrix;
    mat4 normal_matrix;
};

void main() {
    mat2 transformation = transpose(mat2(_transformation));
    gl_Position = model_matrix * vec4(transformation * vec2(position), position.z, 1.0);
    frag_texcoord = texcoord;
}
