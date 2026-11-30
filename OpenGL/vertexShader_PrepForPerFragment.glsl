#version 330 core

layout(location = 0) in vec3 in_Position;
layout(location = 1) in vec3 in_Normal;
layout(location = 2) in vec2 in_TexCoord;

uniform mat4 projMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;
uniform mat4 normalMatrix;

uniform vec4 lightPosWorld;

out vec4 normal;
out vec4 lightDir;
out vec3 worldPosition;

// New texture coordinate output
out vec2 tCoord;

void main(void)
{
    vec4 vertexWorldPos =
        modelMatrix * vec4(in_Position, 1.0);

    worldPosition = vertexWorldPos.xyz;

    normal = normalize(
        normalMatrix * vec4(in_Normal, 0.0)
    );

    lightDir = vec4(
        normalize(
            lightPosWorld.xyz -
            vertexWorldPos.xyz
        ),
        0.0
    );

    // Pass texture coordinates to rasterizer.
    tCoord = in_TexCoord;

    gl_Position =
        projMatrix *
        viewMatrix *
        vertexWorldPos;
}