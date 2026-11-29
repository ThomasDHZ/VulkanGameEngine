#version 460
#extension GL_ARB_separate_shader_objects : enable
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_ARB_gpu_shader_int64 : require
#extension GL_KHR_vulkan_glsl : enable
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_buffer_reference2 : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

#include "Lights.glsl"
#include "Constants.glsl"
#include "MeshPropertiesBuffer.glsl"
#include "SceneDataBuffer.glsl"

layout(push_constant) uniform LightingPushConstants
{
    float    PointLightShadowMapCellSize;
    int      PointLightViewIndex;
    uint64_t SceneDataBufferPtr;
    uint64_t MeshPropertiesBufferPtr;
    uint64_t LightPropertiesBufferPtr;
    uint64_t TextureHeaderBufferPtr;
} lightingPushConstant;

SceneDataBuffer sceneData = GetSceneDataBuffer(lightingPushConstant.SceneDataBufferPtr);

layout(binding = 1) buffer BindlessBuffer
{
    uint64_t MeshOffset;
    uint MeshCount;
    uint MeshSize;
    uint64_t MaterialOffset;
    uint MaterialCount;
    uint MaterialSize;
    uint64_t DirectionalLightOffset;
    uint DirectionalLightCount;
    uint DirectionalLightSize;
    uint64_t PointLightOffset;
    uint PointLightCount;
    uint PointLightSize;
    uint64_t Texture2DOffset;
    uint Texture2DCount;
    uint Texture2DSize;
    uint64_t Texture3DOffset;
    uint Texture3DCount;
    uint Texture3DSize;
    uint64_t TextureCubeMapOffset;
    uint TextureCubeMapCount;
    uint TextureCubeMapSize;
    uint Data[];
} bindlessBuffer;

layout(binding = 2) uniform samplerCube CubeMap[];
layout(binding = 3) uniform sampler2D TextureMap[];
layout(binding = 4) uniform sampler3D Texture3DMap[];
layout(binding = 5) buffer MeshDataBuffer
{
    MemoryPoolHeader Header;
    uint Data[];
} meshData;

MeshProperitiesBuffer GetMeshData(uint index) 
{
    MeshProperitiesBuffer mesh;
    if (index >= meshData.Header.ObjectCount) 
    {
        mesh.MaterialIndex = 0u;
        mesh.MeshLayerIndex = 0;
        mesh.MeshTransform = mat4(1.0);
        return mesh;
    }

    uint offset = index * (meshData.Header.ObjectSize / 4u);
    mesh.MaterialIndex = meshData.Data[offset++];
    mesh.MeshLayerIndex = int(meshData.Data[offset++]);
    mesh.MeshTransform = mat4(
        uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]),
        uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]),
        uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]),
        uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]), uintBitsToFloat(meshData.Data[offset++]));
    return mesh;
}
#include "MaterialPropertiesBuffer.glsl"

layout(set = 1, binding = 0, input_attachment_index = 0) uniform subpassInput PositionInput;
layout(set = 1, binding = 1, input_attachment_index = 1) uniform subpassInput AlbedoInput;
layout(set = 1, binding = 2, input_attachment_index = 2) uniform subpassInput NormalDataInput;
layout(set = 1, binding = 3, input_attachment_index = 3) uniform subpassInput MROInput;
layout(set = 1, binding = 4, input_attachment_index = 4) uniform subpassInput FeatureAInput;
layout(set = 1, binding = 5, input_attachment_index = 5) uniform subpassInput FeatureBInput;
layout(set = 1, binding = 6, input_attachment_index = 6) uniform subpassInput FeatureCInput;
layout(set = 1, binding = 7, input_attachment_index = 7) uniform subpassInput EmissionInput;
layout(set = 1, binding = 8, input_attachment_index = 8) uniform subpassInput depthInput;

layout(location = 0) in vec2 TexCoords;
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outBloom;

#include "BindlessHelpers.glsl"

