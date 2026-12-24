#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D glyph;
uniform vec3 text_color;

void main() {
    float coverage = texture(glyph, tex_coord).r;
    frag_color = vec4(text_color, coverage);
}
