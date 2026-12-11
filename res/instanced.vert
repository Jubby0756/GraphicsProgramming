#version 450

// Task 2 onward: one draw for every copy. The model matrices sit in a shader
// storage buffer, one per instance, and gl_InstanceID says which one is mine.
layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec2 VertexTexCoord;
layout (location = 2) in vec3 VertexNormal;

layout (std140, binding = 0) uniform CameraBlock
{
	mat4 view;
	mat4 projection;
	vec3 cameraPos;
	float pad;
} cam;

// std430: a mat4 is 64 bytes with no padding, so the C++ side is a plain
// array of glm::mat4. Bound with glBindBufferBase or glBindBufferRange at 2.
// gl_InstanceID counts from 0 for every draw, so when one buffer holds the
// matrices of several draws, bind the range that belongs to this draw.
layout (std430, binding = 2) readonly buffer Models
{
	mat4 model[];
};

out vec3 worldPos;
out vec3 worldNormal;
out vec2 texCoord;
const float DEFORMATION_STRENGTH = 0.45;
const float NOISE_FREQUENCY = 2.0;

float hash(uint seed)
{
    seed ^= seed >> 16u;
    seed *= 0x7feb352du;
    seed ^= seed >> 15u;
    seed *= 0x846ca68bu;
    seed ^= seed >> 16u;

    return float(seed >> 8u) / 16777215.0;
}

//smooths 1d value noise
float smoothNoise(float value, uint seed)
{
    uint cell = uint(floor(value));
    float fraction = fract(value);

    float a = hash(cell + seed);
    float b = hash(cell + seed + 1u);

    //smooths cubic interpolation
    float weight = fraction * fraction *
        (3.0 - 2.0 * fraction);
    return mix(a, b, weight);
}

void main()
{
	mat4 m = model[gl_InstanceID];
	vec3 deformedPosition = VertexPosition;
	uint instanceSeed = uint(gl_InstanceID);//uses this to give each asteoid its own noise seed

	float noiseCoord = abs(dot(VertexPosition, vec3(1.0, 0.7, 0.3))) * NOISE_FREQUENCY;
	float noiseValue = smoothNoise(noiseCoord, instanceSeed);
	float displacement = (noiseValue * 2.0 - 1.0) * DEFORMATION_STRENGTH;//this creates the irregular shape yayay
	deformedPosition += normalize(VertexNormal) * displacement;//proc deforming for ateroids

	vec4 wp = m * vec4(deformedPosition, 1.0);//transforms vertex into world space
	worldPos = wp.xyz;
	worldNormal = mat3(m) * VertexNormal;
	texCoord = VertexTexCoord;
	gl_Position = cam.projection * cam.view * wp;
}