const float IBL_EXPOSURE = 0.8f;
const float kFeatureEps  = 1e-3;
const uint FEAT_COAT         = 1u << 0;
const uint FEAT_SHEEN        = 1u << 1;
const uint FEAT_SSS          = 1u << 2;
const uint FEAT_TRANSMISSION = 1u << 3;
const uint FEAT_ANISO        = 1u << 4;
const uint FEAT_FILM         = 1u << 5;
const uint FEAT_TWO_SIDED    = 1u << 6;
const uint FEAT_COAT_NORMAL  = 1u << 7;
const uint FEAT_ALBEDO_ONLY  = 1u << 8;

Material UnpackMaterial();
vec3 DirectionalLightFunc(vec3 F0, vec3 V, Material material);
vec3 PointLightFunc(vec3 F0, vec3 V, Material material);
vec3 ImageBasedLighting(vec3 F0, vec3 V, vec3 N_ibl, vec3 R, Material material);
float DirectionalShadow(DirectionalLightBuffer light, vec3 worldPos, out vec3 tint);
vec2 PointLightAtlasUV(vec2 localUV, uint lightIndex, float cellSize);

void main()
{
    Material material = UnpackMaterial();
    if (material.Depth >= 0.9999)
    {
        vec3 ndc = vec3(TexCoords * 2.0 - 1.0, 1.0);
        vec4 viewPos = sceneData.InversePerspectiveProjection * vec4(ndc, 1.0);
        viewPos /= viewPos.w;
        vec3 worldDir = normalize((sceneData.InversePerspectiveView * vec4(normalize(viewPos.xyz), 0.0)).xyz);
        outColor = vec4(textureLod(CubeMap[sceneData.CubeMapId], worldDir, 0.0).rgb, 1.0);
        outBloom = vec4(0.0);
        return;
    }

    if ((material.FeatureMask & FEAT_ALBEDO_ONLY) != 0u)
    {
        outColor = vec4(material.Albedo, 1.0);
        outBloom = vec4(0.0);
        return;
    }

    vec3  toCamera  = sceneData.PerspectiveCameraPosition - material.Position;
    vec3  N         = material.Normal;
    vec3  V         = dot(toCamera, toCamera) > 1e-6 ? normalize(toCamera) : normalize(-sceneData.PerspectiveViewDirection);
    vec3  R         = reflect(-V, N);
    float F0d       = pow((material.IOR - 1.0) / (material.IOR + 1.0), 2.0);
    vec3  F0        = mix(vec3(F0d), material.Albedo, material.Metallic);

    vec3 Lo         = DirectionalLightFunc(F0, V, material);
         Lo        += PointLightFunc(F0, V, material);
    vec3 ambient    = ImageBasedLighting(F0, V, N, R, material);
    vec3 color      = ambient + Lo;

    outColor        = vec4(color, 1.0);
    outBloom        = vec4(material.Emission + max(color - vec3(1.0), vec3(0.0)), 1.0);
}

Material UnpackMaterial()
{
    vec4 positionAttachment = subpassLoad(PositionInput);
    vec4 albedoAttachment   = subpassLoad(AlbedoInput);
    vec4 normalAttachment   = subpassLoad(NormalDataInput);
    vec4 mroAttachment      = subpassLoad(MROInput);
    vec4 featureAAttachment = subpassLoad(FeatureAInput);
    vec4 featureBAttachment = subpassLoad(FeatureBInput);
    vec4 featureCAttachment = subpassLoad(FeatureCInput);
    vec4 emissionAttachment = subpassLoad(EmissionInput);
    vec4 depthAttachment    = subpassLoad(depthInput);

    vec2 sssW_coatW         = Unpack8bitPair(featureAAttachment.a);
    vec2 thick_coatR        = Unpack8bitPair(featureBAttachment.a);
    vec2 aniso              = Unpack8bitPair(featureCAttachment.r);
    vec2 film               = Unpack8bitPair(featureCAttachment.g);
    vec2 coatD_prof         = Unpack8bitPair(featureCAttachment.b);
    vec2 sheenR_sheenW      = Unpack8bitPair(featureCAttachment.a);

    Material m;
    m.Depth                 = depthAttachment.r;
    m.Position              = positionAttachment.xyz;
    m.Albedo                = albedoAttachment.rgb;
    m.Metallic              = mroAttachment.r;
    m.Roughness             = mroAttachment.g;
    m.AmbientOcclusion      = mroAttachment.b;
    m.IOR                   = mroAttachment.a * 2.0 + 1.0;
    m.Normal                = normalize(OctahedronDecode(normalAttachment.xy * 2.0 - 1.0));
    m.Emission              = emissionAttachment.rgb;

    m.SheenColor            = featureAAttachment.rgb;
    m.SheenRoughness        = sheenR_sheenW.x;
    m.SheenWeight           = sheenR_sheenW.y;
    m.SSSColor              = featureBAttachment.rgb;
    m.SSSWeight             = sssW_coatW.x;
    m.SSSProfile            = coatD_prof.y;
    m.Thickness             = thick_coatR.x;
    m.CoatColor             = vec3(1.0);
    m.CoatWeight            = sssW_coatW.y;
    m.CoatRoughness         = thick_coatR.y;
    m.CoatDarkening         = coatD_prof.x;
    m.Anisotropy            = aniso.x;
    m.AnisotropyRotation    = aniso.y;
    m.ThinFilmWeight        = film.x;
    m.ThinFilmThickness     = film.y;
    m.FeatureMask           = uint(normalAttachment.b * 65535.0 + 0.5);
    m.SelfShadow            = normalAttachment.a;
    m.ShadingModel          = 0u;
    return m;
}

