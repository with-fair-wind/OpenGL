#version 330 core
layout (location = 0) in vec4 a_vertex;
out vec2 tex_coord;

uniform mat4 model;
uniform mat4 projection;

void main() {
    tex_coord = a_vertex.zw;
    gl_Position = projection * model * vec4(a_vertex.xy, 0.0, 1.0);
}
