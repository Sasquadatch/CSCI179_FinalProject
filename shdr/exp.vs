#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;

uniform mat4 projection;
uniform mat4 modelView;
uniform vec3 uPartPos;
uniform float uPartScale;

out vec2 vTexCoord;

void main() {
    vTexCoord = aTexCoord;
    vec3 worldPos = aPos * uPartScale + uPartPos;
    gl_Position = projection * modelView * vec4(worldPos, 1.0);
}