vec3 DirectionalLightFunc(vec3 F0, vec3 V, Material material)
{
    vec3 Lo = vec3(0.0);
    for (uint x = 0; x < bindlessBuffer.DirectionalLightCount; ++x)
    {
        const DirectionalLightBuffer light = GetDirectionalLight(x);
        if (light.LightActive != 1u) continue;

        vec3 L = normalize(-light.LightDirection);
        vec3 N = material.Normal;
        vec3 H = normalize(V + L);

        float NdotL = dot(N, L);

        float NdotV = max(dot(N, V), 0.0);
        float sss = clamp(material.SSSWeight, 0.0, 1.0);

        vec3 tint;
        float shadow = DirectionalShadow(light, material.Position, tint);
        tint = mix(vec3(1.0), pow(max(tint, vec3(1e-4)), vec3(1.6)), 1.0 - step(0.98, dot(tint, vec3(0.333))));
        vec3 transmittance = (tint * 2.0f) * shadow;     
        vec3 radiance = light.LightColor * light.LightIntensity * transmittance;
        if (NdotL <= 0.0)
        {
            float viewRim = pow(clamp(1.0 - NdotV, 0.0, 1.0), 5.0);
            float facing  = smoothstep(0.2, 0.6, dot(normalize(N.xy), normalize(L.xy)));
            float rim     = viewRim * facing;
            Lo += material.Albedo * rim * radiance * 0.25;
            Lo += material.SSSColor * rim * sss * radiance * 0.5;
            continue;
        }

        radiance *= material.SelfShadow;
        Lo += SubSurfaceScatteringData(material, N, L) * radiance;

        vec3 T, B;
        AnisoFrame(N, material.AnisotropyRotation, T, B);
        float NDF = DistributionGGX_Aniso(N, T, B, H, material.Roughness, material.Anisotropy);
        float G   = GeometrySmith(N, V, L, material.Roughness);
        vec3  F   = fresnelSchlickRoughness(max(dot(H, V), 0.0), F0, material.Roughness);
        vec3  kD  = (vec3(1.0) - F) * (1.0 - material.Metallic);
        vec3  spec = (NDF * G * F) / max(4.0 * NdotV * NdotL, 1e-4);
        spec = ThinFilm(spec, material, max(dot(H, V), 0.0));

        vec3 base = (kD * material.Albedo / PI + spec) * radiance * NdotL;
        if (material.CoatWeight > 0.0)
        {
            float coatF = CoatFresnel(N, V, material.CoatWeight);
            base *= mix(1.0, material.CoatDarkening, material.CoatWeight);
            base *= (1.0 - coatF);
        }
        base += SheenData(material, N, V) * radiance * NdotL;
        Lo += base;
        Lo += ClearCoat(material, N, V, L, H, radiance, NdotL);
    }
    return Lo;
}

