#version 400 core

//vertex attributes
layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec2 tc;

//model transform
//slughlt modified to allow explosion calc
uniform mat4 model;

//data passed to geometry shader
out VS_OUT
{
    vec2 texCoords;
    vec3 worldPosition;
} vs_out;

void main()
{
    //convert local position to world space
    vec4 worldPosition = model * vec4(VertexPosition, 1.0);

    vs_out.worldPosition = worldPosition.xyz;//passes world pos + texture coord to geom shader
    vs_out.texCoords = tc;

    //projection is handled by the geometry shader
    gl_Position = worldPosition;
}