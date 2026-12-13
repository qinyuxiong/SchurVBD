#version 440

layout(location = 0) in vec2 texCoord;

layout(location = 0) uniform sampler2D uScreenTexture;
layout(location = 2) uniform vec2  uInvTexSize;
layout(location = 3) uniform vec2  uFxaaParams;

layout(location = 0) out vec4 fragColor;

const float FXAA_SPAN_MAX      = 8.0;
const float FXAA_REDUCE_MUL    = 1.0 / 8.0;
const float FXAA_REDUCE_MIN    = 1.0 / 128.0;
const float FXAA_SUBPIX_TRIM   = 1.0 / 4.0;
const float FXAA_SUBPIX_TRIM_SCALE = 1.0 / (1.0 - FXAA_SUBPIX_TRIM);

float luma(vec3 rgb)
{
    return dot(rgb, vec3(0.299, 0.587, 0.114));
}

vec3 reinhardTonemap(vec3 v)
{
    return v / (1.0 + v);
}

vec3 gammaCorrect(vec3 v)
{
    return pow(v, vec3(1.0 / 2.2));
}

void main()
{
    vec2 invScreen = uInvTexSize;

    vec3 rgbC  = texture(uScreenTexture, texCoord).rgb;
    vec3 rgbN  = texture(uScreenTexture, texCoord + vec2( 0.0,        -invScreen.y)).rgb;
    vec3 rgbS  = texture(uScreenTexture, texCoord + vec2( 0.0,         invScreen.y)).rgb;
    vec3 rgbW  = texture(uScreenTexture, texCoord + vec2(-invScreen.x,  0.0)).rgb;
    vec3 rgbE  = texture(uScreenTexture, texCoord + vec2( invScreen.x,  0.0)).rgb;
    vec3 rgbNE = texture(uScreenTexture, texCoord + vec2( invScreen.x, -invScreen.y)).rgb;
    vec3 rgbNW = texture(uScreenTexture, texCoord + vec2(-invScreen.x, -invScreen.y)).rgb;
    vec3 rgbSE = texture(uScreenTexture, texCoord + vec2( invScreen.x,  invScreen.y)).rgb;
    vec3 rgbSW = texture(uScreenTexture, texCoord + vec2(-invScreen.x,  invScreen.y)).rgb;

    float lC  = luma(rgbC);
    float lN  = luma(rgbN);
    float lS  = luma(rgbS);
    float lW  = luma(rgbW);
    float lE  = luma(rgbE);
    float lNE = luma(rgbNE);
    float lNW = luma(rgbNW);
    float lSE = luma(rgbSE);
    float lSW = luma(rgbSW);

    float lMin = min(lC, min(min(lN, lS), min(lW, lE)));
    float lMax = max(lC, max(max(lN, lS), max(lW, lE)));
    float lRange = lMax - lMin;

    float contrastThreshold = uFxaaParams.x;
    if (lRange < max(contrastThreshold, contrastThreshold * lMax))
    {
        vec3 color = reinhardTonemap(rgbC);
        color = gammaCorrect(color);
        fragColor = vec4(color, 1.0);
        return;
    }

    float edgeVert = abs(-2.0 * lN + lNW + lNE)
                   + abs(-2.0 * lC + lW  + lE ) * 2.0
                   + abs(-2.0 * lS + lSW + lSE);
    float edgeHorz = abs(-2.0 * lW + lNW + lSW)
                   + abs(-2.0 * lC + lN  + lS ) * 2.0
                   + abs(-2.0 * lE + lNE + lSE);

    bool horzSpan = edgeHorz >= edgeVert;

    float lengthSign = horzSpan ? -invScreen.y : -invScreen.x;
    float l1 = horzSpan ? lN : lW;
    float l2 = horzSpan ? lS : lE;
    float gradient = abs(lC - l1);
    float gradient2 = abs(lC - l2);
    if (gradient2 > gradient)
        lengthSign = -lengthSign;

    vec2 pos1 = texCoord;
    vec2 pos2 = texCoord;
    vec2 edgeStep = horzSpan
        ? vec2(invScreen.x, 0.0)
        : vec2(0.0, invScreen.y);

    float l1a = l1;
    float l2a = l2;
    for (int i = 0; i < int(FXAA_SPAN_MAX); ++i)
    {
        pos1 -= edgeStep;
        pos2 += edgeStep;
        l1a = luma(texture(uScreenTexture, pos1).rgb);
        l2a = luma(texture(uScreenTexture, pos2).rgb);
        if (abs(l1a - lC) >= lRange && abs(l2a - lC) >= lRange)
            break;
    }

    float lAve = (lN + lS + lW + lE) * 0.25;
    float lDiff = abs(lAve - lC) / lRange;
    float blendSub = max(0.0, lDiff - FXAA_SUBPIX_TRIM) * FXAA_SUBPIX_TRIM_SCALE;
    blendSub = min(uFxaaParams.y, blendSub);

    float dst1 = horzSpan ? abs(pos1.x - texCoord.x) : abs(pos1.y - texCoord.y);
    float dst2 = horzSpan ? abs(pos2.x - texCoord.x) : abs(pos2.y - texCoord.y);
    float dstTotal = dst1 + dst2;
    float pixelOffset = dstTotal > 0.0 ? (-dst1 / dstTotal) + 0.5 : 0.0;
    pixelOffset *= lengthSign;

    vec2 posEdge = texCoord;
    if (horzSpan)
        posEdge.y += pixelOffset;
    else
        posEdge.x += pixelOffset;

    vec3 rgbEdge = texture(uScreenTexture, posEdge).rgb;

    vec3 rgbBlurred = (rgbC + rgbN + rgbS + rgbW + rgbE + rgbNE + rgbNW + rgbSE + rgbSW) / 9.0;
    vec3 color = mix(rgbEdge, rgbBlurred, blendSub);

    color = reinhardTonemap(color);
    color = gammaCorrect(color);
    fragColor = vec4(color, 1.0);
}
