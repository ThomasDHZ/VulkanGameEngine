#pragma once
#include "DLL.h"
#include <Platform.h>
#include "JsonStruct.h"
#include <VulkanSystem.h>
#include <VulkanPipeline.h>
#include "TextureSystem.h"
#include <optional>

struct VulkanBindVertexBuffer
{
    VkDeviceSize offsets = 0;
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
};

struct GpuMemoryPoolCachePtrs
{
    const VulkanBuffer* SceneDataBufferPtr = nullptr;
    const VulkanBuffer* MeshPropertiesBufferPtr = nullptr;
    const VulkanBuffer* MaterialPropertiesBufferPtr = nullptr;
    const VulkanBuffer* DirectionalLightPropertiesBufferPtr = nullptr;
    const VulkanBuffer* PointLightPropertiesBufferPtr = nullptr;
};

struct VulkanDrawMessage
{
    VkGuid                            RenderPassGuid;
    VulkanPipeline*                   Pipeline;
    VkPrimitiveTopology               PrimitiveTopology;
    std::optional<String>             PushConstant;
    Vector<PushConstantUpdateRule>    PushConstantUpdateRules;
    Vector<MeshDrawMessage>           DrawMeshList;
    Vector<VkGuid>                    RenderPassInputs;
    Vector<VkGuid>                    RenderPassOutputs;
    std::optional<String>             CustomDrawCommand;
    CustomDrawInitContext             CustomDrawCommandContext;
    bool                              OffScreenRenderPass = false;
    bool                              UseCustomDrawCommand;

    std::function<void(VkCommandBuffer, VulkanDrawMessage&, uint32, ivec2 baseRenderPassSize, uint32 mipLevel)> PushConstantsCmd;
    std::function<void(VkCommandBuffer, VulkanDrawMessage)> PreDrawCmd;
    std::function<void(VkCommandBuffer, VulkanDrawMessage)> CustomDrawCmd;
    std::function<void(VkCommandBuffer, VulkanDrawMessage)> PostDrawCmd;
};

struct RenderPassNode
{
    VulkanRenderPass*                                             RenderPass = nullptr;
    Vector<Vector<VulkanDrawMessage>>                             SubPassDrawMessage;
    std::function<void(VkCommandBuffer, RenderPassNode&)>         PreRenderPassCmd;
    std::function<void(VkCommandBuffer, RenderPassNode&)>         PostRenderPassCmd;
    uint32                                                        MipCount = 0;
};


class ENGINE_DLL_EXPORT RenderSystem
{
public:
    static RenderSystem& Get();

private:
    RenderSystem() = default;
    ~RenderSystem() = default;
    RenderSystem(const RenderSystem&) = delete;
    RenderSystem& operator=(const RenderSystem&) = delete;
    RenderSystem(RenderSystem&&) = delete;
    RenderSystem& operator=(RenderSystem&&) = delete;

    GpuMemoryPoolCachePtrs                                  GpuBufferCache;
    UnorderedMap<VkGuid, VulkanRenderPass>                  RenderPassMap;
    UnorderedMap<VkGuid, VulkanPipelinePackage>             RenderPipelinePackageMap;
    UnorderedMap<VkGuid, VulkanPipeline>                    RenderPipelineMap;
    UnorderedMap<VkGuid, Vector<Texture>>                   RenderAttachmentMap;

    VkGuid                                                  LoadPipeline(RenderPassLoader& renderPassLoader, VulkanPipelineLoader& pipelineLoader, std::optional<MemoryPoolLoader> memoryPoolLoader = std::nullopt);

public:
    bool                                                    WireFrameFlag = false;
    bool                                                    UsingImGui = false;

    void                                                    StartUp();
    RenderPassGuid                                          LoadRenderPass(const String& jsonPath, std::optional<MemoryPoolLoader> memoryPoolLoader = std::nullopt);
    RenderPassGuid                                          LoadRenderPass(RenderPassLoader& renderPassLoader, std::optional<MemoryPoolLoader> memoryPoolLoader = std::nullopt);
    void                                                    Update(void* windowHandle, const float& deltaTime);
    uint32                                                  SampleRenderPassPixel(const TextureGuid& textureGuid, ivec2 mousePosition);
    void                                                    AddRenderedTexture(RenderPassGuid renderPassGuid, Vector<Texture>& renderedTextureList);
    void                                                    BindPushConstants(VkCommandBuffer& commandBuffer, VulkanDrawMessage& drawMessage, uint32 drawIndex, uint32 mip, uint32 mipCount, uint32 lightIndex, VkShaderStageFlags stages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);

    void                                                    RecreateSwapchain(void* windowHandle, const float& deltaTime);
    void                                                    PresentToSwapChain(VkCommandBuffer& commandBuffer, const VkGuid& renderPassTextureGuid);
    void                                                    Draw(VkCommandBuffer& commandBuffer, Vector<RenderPassNode>& renderPassNodeList);

    VulkanRenderPass&                                       FindRenderPass(const RenderPassGuid& renderPassGuid);
    const VulkanPipelinePackage&                            FindPipelinePackage(const VkGuid& pipelinePackageGuid);
    VulkanPipeline&                                   FindRenderPipeline(const VkGuid& pipelineGuid);
    Texture&                                                FindRenderPassAttachment(const TextureGuid& textureGuid);
    Vector<Texture>&                                        FindRenderPassAttachmentList(const RenderPassGuid& renderPassGuid);

    bool                                                    FindPipelinePackageByPipelineType(const VkGuid& pipelinePackageGuid, PipelineTypeEnum pipelineType);
    bool                                                    RenderPassExists(const VkGuid& renderPassId);
    bool                                                    RenderPipelinePackageExists(const VkGuid& pipelinePackageId);
    bool                                                    RenderPipelineExists(const VkGuid& pipelineId);
    void                                                    Destroy();
};
ENGINE_DLL_EXPORT extern RenderSystem& renderSystem;
inline RenderSystem& RenderSystem::Get()
{
    static RenderSystem instance;
    return instance;
}