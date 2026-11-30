#pragma once
#include <Platform.h>
#include "JsonStruct.h"
#include "ShaderSystem.h"

struct PushConstantContext
{
    VkGuid                          RenderPassGuid;
    uint32                          MeshId = UINT32_MAX;
    uint32                          LightId = UINT32_MAX;
    uint32                          DrawIndex = 0;
    uint32                          MipLevel = 0;
    uint32                          MipCount = 0;
    float                           LevelHeightScale = 0.079f;
    VkDeviceAddress                 SceneDataBufferPtr = 0;
    VkDeviceAddress                 MeshPropertiesBufferPtr = 0;
    VkDeviceAddress                 MaterialPropertiesBufferPtr = 0;
    VkDeviceAddress                 DirectionalLightPropertiesBufferPtr = 0;
    VkDeviceAddress                 PointLightPropertiesBufferPtr = 0;
    VkDeviceAddress                 Texture2dHeaderBufferPtr = 0;
    VkDeviceAddress                 Texture3dHeaderBufferPtr = 0;
    VkDeviceAddress                 CubeMapHeaderBufferPtr = 0;
    ivec2                           RenderPassResolution = { 0, 0 };     // base resolution before mip
    Vector<PushConstantUpdateRule>  PushConstantUpdateRules;
};

class ENGINE_DLL_EXPORT PushConstantRegistry
{
public:
    static PushConstantRegistry& Get();

private:
    PushConstantRegistry() = default;
    ~PushConstantRegistry() = default;
    PushConstantRegistry(const PushConstantRegistry&) = delete;
    PushConstantRegistry& operator=(const PushConstantRegistry&) = delete;
    PushConstantRegistry(PushConstantRegistry&&) = delete;
    PushConstantRegistry& operator=(PushConstantRegistry&&) = delete;

    using UpdateFunc = std::function<void(ShaderPushConstant& pushConstant, const PushConstantContext& context)>;
    UnorderedMap<String, UpdateFunc> _registry;

public:
    void RegisterPushConstantValue(const String& sourceName, UpdateFunc func);
    void ApplyPushConstantRules(ShaderPushConstant& pushConstant, const PushConstantContext& pushConstantContext);
};
ENGINE_DLL_EXPORT extern  PushConstantRegistry& pushConstantRegistry;
inline PushConstantRegistry& PushConstantRegistry::Get()
{
    static PushConstantRegistry instance;
    return instance;
}