float DirectionalShadow(DirectionalLightBuffer light, vec3 worldPos, out vec3 tint)
{
    tint = vec3(1.0);
    vec4 ls = light.LightSpaceMatrix * vec4(worldPos, 1.0);
    vec3 p  = ls.xyz / ls.w;
    vec2 uv = p.xy * 0.5 + 0.5;
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0))))
        return 1.0;

    vec4 tintSample = texture(TextureMap[sceneData.DirectionalLightShadowTintMapId], uv);
    float texel = light.ShadowSoftness / textureSize(TextureMap[sceneData.DirectionalLightShadowMapId], 0).x;
    float bias  = light.ShadowBias * 0.001;
    float sum = 0.0;
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            float d = texture(TextureMap[sceneData.DirectionalLightShadowMapId], uv + vec2(x, y) * texel).r;
            sum += (p.z - bias > d) ? 0.0 : 1.0;
        }
    }
    if (tintSample.a < 0.1 || dot(tintSample.rgb, vec3(0.333)) > 0.98) tint = vec3(1.0);     
    else tint = tintSample.rgb; 
    return  mix(1.0, sum / 9.0, light.ShadowStrength);
}

vec3 PointLightFunc(vec3 F0, vec3 V, Material material)
{
    vec3 Lo = vec3(0.0);
    for (uint x = 0; x < bindlessBuffer.PointLightCount; ++x)
    {
        const PointLightBuffer light = GetPointLight(x);
        if (light.LightActive != 1u) continue;

        float spriteLayer = material.Position.z / SpriteLayerSpacing;
        vec2 toLightXY = light.LightPosition.xy - material.Position.xy;
        float distance = length(toLightXY);
        if (distance > light.LightRadius) continue;

        float d = max(distance, 1.0);
        float window = clamp(1.0 - pow(d / light.LightRadius, 4.0), 0.0, 1.0);
        float atten = (window * window) / (d * d);

        vec3 lightPos = vec3(light.LightPosition.xy, light.LightLayer * SpriteLayerSpacing);
        float currentDist = length(material.Position - lightPos);

        vec4 lightClip = light.LightSpaceMatrix[lightingPushConstant.PointLightViewIndex] * vec4(material.Position, 1.0);
        vec3 lightNDC  = lightClip.xyz / lightClip.w;

        vec2 localUV = lightNDC.xy * 0.5 + 0.5;
        vec2 atlasUV = PointLightAtlasUV(localUV, x, 0.125f);

        float closest = 1.0;
        if (all(greaterThanEqual(atlasUV, vec2(0.0))) && all(lessThanEqual(atlasUV, vec2(1.0)))) closest = texture(TextureMap[sceneData.PointLightShadowMapId], atlasUV).r;

        float bias = light.ShadowBias;
        float shadow = (currentDist / light.LightRadius - bias > closest) ? 0.0 : 1.0;
        shadow = mix(1.0, shadow, light.ShadowStrength);

        float z = (light.LightLayer - spriteLayer) * SpriteLayerSpacing;

        vec3 L = normalize(vec3(toLightXY, z));
        vec3 H = normalize(V + L);
        vec3 N = material.Normal;
        float NdotV = max(dot(N, V), 0.0);
        float NdotL = dot(N, L);
    
        vec3 tint = vec3(1.0);
        if (all(greaterThanEqual(atlasUV, vec2(0.0))) && all(lessThanEqual(atlasUV, vec2(1.0))))
        {
            vec4 tintSample = texture(TextureMap[sceneData.PointLightShadowTintMapId], atlasUV);
            if (tintSample.a >= 0.1 && dot(tintSample.rgb, vec3(0.333)) <= 0.98)
                tint = tintSample.rgb;
        }
        tint = mix(vec3(1.0), pow(max(tint, vec3(1e-4)), vec3(1.6)), 1.0 - step(0.98, dot(tint, vec3(0.333))));

        float ref = 150.0; // distance where this light should match the old look
        vec3 transmittance = tint * 4.0f; 
        vec3 radiance = light.LightColor * light.LightIntensity
                      * (ref * ref) * atten
                      * shadow
                      * transmittance
                      * material.SelfShadow;

        float sss = clamp(material.SSSWeight, 0.0, 1.0);
        vec3 scatter = mix(vec3(1.0), material.SSSColor, sss);
        if (z < 0.0)
        {
            float behindFade = smoothstep(-3.0 * SpriteLayerSpacing, -0.5 * SpriteLayerSpacing, z);
            if (behindFade <= 0.0) continue;

            float viewRim = pow(clamp(1.0 - NdotV, 0.0, 1.0), 5.0);
            float facing  = smoothstep(0.2, 0.6, dot(normalize(N.xy), normalize(-toLightXY)));
            float rim     = viewRim * facing;

            Lo += material.Albedo * rim * radiance * 0.4;
            Lo += material.SSSColor * rim * sss * radiance * 2.0;
            Lo *= behindFade;
            continue;
        }

        vec3 T, B;
        AnisoFrame(N, material.AnisotropyRotation, T, B);
        float NDF = DistributionGGX_Aniso(N, T, B, H, material.Roughness, material.Anisotropy);
        float G   = GeometrySmith(N, V, L, material.Roughness);
        vec3  F   = fresnelSchlickRoughness(max(dot(H, V), 0.0), F0, material.Roughness);
        vec3  kD  = (vec3(1.0) - F) * (1.0 - material.Metallic);

        float NdL = max(NdotL, 0.3);
        vec3 spec = (NDF * G * F) / max(4.0 * NdotV * max(NdL, 1e-3), 1e-4);
        spec = ThinFilm(spec, material, max(dot(H, V), 0.0));

        vec3 base = (kD * material.Albedo / PI + spec) * radiance * NdL;
        if (material.CoatWeight > 0.0)
        {
            float coatF = CoatFresnel(N, V, material.CoatWeight);
            base *= mix(1.0, material.CoatDarkening, material.CoatWeight);
            base *= (1.0 - coatF);
        }
        base += SheenData(material, N, V) * radiance * NdotL;
        Lo += base;
        Lo += ClearCoat(material, N, V, L, H, radiance, NdotL);
    }
    return Lo;
}

