#version 330 core
layout (location = 0) in vec3 aPos;
//newnewnew additional vertex attributes to allow surface texturing
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

out vec3 Normal;//DATA PASSED to frag shader
out vec3 Position;
out vec2 TexCoords;

uniform mat4 transform;
uniform mat4 model;

void main()
{
    Normal = mat3(transpose(inverse(model))) * aNormal;//transforms normals using inverse transpose matrix
    Position = vec3(model * vec4(aPos, 1.0));//calcs pos for reflection mapping
    gl_Position = transform * vec4(aPos, 1.0);//transforms vertex pos into clipspace
    TexCoords = aTexCoord;//passes texture coord
}  