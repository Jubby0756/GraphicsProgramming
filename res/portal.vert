#version 330 core

layout (location = 0) in vec3 vertexPosition;
layout (location = 1) in vec2 vertexTexCoord;
out vec2 TexCoords;
uniform mat4 transform;

void main()
{
    TexCoords = vertexTexCoord;//passes texture coords to frag shader
    gl_Position = transform * vec4(vertexPosition, 1.0);//transforms into clip space
}