vec3 ImageBasedLighting(vec3 F0, vec3 V, vec3 N_ibl, vec3 R, Material material)
{
    vec3 F  = fresnelSchlickRoughness(max(dot(N_ibl, V), 0.0), F0, material.Roughness);
    vec3 kD = (vec3(1.0) - F) * (1.0 - material.Metallic);

    vec3 irradiance = texture(CubeMap[sceneData.IrradianceMapId], N_ibl).rgb;
    vec3 diffuseIBL = material.Albedo * irradiance * IBL_EXPOSURE;

    float maxLod = float(textureQueryLevels(CubeMap[sceneData.PrefilterMapId]) - 1);
    float lod    = clamp(material.Roughness * maxLod, 0.0, maxLod);
    vec3  prefiltered = textureLod(CubeMap[sceneData.PrefilterMapId], R, lod).rgb;

    vec2 brdf = texture(TextureMap[sceneData.BRDFMapId], vec2(max(dot(N_ibl, V), 0.0), material.Roughness)).rg;
    vec3 specularIBL = prefiltered * (F * brdf.x + brdf.y) * IBL_EXPOSURE;
    vec3 ambient = (kD * diffuseIBL + specularIBL) * material.AmbientOcclusion;
    if (material.CoatWeight > 0.0 && material.Metallic < 0.5)
    {
        float coatF    = CoatFresnel(N_ibl, V, material.CoatWeight);
        float coatLod  = clamp(material.CoatRoughness * maxLod, 0.0, maxLod);
        vec3  coatPref = textureLod(CubeMap[sceneData.PrefilterMapId], R, coatLod).rgb;
        ambient *= mix(1.0, material.CoatDarkening, material.CoatWeight);
        ambient *= (1.0 - coatF);
        ambient += coatPref * coatF * IBL_EXPOSURE * material.CoatColor;
    }

    float sss = clamp(material.SSSWeight, 0.0, 1.0);
    ambient += SheenData(material, N_ibl, V) * irradiance * IBL_EXPOSURE * 0.25;
    ambient += material.SSSColor * sss * irradiance * IBL_EXPOSURE * 0.08;
    return ambient;
}

vec2 PointLightAtlasUV(vec2 localUV, uint lightIndex, float cellSize)
{
    uint cellsPerRow = uint(1.0 / cellSize + 0.5);
    uint col = lightIndex % cellsPerRow;
    uint row = lightIndex / cellsPerRow;

    return localUV * cellSize + vec2(col, row) * cellSize;
}