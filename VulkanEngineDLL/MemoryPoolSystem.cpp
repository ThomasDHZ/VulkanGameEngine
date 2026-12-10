#include "MemoryPoolSystem.h"
#include "MeshSystem.h"
#include "MaterialSystem.h"
#include "LightSystem.h"
#include "RenderSystem.h"
#include "SpriteSystem.h"

MemoryPoolSystem& memoryPoolSystem = MemoryPoolSystem::Get();

void MemoryPoolSystem::StartUp()
{
    meshSystem.MeshMemoryPoolId              = GetNextMemoryPoolId();
    materialSystem.MaterialMemoryPoolId      = GetNextMemoryPoolId();
    lightSystem.DirectionalLightMemoryPoolId = GetNextMemoryPoolId();
    lightSystem.PointLightMemoryPoolId       = GetNextMemoryPoolId();
    spriteSystem.SpriteInstanceMemoryPoolId  = GetNextMemoryPoolId();

    MemoryPoolMap[meshSystem.MeshMemoryPoolId]              = MemoryPool(sizeof(MeshPropertiesStruct)   , MeshInitialCapacity,             sizeof(GpuMemoryPoolHeader), false);
    MemoryPoolMap[materialSystem.MaterialMemoryPoolId]      = MemoryPool(sizeof(GPUMaterial)            , MaterialInitialCapacity,         sizeof(GpuMemoryPoolHeader), false);
    MemoryPoolMap[lightSystem.DirectionalLightMemoryPoolId] = MemoryPool(sizeof(DirectionalLight)       , DirectionalLightInitialCapacity, sizeof(GpuMemoryPoolHeader), false);
    MemoryPoolMap[lightSystem.PointLightMemoryPoolId]       = MemoryPool(sizeof(PointLight)             , PointLightInitialCapacity,       sizeof(GpuMemoryPoolHeader), false);
    MemoryPoolMap[spriteSystem.SpriteInstanceMemoryPoolId]  = MemoryPool(sizeof(SpriteInstance)         , 512u,                                                         true);

    SceneDataBuffer sceneData = {};
    SceneDataBufferIndex = bufferSystem.CreateDynamicBuffer(&sceneData, sizeof(SceneDataBuffer), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    VulkanBuffer& sceneDataBuffer = bufferSystem.FindVulkanBuffer(SceneDataBufferIndex);
    SceneDataPtr = sceneDataBuffer.BufferMappedData();

    vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), sceneDataBuffer.BufferAllocation(), 0, sizeof(SceneDataBuffer));
    CreateGlobalBindlessDescriptorSet();
}

void MemoryPoolSystem::CreateGlobalBindlessDescriptorSet()
{
    DescripterPool = VulkanBoundDescriptorSet(16);
    DescripterPool.AddDescriptorSetBindings(Vector<VulkanDescriptorSet>
    {
            VulkanDescriptorSet
        {
            .Binding = Texture2DBinding,
            .DescriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .DescriptorCount = Texture2DInitialCapacity,
            .DescriptorPoolCount = Texture2DInitialCapacity,
            .StageFlags = VK_SHADER_STAGE_ALL,
            .DescriptorBindingFlags = VkDescriptorBindingFlags{ VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT },
            .pBindings = nullptr,
            .pImmutableSamplers = nullptr
        },
            VulkanDescriptorSet
        {
            .Binding = Texture3DBinding,
            .DescriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .DescriptorCount = Texture3DInitialCapacity,
            .DescriptorPoolCount = Texture3DInitialCapacity,
            .StageFlags = VK_SHADER_STAGE_ALL,
            .DescriptorBindingFlags = VkDescriptorBindingFlags{ VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT },
            .pBindings = nullptr,
            .pImmutableSamplers = nullptr
        },
            VulkanDescriptorSet
        {
            .Binding = CubeMapDescriptorBinding,
            .DescriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .DescriptorCount = TextureCubeMapInitialCapacity,
            .DescriptorPoolCount = TextureCubeMapInitialCapacity,
            .StageFlags = VK_SHADER_STAGE_ALL,
            .DescriptorBindingFlags = VkDescriptorBindingFlags{ VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT },
            .pBindings = nullptr,
            .pImmutableSamplers = nullptr
        }
    });
    DescripterPool.BuildDescriptorSets();
}

