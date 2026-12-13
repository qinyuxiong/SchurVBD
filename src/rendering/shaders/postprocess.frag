#version 440

layout(location = 0) in vec2 texCoord;

layout(location = 0) uniform sampler2D uScreenTexture;

layout(location = 0) out vec4 fragColor;

vec3 ReinhardTonemap(vec3 v)
{
	return v / (1.0f + v);
}

vec3 GammaCorrect(vec3 v)
{
	float gamma = 2.2;
	return pow(v, vec3(1.0 / gamma));
}

void main(void)
{
    vec3 color = texture(uScreenTexture, texCoord).rgb;
    color = ReinhardTonemap(color);
    color = GammaCorrect(color);
    fragColor = vec4(color, 1.0);
}
