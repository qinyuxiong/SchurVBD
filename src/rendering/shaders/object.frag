#version 440

in vec3 FragPos;
in vec3 Normal;

out vec4 fragColor;

uniform vec3  baseColor;
uniform float metallic;
uniform float roughness;

uniform vec3  mainLightDirection;
uniform vec3  mainLightColor;
uniform float mainLightScale;

uniform vec3  cameraLightColor;
uniform float cameraLightScale;

uniform vec3  ambientColor;
uniform float ambientScale;

uniform vec3 viewPos;

const float PI = 3.14159265359;

float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float nom   = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / max(denom, 0.001);
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;

    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2  = GeometrySchlickGGX(NdotV, roughness);
    float ggx1  = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 EvalPBR(vec3 baseColor, float metallic, float roughness,
             vec3 N, vec3 V, vec3 L, vec3 F0)
{
    vec3 H = normalize(V + L);

    float NDF = DistributionGGX(N, H, roughness);
    float G   = GeometrySmith(N, V, L, roughness);
    vec3  F   = fresnelSchlick(clamp(dot(H, V), 0.0, 1.0), F0);

    vec3  specular    = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0);
    specular /= max(denominator, 0.001);

    vec3 kS = F;
    vec3 kD = (1.0 - kS) * (1.0 - metallic);

    float NdotL = max(dot(N, L), 0.0);
    return (kD * baseColor / PI + specular) * NdotL;
}

vec3 GetNormal()
{
    if (length(Normal) > 0.001)
        return normalize(Normal);

    vec3 X = dFdx(FragPos);
    vec3 Y = dFdy(FragPos);
    return normalize(cross(X, Y));
}

void main()
{
    vec3 N = GetNormal();
    vec3 V = normalize(viewPos - FragPos);

    if (dot(N, V) < 0.0)
        N = -N;

    vec3 F0 = mix(vec3(0.04), baseColor, metallic);

    vec3 Lo = vec3(0.0);

    {
        vec3 L = normalize(mainLightDirection);
        vec3 brdf = EvalPBR(baseColor, metallic, roughness, N, V, L, F0);
        Lo += brdf * mainLightColor * mainLightScale;
    }

    {
        vec3 brdf = EvalPBR(baseColor, metallic, roughness, N, V, V, F0);
        Lo += brdf * cameraLightColor * cameraLightScale;
    }

    vec3 ambient = ambientColor * ambientScale * baseColor;

    vec3 color = ambient + Lo;
    fragColor = vec4(color, 1.0);
}
