#include "RenderSystem.h"
#include <vulkan/vulkan.h>
#include <iostream>
#include "MaterialSystem.h"
#include "MeshSystem.h"
#include "BufferSystem.h"
#include "LightSystem.h"
#include "RenderSystem.h"
#include "from_json.h"
#include <unordered_set>
#include <algorithm>
#include "PushConstantRegistry.h"
#include "CustomDrawCommandRegistry.h"
#include <ImGuiSystem.h>
#include <VulkanWindow.h>
#include "LevelSystem.h"

RenderSystem& renderSystem = RenderSystem::Get();

void RenderSystem::Update(void* windowHandle, const float& deltaTime)
{
    RecreateSwapchain(windowHandle, deltaTime);
}

RenderPassGuid RenderSystem::LoadRenderPass(const String& jsonPath, std::optional<MemoryPoolLoader> memoryPoolLoader)
{
    RenderPassLoader renderPassLoader = fileSystem.LoadJsonFile(jsonPath).get<RenderPassLoader>();
    return LoadRenderPass(renderPassLoader, memoryPoolLoader);
}

RenderPassGuid RenderSystem::LoadRenderPass(RenderPassLoader& renderPassLoader, std::optional<MemoryPoolLoader> memoryPoolLoader)
{
    VulkanRenderPass vulkanRenderPass = VulkanRenderPass();
    vulkanRenderPass.LoadRenderPass(renderPassLoader);
    RenderPassMap[renderPassLoader.RenderPassId] = vulkanRenderPass;

    Texture depthTexture;
    Vector<Texture> renderedTextureList;
    VulkanTexture vulkanTexture = VulkanTexture();
    for (int x = 0; x < vulkanRenderPass.AttachmentList().size(); x++)
    {
        VulkanTexture attachment = vulkanRenderPass.AttachmentList()[x];
        ivec2 renderPassSize = ivec2(attachment.TextureSize().x, attachment.TextureSize().y);
        Texture texture = Texture
        {
           .textureGuid = renderPassLoader.AttachmentList[x].RenderedTextureId,
           .gpuTextureBufferIndex = memoryPoolSystem.AddToMemoryPool(attachment),
           .texture = attachment,
           .imGuiDescriptorSet = UsingImGui ? ImGui_ImplVulkan_AddTexture(texture.texture.TextureSampler(), texture.texture.TextureViews().front(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) : nullptr
        };

        SceneDataBuffer& sceneData = memoryPoolSystem.UpdateSceneDataBuffer();
        switch (renderPassLoader.AttachmentList[x].TextureUsageType)
        {
            case kUsageType_CubeMap:                       sceneData.CubeMapId                        = texture.gpuTextureBufferIndex; break;
            case kUsageType_IrradianceTexture:             sceneData.IrradianceMapId                  = texture.gpuTextureBufferIndex; break;
            case kUsageType_PrefilterTexture:              sceneData.PrefilterMapId                   = texture.gpuTextureBufferIndex; break;
            case kUsageType_BRDFTexture:                   sceneData.BRDFMapId                        = texture.gpuTextureBufferIndex; break;
            case kUsageType_HdrTexture:                    sceneData.HDRMapInputIndex                 = texture.gpuTextureBufferIndex; break;
            case kUsageType_DirectionalLightShadowMap:     sceneData.DirectionalLightShadowMapId      = texture.gpuTextureBufferIndex; break;
            case kUsageType_PointLightShadowMap:           sceneData.PointLightShadowMapId            = texture.gpuTextureBufferIndex; break;
            case kUsageType_DirectionalLightShadowTintMap: sceneData.DirectionalLightShadowTintMapId  = texture.gpuTextureBufferIndex; break;
            case kUsageType_PointLightShadowTintMap:       sceneData.PointLightShadowTintMapId        = texture.gpuTextureBufferIndex; break;
            default: break;
        }
        renderedTextureList.emplace_back(texture);
    }
    if (!renderedTextureList.empty()) AddRenderedTexture(vulkanRenderPass.RenderPassId(), renderedTextureList);

    for (auto& shader : renderPassLoader.ShaderList)
    {
        shaderSystem.LoadShader(shader);
    }
    for (auto& pipelinePackage : renderPassLoader.PipelinePackageList)
    {
        if (RenderPipelinePackageExists(pipelinePackage.PipelinePackageId)) continue;
        RenderPipelinePackageMap[pipelinePackage.PipelinePackageId] = pipelinePackage;
    }
    for (auto& pipelineLoaderJsonPath : renderPassLoader.PipelineList)
    {
        VulkanPipelineLoader pipelineLoader = fileSystem.LoadJsonFile<VulkanPipelineLoader>(pipelineLoaderJsonPath);
        LoadPipeline(renderPassLoader, pipelineLoader, memoryPoolLoader);
    }

    if(renderPassLoader.OneTimeDraw) textureSystem.GenerateTexture(renderPassLoader.RenderPassId);
    return renderPassLoader.RenderPassId;
}

VkGuid RenderSystem::LoadPipeline(RenderPassLoader& renderPassLoader, VulkanPipelineLoader& pipelineLoader, std::optional<MemoryPoolLoader> memoryPoolLoader)
{
    if (RenderPipelineExists(pipelineLoader.PipelineId)) return pipelineLoader.PipelineId;

    Vector<VkDescriptorImageInfo> descriptorSetInfoList;
    for (const auto& subpass : renderPassLoader.SubPassList[pipelineLoader.SubPassId])
    {
        for (const auto& attachmentId : subpass.InputAttachmentList)
        {
            const VulkanTexture& texture = RenderPassMap[renderPassLoader.RenderPassId].FindRenderPassAttachment(attachmentId);
            descriptorSetInfoList.emplace_back(VkDescriptorImageInfo
                {
                .sampler = texture.m_textureSampler,
                .imageView = texture.m_textureViewList.front(),
                .imageLayout = texture.m_textureImageLayout
                });
        }
    }

    pipelineLoader.RenderPassInputTextures = descriptorSetInfoList;
    auto CreateShaderList = [&](VulkanPipelineLoader& pipelineLoader)
        {
            Vector<VulkanShader> shaderList;
            for (auto& shaderId : pipelineLoader.ShaderIdList)
            {
                shaderList.emplace_back(shaderSystem.RenderShaderMap[shaderId]);
            }
            return shaderList;
        };

    pipelineLoader.VulkanShaderList = CreateShaderList(pipelineLoader);
    pipelineLoader.RenderPassId = renderPassLoader.RenderPassId;
    pipelineLoader.RenderPass = RenderPassMap[renderPassLoader.RenderPassId].RenderPassHandle();
    pipelineLoader.RenderPassResolution = RenderPassMap[renderPassLoader.RenderPassId].RenderPassResolution();
    pipelineLoader.RenderPassInputTextures = descriptorSetInfoList;
    pipelineLoader.BindlessDescriptorSetIndex = pipelineLoader.BindlessDescriptorSetIndex;
    pipelineLoader.UseGlobalBindlessSet = renderPassLoader.UseGlobalBindlessSet;
    pipelineLoader.MemoryPoolLoader = memoryPoolLoader.has_value() ? memoryPoolLoader.value() : std::optional<MemoryPoolLoader>();
    pipelineLoader.PipelineMultisampleStateCreateInfo.rasterizationSamples = RenderPassMap[renderPassLoader.RenderPassId].SampleCount();
    pipelineLoader.PipelineMultisampleStateCreateInfo.sampleShadingEnable = (RenderPassMap[renderPassLoader.RenderPassId].SampleCount() > VK_SAMPLE_COUNT_1_BIT);

    VulkanPipeline vulkanPipeline(pipelineLoader);
    RenderPipelineMap[vulkanPipeline.PipelineId()] = vulkanPipeline;
    RenderPassMap[renderPassLoader.RenderPassId].AddRenderPipeline(vulkanPipeline.PipelineId());
    return vulkanPipeline.PipelineId();
}

void RenderSystem::RecreateSwapchain(void* windowHandle, const float& deltaTime)
{
    if (!vulkan.WasFramebufferResized()) return;

    ivec2 size;
    if (vulkan.CustomSurface())
    {
        size = vulkan.WindowResolution();
    }
    else
    {
        size = vulkanWindow.GetFramebufferSize();
        while (size.x == 0 || size.y == 0)
        {
            glfwWaitEvents();
            size = vulkanWindow.GetFramebufferSize();
        }
    }
    if (size.x == 0 || size.y == 0) return;

    int x = 0;
    vkDeviceWaitIdle(vulkan.LogicalDevice());
    vulkan.Swapchain().RebuildSwapChain(windowHandle);
    for (auto& [id, renderPass] : RenderPassMap)
    {
        const ivec2 resolutionBeforeRebuild = renderPass.RenderPassResolution();
        renderPass.RebuildRenderPass();

        auto attachmentIt = RenderAttachmentMap.find(renderPass.RenderPassId());
        if (attachmentIt == RenderAttachmentMap.end())
        {
            x++;
            continue;
        }
        const bool attachmentsRebuilt = renderPass.RenderPassResolution() != resolutionBeforeRebuild ||
            (!renderPass.AttachmentList().empty() &&
             (renderPass.AttachmentList()[0].TextureSize().x != resolutionBeforeRebuild.x ||
              renderPass.AttachmentList()[0].TextureSize().y != resolutionBeforeRebuild.y));

        if (!attachmentsRebuilt)
        {
            x++;
            continue;
        }

        Vector<Texture>& renderedTextures = attachmentIt->second;
        const size_t attachmentCount = std::min(renderedTextures.size(), renderPass.AttachmentList().size());
        for (size_t x = 0; x < attachmentCount; x++)
        {
            renderedTextures[x].texture = renderPass.AttachmentList()[x];
            const uint32 binding = renderedTextures[x].texture.m_textureType == TextureTypeEnum::kTextureType_CubeMap ? memoryPoolSystem.CubeMapDescriptorBinding: memoryPoolSystem.Texture2DBinding;
            memoryPoolSystem.descripterPool.UpdateTextureDescriptorSet(renderedTextures[x].gpuTextureBufferIndex, renderedTextures[x].texture, binding);
        }
        x++;
    }
    imGuiSystem.RebuildSwapChain();
    vulkan.ResetFramebufferResized();
}

void RenderSystem::PresentToSwapChain(VkCommandBuffer& commandBuffer, const VkGuid& renderPassTextureGuid)
{
    Texture srcTexture = renderSystem.FindRenderPassAttachment(renderPassTextureGuid);
    VkImage srcImage = srcTexture.texture.TextureImage();
    VkImage dstImage = vulkan.Swapchain().SwapChainImages()[vulkan.Swapchain().ImageIndex()];

    Vector<VkImageMemoryBarrier> barriers = Vector<VkImageMemoryBarrier>
    {
        VkImageMemoryBarrier
        {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = 0,
            .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = srcImage,
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        },
        VkImageMemoryBarrier
        {
             .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = 0,
            .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = dstImage,
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        }
    };
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, barriers.size(), barriers.data());

    VkImageBlit blitRegion
    {
        .srcSubresource =
        {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1
        },
        .srcOffsets =
        {
            VkOffset3D
            {
                .x = 0,
                .y = 0,
                .z = 0
            },
            VkOffset3D
            {
                .x = srcTexture.texture.TextureSize().x,
                .y = srcTexture.texture.TextureSize().y,
                .z = 1
            }
        },
        .dstSubresource =
        {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1
        },
        .dstOffsets =
        {
            VkOffset3D
            {
                .x = 0,
                .y = 0,
                .z = 0
            },
            VkOffset3D
            {
                .x = static_cast<int>(vulkan.SwapChainResolution().width),
                .y = static_cast<int>(vulkan.SwapChainResolution().height),
                .z = 1
            }
        }
    };
    vkCmdBlitImage(commandBuffer, srcImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dstImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blitRegion, VK_FILTER_LINEAR);

    VkImageMemoryBarrier presentBarrier =
    {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask = 0,
        .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = dstImage,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1, &presentBarrier);
}

