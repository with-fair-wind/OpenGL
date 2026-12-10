#version 330 core
in vec3 vertex_color;
out vec4 frag_color;
uniform float brightness;

void main()
{
    frag_color = vec4(vertex_color * brightness, 1.0);
}
