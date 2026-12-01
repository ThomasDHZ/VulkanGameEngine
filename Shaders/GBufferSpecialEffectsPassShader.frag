#version 460
#extension GL_ARB_separate_shader_objects : enable
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_ARB_gpu_shader_int64 : require

#include "Lights.glsl"
#include "Constants.glsl"
#include "MeshPropertiesBuffer.glsl"
#include "MaterialPropertiesBuffer.glsl"
#include "SceneDataBuffer.glsl"
#include "MemoryPoolBindings.glsl"

layout(push_constant) uniform SceneDataPushConstant
{
    int      MeshBufferIndex;
    float    LevelHeightScale;
    uint64_t SceneDataBufferPtr; 
    uint64_t MeshPropertiesBufferPtr; 
    uint64_t MaterialPropertiesBufferPtr; 
    uint64_t DirectionalLightPropertiesBufferPtr; 
    uint64_t PointLightPropertiesBufferPtr; 
    uint64_t Texture2dHeaderBufferPtr; 
    uint64_t Texture3dHeaderBufferPtr; 
    uint64_t CubeMapHeaderBufferPtr;
} sceneDataPushConstant;

SceneDataBuffer sceneData = GetSceneDataBuffer(sceneDataPushConstant.SceneDataBufferPtr);

layout(location = 0) in vec2 TexCoords;
layout(location = 0) out vec4 outAlphaColor;
layout(location = 1) out vec4 outAlphaBloom;

layout(set = 1, binding = 0, input_attachment_index = 0) uniform subpassInput LightingColor;
layout(set = 1, binding = 1, input_attachment_index = 1) uniform subpassInput LightingBloom;


#include "BindlessHelpers.glsl"

const float IBL_EXPOSURE = 2.5;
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
vec3 ImageBasedLighting(vec3 F0, vec3 V, vec3 N_ibl, vec3 R, Material material);

void main()
{
    vec4 lightingColorAttachment = subpassLoad(LightingColor);
    vec4 lightingBloomAttachment = subpassLoad(LightingBloom);

    outAlphaColor = vec4(lightingColorAttachment);
    outAlphaBloom = vec4(lightingBloomAttachment.rgb, 1.0f);
}

Material UnpackMaterial()
{
//    vec4 positionAttachment = subpassLoad(PositionInput);
//    vec4 albedoAttachment   = subpassLoad(AlbedoInput);
//    vec4 normalAttachment   = subpassLoad(NormalDataInput);
//    vec4 mroAttachment      = subpassLoad(MROInput);
//    vec4 featureAAttachment = subpassLoad(FeatureAInput);
//    vec4 featureBAttachment = subpassLoad(FeatureBInput);
//    vec4 featureCAttachment = subpassLoad(FeatureCInput);
//    vec4 emissionAttachment = subpassLoad(EmissionInput);
//    vec4 depthAttachment    = subpassLoad(depthInput);
//
//    vec2 sssW_coatW    = Unpack8bitPair(featureAAttachment.a);
//    vec2 thick_coatR   = Unpack8bitPair(featureBAttachment.a);
//    vec2 aniso         = Unpack8bitPair(featureCAttachment.r);
//    vec2 film          = Unpack8bitPair(featureCAttachment.g);
//    vec2 coatD_prof    = Unpack8bitPair(featureCAttachment.b);
//    vec2 sheenR_sheenW = Unpack8bitPair(featureCAttachment.a);
//
    Material m;
//    m.Depth            = depthAttachment.r;
//    m.Position         = positionAttachment.xyz;
//    m.Albedo           = albedoAttachment.rgb;
//    m.Metallic         = mroAttachment.r;
//    m.Roughness        = mroAttachment.g;
//    m.AmbientOcclusion = mroAttachment.b;
//    m.IOR              = mroAttachment.a * 2.0 + 1.0;
//    m.Normal           = normalize(OctahedronDecode(normalAttachment.xy * 2.0 - 1.0));
//    m.Emission         = emissionAttachment.rgb;
//
//    m.SheenColor     = featureAAttachment.rgb;
//    m.SheenRoughness = sheenR_sheenW.x;
//    m.SheenWeight    = sheenR_sheenW.y;
//    m.SSSColor       = featureBAttachment.rgb;
//    m.SSSWeight      = sssW_coatW.x;
//    m.SSSProfile     = coatD_prof.y;
//    m.Thickness      = thick_coatR.x;
//    m.CoatColor      = vec3(1.0);
//    m.CoatWeight     = sssW_coatW.y;
//    m.CoatRoughness  = thick_coatR.y;
//    m.CoatDarkening  = coatD_prof.x;
//    m.Anisotropy         = aniso.x;
//    m.AnisotropyRotation = aniso.y;
//    m.ThinFilmWeight     = film.x;
//    m.ThinFilmThickness  = film.y;
//    m.FeatureMask = uint(normalAttachment.b * 65535.0 + 0.5);
//    m.SelfShadow  = normalAttachment.a;
//    m.ShadingModel = 0u;
    return m;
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

    vec2 brdf = texture(TextureMap[sceneData.BRDFMapId],
                        vec2(max(dot(N_ibl, V), 0.0), material.Roughness)).rg;
    vec3 specularIBL = prefiltered * (F * brdf.x + brdf.y) * IBL_EXPOSURE;
    specularIBL = ThinFilm(specularIBL, material, max(dot(N_ibl, V), 0.0));

    vec3 ambient = (kD * diffuseIBL + specularIBL) * material.AmbientOcclusion;
    if (material.CoatWeight > 0.0)
    {
        float coatF   = CoatFresnel(N_ibl, V, material.CoatWeight);
        float coatLod = clamp(material.CoatRoughness * maxLod, 0.0, maxLod);
        vec3  coatPref = textureLod(CubeMap[sceneData.PrefilterMapId], R, coatLod).rgb;
        ambient *= mix(1.0, material.CoatDarkening, material.CoatWeight);
        ambient *= (1.0 - coatF);
        ambient += coatPref * coatF * IBL_EXPOSURE * material.CoatColor;
    }
    ambient += SheenData(material, N_ibl, V) * irradiance * IBL_EXPOSURE * 0.25;
    ambient += material.SSSWeight * material.SSSColor * material.Albedo * irradiance * IBL_EXPOSURE * 0.25;
    return max(ambient, vec3(0.02) * material.Albedo);
}