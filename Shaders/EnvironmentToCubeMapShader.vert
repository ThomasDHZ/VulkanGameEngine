#version 460
#extension GL_EXT_multiview : enable
#extension GL_ARB_gpu_shader_int64 : require
#extension GL_ARB_separate_shader_objects : enable
#extension GL_EXT_nonuniform_qualifier : enable

#include "Lights.glsl"
#include "Constants.glsl"
#include "MeshPropertiesBuffer.glsl"
#include "MaterialPropertiesBuffer.glsl" 
#include "SceneDataBuffer.glsl"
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

layout(location = 0) in vec3 aPos;
layout(location = 0) out vec3 vWorldPos;

mat4 MVP[6] = {
    {{ 0.000000,  0.000000,  1.000000,  1.000000},
     { 0.000000, -1.000000,  0.000000,  0.000000},
     {-1.000000,  0.000000,  0.000000,  0.000000},
     { 0.000000,  0.000000, -0.100100,  0.000000}},  // +X

    {{ 0.000000,  0.000000, -1.000000, -1.000000},
     { 0.000000, -1.000000,  0.000000,  0.000000},
     { 1.000000,  0.000000,  0.000000,  0.000000},
     { 0.000000,  0.000000, -0.100100,  0.000000}},  // -X

    {{ 1.000000,  0.000000,  0.000000,  0.000000},
     { 0.000000,  0.000000,  1.000000,  1.000000},
     { 0.000000,  1.000000,  0.000000,  0.000000},
     { 0.000000,  0.000000, -0.100100,  0.000000}},  // +Y

    {{ 1.000000,  0.000000,  0.000000,  0.000000},
     { 0.000000,  0.000000, -1.000000, -1.000000},
     { 0.000000, -1.000000,  0.000000,  0.000000},
     { 0.000000,  0.000000, -0.100100,  0.000000}},  // -Y

    {{ 1.000000,  0.000000,  0.000000,  0.000000},
     { 0.000000, -1.000000,  0.000000,  0.000000},
     { 0.000000,  0.000000,  1.000000,  1.000000},
     { 0.000000,  0.000000, -0.100100,  0.000000}},  // +Z

    {{-1.000000,  0.000000,  0.000000,  0.000000},
     { 0.000000, -1.000000,  0.000000,  0.000000},
     { 0.000000,  0.000000, -1.000000, -1.000000},
     { 0.000000,  0.000000, -0.100100,  0.000000}}   // -Z
};

void main()
{
    vWorldPos = aPos;
    vec4 clipPos = MVP[gl_ViewIndex] * vec4(aPos * 5000, 1.0f);
    gl_Position = clipPos.xyww;
}