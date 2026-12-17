#version 330 core
in vec2 tex_coord;
out vec4 frag_color;
uniform sampler2D image_texture;

void main() {
    frag_color = texture(image_texture, tex_coord);
}
