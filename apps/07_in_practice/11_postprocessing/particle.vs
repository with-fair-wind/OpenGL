#version 330 core
layout (location = 0) in vec4 a_vertex;
out vec2 tex_coord;
out vec4 particle_color;

uniform mat4 projection;
uniform vec2 offset;
uniform vec4 color;

void main() {
    const float scale = 10.0;
    tex_coord = a_vertex.zw;
    particle_color = color;
    gl_Position = projection * vec4(a_vertex.xy * scale + offset, 0.0, 1.0);
}
