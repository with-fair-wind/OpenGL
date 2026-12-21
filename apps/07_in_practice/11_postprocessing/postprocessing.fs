#version 330 core
in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D scene;
uniform vec2 offsets[9];
uniform int edge_kernel[9];
uniform float blur_kernel[9];
uniform bool chaos;
uniform bool confuse;
uniform bool shake;

void main() {
    vec3 taps[9];
    if (chaos || (shake && !confuse)) {
        for (int i = 0; i < 9; ++i)
            taps[i] = texture(scene, tex_coord + offsets[i]).rgb;
    }

    vec3 color = vec3(0.0);
    if (chaos) {
        for (int i = 0; i < 9; ++i)
            color += taps[i] * float(edge_kernel[i]);
    } else if (confuse) {
        color = vec3(1.0) - texture(scene, tex_coord).rgb;
    } else if (shake) {
        for (int i = 0; i < 9; ++i)
            color += taps[i] * blur_kernel[i];
    } else {
        color = texture(scene, tex_coord).rgb;
    }
    frag_color = vec4(color, 1.0);
}
