#version 330 core
out vec2 tex_coord;
uniform vec2 center;
uniform vec2 half_extent;

// 用六个顶点验证程序和纹理。顶点按逆时针排列。
const vec2 corners[6] = vec2[](
    vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(1.0, 1.0),
    vec2(-1.0, -1.0), vec2(1.0, 1.0), vec2(-1.0, 1.0)
);

void main() {
    vec2 corner = corners[gl_VertexID];
    gl_Position = vec4(center + half_extent * corner, 0.0, 1.0);
    // stb_image 读取的第一行对应图片顶部。
    tex_coord = vec2(corner.x, -corner.y) * 0.5 + 0.5;
}
