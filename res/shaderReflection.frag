#version 330 core
out vec4 FragColor;

in vec3 Normal;
in vec3 Position;
in vec2 TexCoords;

uniform vec3 cameraPos;
uniform samplerCube skybox;
uniform sampler2D surfaceTexture;//more surface texture + changeable reflection strength
uniform float reflectionStrength;



void main()
{             
    vec3 I = normalize(Position - cameraPos);
    vec3 R = reflect(I, normalize(Normal));
    
    vec4 color = texture(surfaceTexture, TexCoords);
    
    vec4 mapping;//samples object surface texture
    mapping = vec4(texture(skybox, R).rgb, 1.0);
   
    FragColor = vec4(mix(color.rgb, mapping.rgb, reflectionStrength), 1.0);
}