void MemoryPoolSystem::UpdateMemoryPool()
{
    for (auto& memoryPool : MemoryPoolMap)
    {
        memoryPool.second.UpdateMemoryPool(DescripterPool);
    }

    if (IsSceneBufferDirty)
    {
        vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), bufferSystem.FindVulkanBuffer(SceneDataBufferIndex).BufferAllocation(), 0, sizeof(SceneDataBuffer));
        IsSceneBufferDirty = false;
    }
}

uint32 MemoryPoolSystem::GetNextMemoryPoolId()
{
    uint memoryPoolBufferIndex;
    if (!FreeMemoryPoolIds.empty())
    {
        memoryPoolBufferIndex = FreeMemoryPoolIds.back();
        FreeMemoryPoolIds.pop_back();
    }
    else
    {
        memoryPoolBufferIndex = NextMemoryPoolIndex++;
    }
    return memoryPoolBufferIndex;
}

SceneDataBuffer& MemoryPoolSystem::UpdateSceneDataBuffer()
{
    IsSceneBufferDirty = true;
    return *reinterpret_cast<SceneDataBuffer*>(SceneDataPtr);
}

uint MemoryPoolSystem::AddMemoryPool(uint32 objectSize, uint32 initialCapacity, bool compactMemoryPool)
{
    uint32 memoryPoolId = GetNextMemoryPoolId();
    MemoryPoolMap[memoryPoolId] = MemoryPool(objectSize, initialCapacity, compactMemoryPool);
    return memoryPoolId;
}

uint MemoryPoolSystem::AddMemoryPool(void* initialData, uint32 objectCount, uint32 objectSize, uint32 initialCapacity, bool compactMemoryPool)
{
    uint32 memoryPoolId = GetNextMemoryPoolId();
    MemoryPoolMap[memoryPoolId] = MemoryPool(initialData, objectCount, objectSize, initialCapacity, compactMemoryPool);
    return memoryPoolId;
}

uint MemoryPoolSystem::AddMemoryPool(uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, bool compactMemoryPool)
{
    uint32 memoryPoolId = GetNextMemoryPoolId();
    MemoryPoolMap[memoryPoolId] = MemoryPool(objectSize, initialCapacity, memoryPoolGpuHeaderSize, compactMemoryPool);
    return memoryPoolId;
}

uint MemoryPoolSystem::AddMemoryPool(void* initialData, uint32 objectCount, uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, bool compactMemoryPool)
{
    uint32 memoryPoolId = GetNextMemoryPoolId();
    MemoryPoolMap[memoryPoolId] = MemoryPool(initialData, objectCount, objectSize, initialCapacity, memoryPoolGpuHeaderSize, compactMemoryPool);
    return memoryPoolId;
}

MemoryPool& MemoryPoolSystem::FindMemoryPool(uint32 memoryPoolId)
{
    return MemoryPoolMap.at(memoryPoolId);
}

const Vector<VkDescriptorBufferInfo> MemoryPoolSystem::GetSceneDataBufferDescriptor() const
{
    return Vector<VkDescriptorBufferInfo>
    {
        VkDescriptorBufferInfo
        {
            .buffer = bufferSystem.FindVulkanBuffer(SceneDataBufferIndex).Buffer(),
            .offset = 0,
            .range = VK_WHOLE_SIZE
        }
    };
}

const Vector<VkDescriptorImageInfo> MemoryPoolSystem::GetSubPassInputTextureDescriptor(VkGuid& renderPassId) const
{
    Vector<VkDescriptorImageInfo> descriptorSetInfoList;
    Vector<Texture> inputTextureList = renderSystem.FindRenderPassAttachmentList(renderPassId);
    for (auto& texture : inputTextureList)
    {
        descriptorSetInfoList.emplace_back(VkDescriptorImageInfo
            {
                .sampler = texture.texture.TextureSampler(),
                .imageView = texture.texture.TextureViews().front(),
                .imageLayout = texture.texture.TextureImageLayout()
            });
    }
    return descriptorSetInfoList;
}

const MemoryPoolLoader MemoryPoolSystem::GetMemoryPoolInfo()
{
    return MemoryPoolLoader
    {
        .GlobalBindlessPool = DescripterPool.DescriptorPool(),
        .GlobalBindlessDescriptorSet = DescripterPool.DescriptorSet(),
        .GlobalBindlessDescriptorSetLayout = DescripterPool.DescriptorSetLayout()
    };
}
