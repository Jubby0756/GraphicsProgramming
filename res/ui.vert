#version 330 core

layout (location = 0) in vec2 vertexPosition;

uniform mat4 projection;
uniform vec2 position;
uniform vec2 size;

void main()
{
    vec2 screenPosition = vertexPosition * size + position;//scales + pos rectangle in screen
    gl_Position = projection * vec4(screenPosition, 0.0, 1.0);//converts coords into clip space
}