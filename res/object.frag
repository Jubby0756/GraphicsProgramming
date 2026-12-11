#version 450

// Shared by object.vert and instanced.vert. One directional light and a
// colour taken from the world position, so every copy is tinted differently
// without any per-object data reaching the fragment shader.
in vec3 worldPos;
in vec3 worldNormal;
in vec2 texCoord;

out vec4 FragColour;

const vec3 LIGHT_DIR = normalize(vec3(0.4, 1.0, 0.3));
const float AMBIENT = 0.30;

uniform sampler2D asteroidTexture;//texture used for asteroids

void main()
{
	vec3 N = normalize(worldNormal);//replaces og pos based colouring WITH asteroid texture :))
	float ndl = max(dot(N, LIGHT_DIR), 0.0);
	vec3 tint = texture(
    asteroidTexture,
    vec2(texCoord.x, 1.0 - texCoord.y)).rgb;
	FragColour = vec4(tint * (AMBIENT + (1.0 - AMBIENT) * ndl), 1.0);//combines texture with lighting
}
