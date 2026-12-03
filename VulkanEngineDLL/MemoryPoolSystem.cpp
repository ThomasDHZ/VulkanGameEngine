#include "MemoryPoolSystem.h"
#include "MeshSystem.h"
#include "MaterialSystem.h"
#include "LightSystem.h"
#include "RenderSystem.h"

MemoryPoolSystem& memoryPoolSystem = MemoryPoolSystem::Get();

void MemoryPoolSystem::StartUp()
{
    meshSystem.MeshMemoryPoolId              = GetNextMemoryPoolId();
    materialSystem.MaterialMemoryPoolId      = GetNextMemoryPoolId();
    lightSystem.DirectionalLightMemoryPoolId = GetNextMemoryPoolId();
    lightSystem.PointLightMemoryPoolId       = GetNextMemoryPoolId();

    MemoryPoolMap[meshSystem.MeshMemoryPoolId]              = MemoryPool(sizeof(MeshPropertiesStruct) , 16, sizeof(GpuMemoryPoolHeader), false);
    MemoryPoolMap[materialSystem.MaterialMemoryPoolId]      = MemoryPool(sizeof(GPUMaterial)          , 16, sizeof(GpuMemoryPoolHeader), false);
    MemoryPoolMap[lightSystem.DirectionalLightMemoryPoolId] = MemoryPool(sizeof(DirectionalLight)     , 16, sizeof(GpuMemoryPoolHeader), false);
    MemoryPoolMap[lightSystem.PointLightMemoryPoolId]       = MemoryPool(sizeof(PointLight)           , 16, sizeof(GpuMemoryPoolHeader), false);

    SceneDataBuffer sceneData = {};
    SceneDataBufferIndex = bufferSystem.CreateDynamicBuffer(&sceneData, sizeof(SceneDataBuffer), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    VulkanBuffer& sceneDataBuffer = bufferSystem.FindVulkanBuffer(SceneDataBufferIndex);
    SceneDataPtr = sceneDataBuffer.BufferMappedData();

    vmaFlushAllocation(bufferSystem.VmaAllocatorHandle(), sceneDataBuffer.BufferAllocation(), 0, sizeof(SceneDataBuffer));
    CreateGlobalBindlessDescriptorSet();
}

void MemoryPoolSystem::CreateGlobalBindlessDescriptorSet()
{
    descripterPool = VulkanBoundDescriptorSet(16);
    descripterPool.AddDescriptorSetBindings(Vector<VulkanDescriptorSet>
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
    descripterPool.BuildDescriptorSets();
}

//void MemoryPoolSystem::SwapSpriteInstanceMemoryPoolElement(uint32 oldSlotIndex, uint32 newSlotIndex)
//{
//    SwapMemoryPoolElement(MemoryPoolTypes::kSpriteInstanceBuffer, oldSlotIndex, newSlotIndex);
//
//    MemoryPoolSubBufferHeader& memoryPoolSubPool = MemorySubPoolHeader[kSpriteInstanceBuffer];
//    auto UpdateFreeIndices = [&memoryPoolSubPool](uint index)
//        {
//            auto it = std::find(memoryPoolSubPool.FreeIndices.begin(), memoryPoolSubPool.FreeIndices.end(), index);
//            if (memoryPoolSubPool.IsSlotActive[index])
//            {
//                if (it != memoryPoolSubPool.FreeIndices.end()) memoryPoolSubPool.FreeIndices.erase(it);
//            }
//            else if (it == memoryPoolSubPool.FreeIndices.end()) memoryPoolSubPool.FreeIndices.emplace_back(index);
//        };
//
//    SpriteInstance& spriteInstance1 = UpdateSpriteInstance(oldSlotIndex);
//    SpriteInstance& spriteInstance2 = UpdateSpriteInstance(newSlotIndex);
//
//    std::swap(spriteInstance1.SpriteId, spriteInstance2.SpriteId);
//    std::swap(memoryPoolSubPool.IsSlotActive[oldSlotIndex], memoryPoolSubPool.IsSlotActive[newSlotIndex]);
//
//    UpdateFreeIndices(oldSlotIndex);
//    UpdateFreeIndices(newSlotIndex);
//}
//
//void MemoryPoolSystem::SortSpriteInstancePool()
//{
//    auto& pool = MemorySubPoolHeader[kSpriteInstanceBuffer];
//    if (!MappedBufferPtr || pool.ActiveCount == 0) return;
//
//    byte* base = static_cast<byte*>(MappedBufferPtr) + pool.Offset;
//    auto spriteAt = [&](uint32 slot) -> const SpriteInstance&
//        {
//            return *reinterpret_cast<const SpriteInstance*>(base + slot * pool.Size);
//        };
//    auto hasAlpha = [&](uint32 slot)
//        {
//            const SpriteInstance& sprite = spriteAt(slot);
//            const Material& material = materialSystem.FindMaterial(materialSystem.FindMemoryPoolIndexByGuid(sprite.MaterialId));
//            return (material.FeatureMask & MaterialPropertiesEnum::kMaterialFeature_UsingAlpha) != 0;
//        };
//
//    Vector<uint32> slots;
//    slots.reserve(pool.ActiveCount);
//    for (uint32 x = 0; x < pool.IsSlotActive.size(); ++x)
//    {
//        if (pool.IsSlotActive[x]) slots.push_back(x);
//    }
//
//    std::stable_sort(slots.begin(), slots.end(), [&](uint32 a, uint32 b)
//        {
//            return !hasAlpha(a) && hasAlpha(b);
//        });
//
//    const uint32 slotSize = static_cast<uint32>(slots.size());
//    Vector<byte> packed(slotSize * pool.Size);
//    for (uint32 x = 0; x < slotSize; ++x)
//    {
//        std::memcpy(packed.data() + x * pool.Size, base + slots[x] * pool.Size, pool.Size);
//    }
//    if (slotSize > 0) std::memcpy(base, packed.data(), slotSize * pool.Size);
//
//    std::fill(pool.IsSlotActive.begin(), pool.IsSlotActive.end(), byte{ 0x00 });
//    pool.FreeIndices.clear();
//    for (uint32 x = 0; x < slotSize; ++x)
//    {
//        pool.IsSlotActive[x] = 1;
//    }
//    for (uint32 x = slotSize; x < pool.Capacity; ++x)
//    {
//        pool.FreeIndices.push_back(pool.Capacity - 1 - x); 
//    }
//    pool.ActiveCount = slotSize;
//    pool.IsDirty = true;
//    RefreshGpuHeaderCounts();
//}
//
//uint32 MemoryPoolSystem::FindFirstAlphaSpriteIndex()
//{
//    auto& pool = MemorySubPoolHeader[kSpriteInstanceBuffer];
//    if (!MappedBufferPtr || pool.ActiveCount == 0) return pool.ActiveCount; 
//
//    const byte* base = static_cast<const byte*>(MappedBufferPtr) + pool.Offset;
//    const uint32 limit = std::min(pool.ActiveCount, static_cast<uint32>(pool.IsSlotActive.size()));
//
//    for (uint32 x = 0; x < limit; ++x)
//    {
//        if (!pool.IsSlotActive[x]) continue;
//
//        const SpriteInstance& sprite = *reinterpret_cast<const SpriteInstance*>(base + x * pool.Size);
//        const Material& material = materialSystem.FindMaterial( materialSystem.FindMemoryPoolIndexByGuid(sprite.MaterialId));
//        if ((material.FeatureMask & MaterialPropertiesEnum::kMaterialFeature_UsingAlpha) != 0) return x;
//    }
//    return pool.ActiveCount;
//}
//
//void MemoryPoolSystem::SwapMemoryPoolElement(MemoryPoolTypes memoryPoolType, uint32 oldSlotIndex, uint32 newSlotIndex)
//{
//    if (oldSlotIndex == newSlotIndex) return;
//
//    MemoryPoolSubBufferHeader& memoryPoolSubPool = MemorySubPoolHeader[memoryPoolType];
//    if (oldSlotIndex >= memoryPoolSubPool.Capacity || newSlotIndex >= memoryPoolSubPool.Capacity) throw std::out_of_range("slot out of range");
//
//    uint32 oldOffset = memoryPoolSubPool.Offset + (oldSlotIndex * memoryPoolSubPool.Size);
//    uint32 newOffset = memoryPoolSubPool.Offset + (newSlotIndex * memoryPoolSubPool.Size);
//
//    void* swapCopyPtr = memorySystem.AddPtrBuffer<void*>(memoryPoolSubPool.Size, __FILE__, __LINE__, __func__);
//    std::memcpy(swapCopyPtr, static_cast<byte*>(MappedBufferPtr) + newOffset, memoryPoolSubPool.Size);
//    std::memcpy(static_cast<byte*>(MappedBufferPtr) + newOffset, static_cast<byte*>(MappedBufferPtr) + oldOffset, memoryPoolSubPool.Size);
//    std::memcpy(static_cast<byte*>(MappedBufferPtr) + oldOffset, swapCopyPtr, memoryPoolSubPool.Size);
//    memorySystem.DeletePtr(swapCopyPtr);
//
//    memoryPoolSubPool.IsDirty = true;
//}

void MemoryPoolSystem::UpdateMemoryPool()
{
    for (auto& memoryPool : MemoryPoolMap)
    {
        memoryPool.second.UpdateMemoryPool(memoryPoolSystem.descripterPool);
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

uint32 MemoryPoolSystem::AddToMemoryPool(VulkanTexture& texture)
{
    if (texture.IsCubeMap())
    {
        uint32 gpuTextureIndex = CubeMapManager.AllocateTexture();
        memoryPoolSystem.descripterPool.UpdateTextureDescriptorSet(gpuTextureIndex, texture, memoryPoolSystem.CubeMapDescriptorBinding);
        return gpuTextureIndex;
    }
    else
    {
        uint32 gpuTextureIndex = Texture2dManager.AllocateTexture();
        memoryPoolSystem.descripterPool.UpdateTextureDescriptorSet(gpuTextureIndex, texture, memoryPoolSystem.Texture2DBinding);
        return gpuTextureIndex;
    }
}

//Vector<SpriteInstance*> MemoryPoolSystem::GetActiveSpriteInstancePointers()
//{
//    auto& sub = MemorySubPoolHeader[kSpriteInstanceBuffer];
//    if (sub.ActiveCount == 0 || !MappedBufferPtr) return {};
//
//    Vector<SpriteInstance*> pointers;
//    pointers.reserve(sub.ActiveCount);
//    byte* base = static_cast<byte*>(MappedBufferPtr) + sub.Offset;
//    for (uint32 x = 0; x < sub.Capacity; ++x)
//    {
//        if (sub.IsSlotActive[x])
//        {
//            pointers.push_back(reinterpret_cast<SpriteInstance*>(base + x * sub.Size));
//        }
//    }
//    sub.IsDirty = true;
//    return pointers;
//}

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
        .GlobalBindlessPool = descripterPool.DescriptorPool(),
        .GlobalBindlessDescriptorSet = descripterPool.DescriptorSet(),
        .GlobalBindlessDescriptorSetLayout = descripterPool.DescriptorSetLayout()
    };
}