void RenderSystem::BindPushConstants(VkCommandBuffer& commandBuffer, VulkanDrawMessage& drawMessage, uint32 drawIndex, uint32 mip, uint32 mipCount, uint32 lightIndex, VkShaderStageFlags stages)
{
    if (drawMessage.PushConstant.has_value())
    {
        const VulkanRenderPass& renderPass = renderSystem.FindRenderPass(drawMessage.RenderPassGuid);
        VulkanPipelinePackage pipelinePackage = FindPipelinePackage(drawMessage.PipelinePackageGuid);
        VulkanPipeline pipeline = FindRenderPipeline(pipelinePackage.PipelineMap[PipelineTypeEnum::DefaultPipeline]);
        if (FindPipelinePackageByPipelineType(pipelinePackage.PipelinePackageId, PipelineTypeEnum::WireFramePipeline))
        {
            pipeline = FindRenderPipeline(pipelinePackage.PipelineMap[PipelineTypeEnum::WireFramePipeline]);
        }
        PushConstantContext pushConstantContext = PushConstantContext
        {
            .RenderPassGuid = drawMessage.RenderPassGuid,
            .MeshId = drawMessage.DrawMeshList.empty() ? 0 : drawMessage.DrawMeshList[drawIndex].MeshObjectIndex,
            .LightId = lightIndex,
            .DrawIndex = static_cast<uint32>(drawIndex),
            .MipLevel = mip,
            .MipCount = mipCount,
            .LevelHeightScale = levelSystem.HeightScale,
            .SceneDataBufferPtr = bufferSystem.FindVulkanBuffer(memoryPoolSystem.SceneDataBufferIndex).GpuBufferPtr(),
            .MeshPropertiesBufferPtr = memoryPoolSystem.MemoryPoolMap[meshSystem.MeshMemoryPoolId].MemoryPoolBufferData().GpuBufferPtr(),
            .MaterialPropertiesBufferPtr = memoryPoolSystem.MemoryPoolMap[materialSystem.MaterialMemoryPoolId].MemoryPoolBufferData().GpuBufferPtr(),
            .DirectionalLightPropertiesBufferPtr = memoryPoolSystem.MemoryPoolMap[lightSystem.DirectionalLightMemoryPoolId].MemoryPoolBufferData().GpuBufferPtr(),
            .PointLightPropertiesBufferPtr = memoryPoolSystem.MemoryPoolMap[lightSystem.PointLightMemoryPoolId].MemoryPoolBufferData().GpuBufferPtr(),
            .Texture2dHeaderBufferPtr = memoryPoolSystem.MemoryPoolMap[textureSystem.Texture2dMemoryPoolId].MemoryPoolBufferData().GpuBufferPtr(),
            .Texture3dHeaderBufferPtr = memoryPoolSystem.MemoryPoolMap[textureSystem.Texture3dMemoryPoolId].MemoryPoolBufferData().GpuBufferPtr(),
            .CubeMapHeaderBufferPtr = memoryPoolSystem.MemoryPoolMap[textureSystem.CubeMapMemoryPoolId].MemoryPoolBufferData().GpuBufferPtr(),
            .RenderPassResolution = renderPass.RenderPassResolution(),
            .PushConstantUpdateRules = drawMessage.PushConstantUpdateRules
        };

        ShaderPushConstant shaderPushConstant = shaderSystem.FindShaderPushConstant(drawMessage.PushConstant.value());
        pushConstantRegistry.ApplyPushConstantRules(shaderPushConstant, pushConstantContext);
        vkCmdPushConstants(commandBuffer, pipeline.PipelineLayout(), stages, 0, shaderPushConstant.PushConstantSize, shaderPushConstant.PushConstantBuffer.data());
    }
}

