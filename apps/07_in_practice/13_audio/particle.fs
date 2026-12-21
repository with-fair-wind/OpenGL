#version 330 core
in vec2 tex_coord;
in vec4 particle_color;
out vec4 frag_color;

uniform sampler2D sprite;

void main() {
    frag_color = texture(sprite, tex_coord) * particle_color;
}
