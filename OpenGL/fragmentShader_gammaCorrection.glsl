#version 330 core

layout(location = 0) out vec4 fragmentColor;

in vec2 tCoord;

uniform sampler2D fboTexture;
uniform float gamma;

void main()
{
    vec3 color = texture(fboTexture, tCoord).rgb;

    fragmentColor = vec4(
        pow(max(color, vec3(0.0)), vec3(1.0 / gamma)),
        1.0
    );
}