void RenderSystem::Draw(VkCommandBuffer& commandBuffer, Vector<RenderPassNode>& renderPassNodeList)
{
    for (auto& renderPassNode : renderPassNodeList)
    {
        VulkanRenderPass renderPass = FindRenderPass(renderPassNode.RenderPassGuid);
        String a = renderPassNode.RenderPassGuid.ToString();


        uint32 mipCount = std::max(1u, renderPassNode.MipCount);
        if (renderPassNode.PreRenderPassCmd) renderPassNode.PreRenderPassCmd(commandBuffer, renderPassNode);
        for (uint32 mip = 0; mip < mipCount; mip++)
        {
            uint subPassIndex = 0;
            renderPass.BeginRenderPass(commandBuffer, mip);
            renderPass.BindViewPort(commandBuffer, mip);
            for (auto& subPass : renderPassNode.SubPassDrawMessage)
            {
                if (subPassIndex != 0) renderPass.NextSubpass(commandBuffer);
                for (auto& renderPassLayer : subPass)
                {
                    Texture inputTexture;
                    VulkanPipelinePackage pipelinePackage = FindPipelinePackage(renderPassLayer.PipelinePackageGuid);
                    VulkanPipeline pipeline = FindRenderPipeline(pipelinePackage.PipelineMap[PipelineTypeEnum::DefaultPipeline]);
                    String a = pipeline.PipelineId().ToString();
                 /*   if (FindPipelinePackageByPipelineType(pipelinePackage.PipelinePackageId, PipelineType::WireFramePipeline))
                    {
                        pipeline = FindRenderPipeline(pipelinePackage.PipelineMap[PipelineType::WireFramePipeline]);
                    }*/
                    renderPass.BindRenderPassPipeline(commandBuffer, pipeline, 0);

                    if (!renderPassLayer.RenderPassInputs.empty()) inputTexture = renderSystem.FindRenderPassAttachment(renderPassLayer.RenderPassInputs[0]);
                    if (renderPassLayer.PreDrawCmd) renderPassLayer.PreDrawCmd(commandBuffer, renderPassLayer);
                    if (renderPassLayer.OffScreenRenderPass && renderPassLayer.DrawMeshList.empty())
                    {
                        BindPushConstants(commandBuffer, renderPassLayer, 0, mip, mipCount, 0);
                        vkCmdDraw(commandBuffer, 3, 1, 0, 0);
                    }
                    else
                    {
                        for (int x = 0; x < renderPassLayer.DrawMeshList.size(); x++)
                        {
                            BindPushConstants(commandBuffer, renderPassLayer, x, mip, mipCount, 0);
                            if (renderPassLayer.UseCustomDrawCommand) customDrawCommandRegistry.ApplyCustomDrawCommand(renderPassLayer.CustomDrawCommand.value(), commandBuffer, renderPassLayer.DrawMeshList[x], renderPassLayer.CustomDrawCommandContext, renderPassLayer, x, mip, mipCount);
                            else renderPass.DrawMesh(commandBuffer, renderPassLayer.DrawMeshList[x]);
                        }
                    }
                    if (renderPassLayer.PostDrawCmd) renderPassLayer.PostDrawCmd(commandBuffer, renderPassLayer);
                }
                subPassIndex++;
            }
            if (renderPassNode.PostRenderPassCmd) renderPassNode.PostRenderPassCmd(commandBuffer, renderPassNode);
            renderPass.EndRenderPass(commandBuffer);
        }
    }
}

