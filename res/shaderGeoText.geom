#version 400 core

//geom layout
layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;

//data received from vertex shader
in VS_OUT
{
    vec2 texCoords;
    vec3 worldPosition;
} gs_in[];

//data passed to frag shader
out vec2 TexCoords;

//camera trasnform
uniform mat4 viewProjection;

//explosion settings
uniform float time;
uniform float magnitude;
uniform float explosionSpeed;

//noise settings
uniform sampler2D explosionNoiseTexture;
uniform bool useExplosionNoise;
uniform float explosionNoiseStrength;

//calc triangles worldspace
vec3 GetNormal()
{
    vec3 edge1 = gs_in[1].worldPosition - gs_in[0].worldPosition;
    vec3 edge2 = gs_in[2].worldPosition - gs_in[0].worldPosition;

    return normalize(cross(edge1, edge2));
}

//gwt consistent noise valuse for each triangle
float GetTriangleNoise()
{
    ivec2 noiseSize = textureSize(explosionNoiseTexture, 0);

    //convert triangleid into texture coords
    int triangleID = gl_PrimitiveIDIn;

    ivec2 noiseCoordinate = ivec2(triangleID % noiseSize.x, (triangleID / noiseSize.x) % noiseSize.y);

    //get noise value
    return texelFetch(explosionNoiseTexture, noiseCoordinate, 0).r;
}

void main()
{
    //calc face normal :D
    vec3 normal = GetNormal();

    float explosionAmount = ((sin(time * explosionSpeed) + 1.0) / 2.0) * magnitude;

//vary displacement using noise texture
if (useExplosionNoise)
{
    float noiseValue = GetTriangleNoise();
    float noiseMultiplier = mix(1.0 - explosionNoiseStrength, 1.0 + explosionNoiseStrength, noiseValue);
    explosionAmount *= noiseMultiplier;
}

vec3 displacement = normal * explosionAmount;

    //displace each vertex in world space
    for (int i = 0; i < 3; i++)
    {
        vec3 explodedPosition = gs_in[i].worldPosition + displacement;
        //convert world pos to clip space
        gl_Position = viewProjection * vec4(explodedPosition, 1.0);
        TexCoords = gs_in[i].texCoords;
        EmitVertex();
    }
    EndPrimitive();
}