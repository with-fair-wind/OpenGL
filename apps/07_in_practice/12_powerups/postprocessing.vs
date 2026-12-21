#version 330 core
layout (location = 0) in vec4 a_vertex;
out vec2 tex_coord;

uniform bool chaos;
uniform bool confuse;
uniform bool shake;
uniform float time;

void main() {
    // 精灵的原点在左上角，帧缓冲纹理的原点在左下角。
    vec2 uv = vec2(a_vertex.x, 1.0 - a_vertex.y);
    gl_Position = vec4(uv * 2.0 - 1.0, 0.0, 1.0);
    if (chaos) {
        tex_coord = uv + vec2(sin(time), cos(time)) * 0.3;
    } else if (confuse) {
        tex_coord = vec2(1.0) - uv;
    } else {
        tex_coord = uv;
    }
    if (shake) {
        gl_Position.xy += vec2(cos(time * 10.0), cos(time * 15.0)) * 0.01;
    }
}