uint32 RenderSystem::SampleRenderPassPixel(const TextureGuid& textureGuid, ivec2 mousePosition)
{
    Texture* texture = &FindRenderPassAttachment(textureGuid);
    if (!texture || texture->texture.TextureImage() == VK_NULL_HANDLE) return 0;

    const int w = texture->texture.TextureSize().x;
    const int h = texture->texture.TextureSize().y;
    const int x = std::clamp(mousePosition.x, 0, w - 1);
    const int y = std::clamp(mousePosition.y, 0, h - 1);

    const VkImageLayout oldLayout = texture->texture.TextureImageLayout();

    vkDeviceWaitIdle(vulkan.LogicalDevice());

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VmaAllocation stagingAlloc = VK_NULL_HANDLE;
    VmaAllocationInfo allocOut{};

    VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bufferInfo.size = 4;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;

    VmaAllocationCreateInfo allocInfo
    {
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };

    if (vmaCreateBuffer(bufferSystem.VmaAllocatorHandle(), &bufferInfo, &allocInfo, &stagingBuffer, &stagingAlloc, &allocOut) != VK_SUCCESS) return UINT32_MAX;

    VkCommandBuffer cmd = vulkan.CommandBuffer().BeginSingleUseCommand();

    VkImageMemoryBarrier src = VkImageMemoryBarrier 
    { 
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT,
        .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
        .oldLayout = oldLayout,
        .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = texture->texture.TextureImage(),
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
    };

    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &src);

    VkBufferImageCopy region{};
    region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
    region.imageOffset = { x, y, 0 };
    region.imageExtent = { 1, 1, 1 };

    vkCmdCopyImageToBuffer(cmd, texture->texture.TextureImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, stagingBuffer, 1, &region);

    VkImageMemoryBarrier toOld = src;
    toOld.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    toOld.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT;
    toOld.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    toOld.newLayout = oldLayout;

    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &toOld);

    vulkan.CommandBuffer().EndSingleUseCommand(cmd);
    vkDeviceWaitIdle(vulkan.LogicalDevice());
    vmaInvalidateAllocation(bufferSystem.VmaAllocatorHandle(), stagingAlloc, 0, VK_WHOLE_SIZE);

    const uint32 pickedId = *static_cast<const uint32*>(allocOut.pMappedData);
    vmaDestroyBuffer(bufferSystem.VmaAllocatorHandle(), stagingBuffer, stagingAlloc);
    return pickedId;
}

