#include "IblRenderSystem.h"
#include "RenderSystem.h"
#include "MeshSystem.h"
#include "from_json.h"

IblRenderSystem& iblRenderSystem = IblRenderSystem::Get();

void IblRenderSystem::StartUp(const String& texturePath)
{
    std::optional<MemoryPoolLoader> memoryPool = memoryPoolSystem.GetMemoryPoolInfo();
    _environmentMap                   = fileSystem.LoadJsonFile(texturePath.c_str())["TextureId"].get<VkGuid>();
    _brdfRenderPassId                 = _renderPassDrawList.emplace_back(renderSystem.LoadRenderPass("RenderPass/BRDFRenderPass.json", memoryPool));
    _environmentToCubeMapRenderPassId = _renderPassDrawList.emplace_back(renderSystem.LoadRenderPass("RenderPass/EnvironmentToCubeMapRenderPass.json", memoryPool));
    _irradianceMapRenderPassId        = _renderPassDrawList.emplace_back(renderSystem.LoadRenderPass("RenderPass/IrradianceRenderPass.json", memoryPool));
    _prefilterMapRenderPassId         = _renderPassDrawList.emplace_back(renderSystem.LoadRenderPass("RenderPass/PrefilterRenderPass.json", memoryPool));
   // textureSystem.GenerateTexture(_brdfRenderPassId);
    SetEnvironmentMap(texturePath);
}

Vector<RenderPassNode> IblRenderSystem::CreateDrawCommands(VkCommandBuffer& commandBuffer, const float& deltaTime)
{
    Vector<RenderPassNode> renderPassNodeList;
    for (auto& renderPassGuid : _renderPassDrawList)
    {
        const VulkanRenderPass& renderPass = renderSystem.FindRenderPass(renderPassGuid);

        uint32 maxMipLevelCount = 1;
        Vector<Vector<VulkanDrawMessage>> vulkanDrawMessageList;
        for (auto& renderPassList : renderPass.SubPassList())
        {
            Vector<VulkanDrawMessage> vulkanSubPassMessageList;
            for (auto& subPass : renderPassList)
            {
                for (auto& inputTexture : subPass.InputTextureList)
                {
                    const Texture& texture = renderSystem.FindRenderPassAttachment(inputTexture);
                    if (maxMipLevelCount < texture.texture.MipMapLevels()) maxMipLevelCount = texture.texture.MipMapLevels() - 1;
                }

                Vector<MeshDrawMessage> meshList;
                VulkanPipelinePackage pipelinePackage = renderSystem.FindPipelinePackage(subPass.PipelinePackageId);
                const VulkanPipeline& pipeline = renderSystem.FindRenderPipeline(pipelinePackage.PipelineMap[PipelineTypeEnum::DefaultPipeline]);
                vulkanSubPassMessageList.emplace_back(VulkanDrawMessage
                    {
                        .RenderPassGuid = renderPassGuid,
                        .PipelinePackageGuid = subPass.PipelinePackageId,
                        .PrimitiveTopology = pipeline.PrimitiveTopology(),
                        .PushConstant = subPass.ShaderPushConstant,
                        .DrawMeshList = MeshTypeEnum::kMesh_StaticMesh && renderPass.RenderAsCubemap() ? meshSystem.DrawMesh("__SkyBoxMesh__", false) : meshSystem.DrawMesh(subPass.MeshType, false),
                        .RenderPassInputs = subPass.InputTextureList,
                        .RenderPassOutputs = subPass.OutputTextureList,
                        .CustomDrawCommand = subPass.CustomDrawCommand,
                        .CustomDrawCommandContext = subPass.CustomDrawCommandContext,
                        .OffScreenRenderPass = subPass.OffScreenRenderPass,
                        .UseCustomDrawCommand = subPass.UseCustomDrawCommand,
                    });
            }
            vulkanDrawMessageList.emplace_back(vulkanSubPassMessageList);
        }
        renderPassNodeList.emplace_back(RenderPassNode
            {
               .RenderPassGuid = renderPassGuid,
               .SubPassDrawMessage = vulkanDrawMessageList,
               .MipCount = maxMipLevelCount
            });
    }
    return renderPassNodeList;
}

void IblRenderSystem::SetEnvironmentMap(const String& texturePath)
{
    vkDeviceWaitIdle(vulkan.LogicalDevice());
    SceneDataBuffer& sceneDataBuffer = memoryPoolSystem.UpdateSceneDataBuffer();
    if (_environmentMap != VkGuid())
    {
        textureSystem.DestroyTexture(_environmentMap);
        if(_cubeMapId != VkGuid()) textureSystem.DestroyTexture(_cubeMapId);

        Texture texture = textureSystem.LoadTexture(texturePath);
        _environmentMap = texture.textureGuid;

        sceneDataBuffer.EnvironmentMapIndex = texture.gpuTextureBufferIndex;
    }
 //   textureSystem.GenerateTexture(_environmentToCubeMapRenderPassId);
    _cubeMapId = renderSystem.FindRenderPassAttachmentList(_environmentToCubeMapRenderPassId).front().textureGuid;
    sceneDataBuffer.CubeMapId = renderSystem.FindRenderPassAttachmentList(_environmentToCubeMapRenderPassId).front().gpuTextureBufferIndex;
}
