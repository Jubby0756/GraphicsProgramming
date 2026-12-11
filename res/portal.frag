#version 330 core

in vec2 TexCoords;
out vec4 FragColor;

uniform float time;
uniform float animationSpeed;
uniform float distortionStrength;
uniform sampler2D portalTexture;//newww links camera framebuffer textures
uniform vec2 screenResolution;

float hash(vec2 p) //generates pseudo rand values for NOSIE
{
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}



float noise(vec2 p)
{
    vec2 i = floor(p);//identifies gridcell

    vec2 f = fract(p);//calc fractional pso

    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));

    //smooth
    vec2 u = f * f * (3.0 - 2.0 * f);

    //return
    float top = mix(a, b, u.x);
    float bottom = mix(c, d, u.x);
    return mix(top, bottom, u.y);
}



float fbm(vec2 p) //fbm (combines layers of nosie)
{
    //init
    float value = 0.0;
    float amplitude = 0.5;
    const int octaves = 4;

    //iterates through octaves
    for (int i = 0; i < octaves; i++)
    {
        value += noise(p) * amplitude;
        p *= 2.0;
        amplitude *= 0.5;
    }

    return value;
}



void main()
{
    //remaps uv coords
    vec2 uv = TexCoords * 2.0 - 1.0;
    float radius = length(uv);
    float angle = radius > 0.0001 ? atan(uv.y, uv.x) : 0.0;

    //discards outside set boundary
    if (radius > 1.0)
    {
        discard;
    }

    //radial waves + noise = distortion
    float energyNoise = fbm(uv * 4.0 + vec2(time * 0.2, time * -0.15));
    float distortion = sin(20.0 * radius + 3.0 * angle + 2.0 * time) * distortionStrength;
    distortion += (energyNoise - 0.46875) * distortionStrength;

    //calc coordinates
    vec2 screenUV = gl_FragCoord.xy / screenResolution;

    //applies distortion
    vec2 portalUV = screenUV + uv * distortion * 0.002;

    //prevents sampling outwith framebuffer
    portalUV = clamp(portalUV, vec2(0.0), vec2(1.0));
    //samples 2nd camera texture
    vec3 sceneColour = texture(portalTexture, portalUV).rgb;

    float swirl = sin(5.0 * (angle + distortion) + 12.0 * radius - time * animationSpeed);
    swirl = swirl * 0.5 + 0.5;
    float edge = smoothstep(0.7, 1.0, radius);
    vec3 innerColour = vec3(0.02, 0.25, 0.08);
    vec3 swirlColour = vec3(0.1, 0.9, 0.25);
    vec3 edgeColour = vec3(0.7, 1.0, 0.3);
    vec3 interiorColour = mix(innerColour, swirlColour, swirl);
    interiorColour *= mix(0.6, 1.4, energyNoise);

    //blends camera view with proc energy
    vec3 portalColour = mix(sceneColour, interiorColour, 0.15);

    //ups proc energy --> portals set boundary
    float energyBlend = smoothstep(0.55, 0.9, radius);
    portalColour = mix(portalColour, interiorColour, energyBlend);

    //applies GLOW :)))
    vec3 finalColour = mix(portalColour, edgeColour, edge);
    FragColor = vec4(finalColour, 1.0);
}