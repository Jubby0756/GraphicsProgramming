#version 400 core

in vec2 TexCoords;
out vec4 fragcolor;
vec2 temp;

uniform sampler2D diffuse;

void main()
{
    temp = TexCoords;
    temp.y = 1.0 - TexCoords.y;
    //componsate as the uv mapped was flipped upon export
    fragcolor = texture(diffuse, temp);
   
}