VulkanRenderPass& RenderSystem::FindRenderPass(const RenderPassGuid& renderPassGuid)
{
    return RenderPassMap[renderPassGuid];
}

const VulkanPipelinePackage& RenderSystem::FindPipelinePackage(const VkGuid& pipelinePackageGuid)
{
    return RenderPipelinePackageMap[pipelinePackageGuid];
}

const VulkanPipeline& RenderSystem::FindRenderPipeline(const VkGuid& pipelineGuid)
{
    return RenderPipelineMap[pipelineGuid];
}

bool RenderSystem::FindPipelinePackageByPipelineType(const VkGuid& pipelinePackageGuid, PipelineTypeEnum pipelineType)
{
    return RenderPipelinePackageMap[pipelinePackageGuid].PipelineMap.contains(pipelineType);
}

void RenderSystem::AddRenderedTexture(RenderPassGuid renderPassGuid, Vector<Texture>& renderedTextureList)
{
    RenderAttachmentMap[renderPassGuid] = renderedTextureList;
}

Texture& RenderSystem::FindRenderPassAttachment(const TextureGuid& textureGuid)
{
    for (auto& pair : RenderAttachmentMap)
    {
        auto& textureList = pair.second;
        auto it = std::find_if(textureList.begin(), textureList.end(),
            [&textureGuid](const Texture& texture)
            {
                return texture.textureGuid == textureGuid;
            });
        if (it != textureList.end())
            return *it;
    }
    throw std::out_of_range("Texture with Id: " + textureGuid.ToString() + " not found");
}

Vector<Texture>& RenderSystem::FindRenderPassAttachmentList(const RenderPassGuid& renderPassGuid)
{
    return RenderAttachmentMap.at(renderPassGuid);
}

bool RenderSystem::RenderPassExists(const VkGuid& renderPassId)
{
    return RenderPassMap.contains(renderPassId);
}

bool RenderSystem::RenderPipelinePackageExists(const VkGuid& pipelinePackageId)
{
    return RenderPipelinePackageMap.contains(pipelinePackageId);
}

bool RenderSystem::RenderPipelineExists(const VkGuid& pipelineId)
{
    return RenderPipelineMap.contains(pipelineId);
}

void RenderSystem::Destroy()
{
    shaderSystem.Destroy();
    for (auto& renderPipeline : RenderPipelineMap)
    {
        renderPipeline.second.Destroy();
    }
    for (auto& renderPass : RenderPassMap)
    {
        renderPass.second.Destroy();
    }
}