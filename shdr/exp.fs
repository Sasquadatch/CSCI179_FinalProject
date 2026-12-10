#version 330 core
in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D uSpriteTex;
uniform float uAlpha; // pass drops[i].alpha / 100.0f

void main() {
    // Center coordinates (-1.0 to 1.0) for radial falloff even without a soft texture
    vec2 centered = vTexCoord * 2.0 - 1.0;
    float dist = length(centered);
    float radialGlow = clamp(1.0 - dist, 0.0, 1.0);
    radialGlow = pow(radialGlow, 1.8);

    vec4 texSample = texture(uSpriteTex, vTexCoord);
    float intensity = radialGlow * texSample.a * uAlpha;

    // Hot white-yellow center -> fiery orange -> deep red fade
    vec3 hotCore = vec3(1.0, 0.95, 0.65);
    vec3 midFlame = vec3(1.0, 0.42, 0.05);
    vec3 outerSpark = vec3(0.85, 0.12, 0.02);

    vec3 color = mix(outerSpark, midFlame, smoothstep(0.0, 0.5, intensity));
    color = mix(color, hotCore, smoothstep(0.5, 1.0, intensity));

    FragColor = vec4(color * 1.4, clamp(intensity, 0.0, 1.0));
}