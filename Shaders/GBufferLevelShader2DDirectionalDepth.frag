#version 460
#extension GL_ARB_separate_shader_objects : enable
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_ARB_gpu_shader_int64 : require
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_buffer_reference2 : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

#include "Lights.glsl"
#include "Constants.glsl"
#include "MeshPropertiesBuffer.glsl"
#include "MaterialPropertiesBuffer.glsl"
#include "SceneDataBuffer.glsl"
#include "MemoryPoolBindings.glsl"

layout(push_constant) uniform DirectionalLightSceneDataDepthBuffer
{
    int   MeshBufferIndex;
    int   DirectionalLightBufferIndex;
    float LevelHeightScale;
    uint64_t SceneDataBufferPtr; 
    uint64_t MeshPropertiesBufferPtr; 
    uint64_t MaterialPropertiesBufferPtr; 
    uint64_t DirectionalLightPropertiesBufferPtr; 
    uint64_t PointLightPropertiesBufferPtr; 
    uint64_t Texture2dHeaderBufferPtr; 
    uint64_t Texture3dHeaderBufferPtr; 
    uint64_t CubeMapHeaderBufferPtr;
} directionalLightSceneDataDepthBuffer;

SceneDataBuffer sceneData = GetSceneDataBuffer(directionalLightSceneDataDepthBuffer.SceneDataBufferPtr);

layout(location = 0) in vec3 WorldPos;
layout(location = 1) in vec2 TexCoords;

#include "BindlessHelpers.glsl"

void main()
{
    MeshProperitiesBuffer mesh = GetMeshProperitiesBuffer(directionalLightSceneDataDepthBuffer.MeshPropertiesBufferPtr, directionalLightSceneDataDepthBuffer.MeshBufferIndex);
    PackedMaterial        packedMaterial = GetMaterialProperitiesBuffer(directionalLightSceneDataDepthBuffer.MaterialPropertiesBufferPtr, mesh.MaterialIndex);

    vec4 albedoTexture = texture(TextureMap[packedMaterial.AlbedoTextureId], TexCoords, -0.5);
    if (albedoTexture.a < packedMaterial.AlphaCutOff) discard;
}