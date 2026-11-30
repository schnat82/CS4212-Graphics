#version 330 core

layout(location = 0) out vec4 fragmentColor;

uniform vec3 diffuseComponent;
uniform vec3 specularComponent;
uniform float phongExponent;

uniform vec3 eyePosWorld;
uniform vec4 lightPosWorld;

// Texture units
uniform sampler2D textureUnit;
uniform sampler2D specularTextureUnit;

// Allow previous shaders to work without textures.
uniform bool useTexture;
uniform bool useSpecularTexture;

in vec4 normal;
in vec4 lightDir;
in vec3 worldPosition;
in vec2 tCoord;

void main(void)
{
    vec3 N = normalize(normal.xyz);

    vec3 L = normalize(
        lightPosWorld.xyz - worldPosition
    );

    vec3 V = normalize(
        eyePosWorld - worldPosition
    );

    vec3 H = normalize(L + V);

    float ndotl = max(dot(N, L), 0.0);

    float specular = ndotl > 0.0
        ? pow(max(dot(N, H), 0.0),
              phongExponent)
        : 0.0;

    vec3 kd = diffuseComponent;
    vec3 ks = specularComponent;

    // Replace diffuse coefficient with texel.
    if (useTexture)
    {
        kd = texture(textureUnit, tCoord).rgb;
    }

    // Optional specular texture for Earth.
    if (useSpecularTexture)
    {
        ks *= texture(
            specularTextureUnit, tCoord
        ).rgb;
    }

    vec3 diffuseShading = kd * ndotl;
    vec3 specularShading = ks * specular;

    fragmentColor = vec4(
        diffuseShading + specularShading,
        1.0
    );
}