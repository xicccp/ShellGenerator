#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 texCoord;

uniform mat4 mvp;
uniform mat4 model;
uniform mat3 normalMatrix;

out vec3 fragmentNormal;
out vec3 fragmentPosition;
out vec2 fragmentTexCoord;

void main()
{
    vec4 worldPosition = model * vec4(position, 1.0);

    gl_Position = mvp * vec4(position, 1.0);

    fragmentPosition = worldPosition.xyz;
    fragmentNormal = normalMatrix * normal;
    fragmentTexCoord = texCoord;
}