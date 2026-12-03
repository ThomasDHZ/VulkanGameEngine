#pragma once
#include "DLL.h"
#include <Platform.h>
#include <VulkanTexture.h>
#include "Pixel.h"
#include "enum.h"
#include "FileSystem.h"
#include <vk_mem_alloc.h>
#include "VulkanRenderPass.h"
#include <TextureDescriptorSetManager.h>

struct TextureLoader
{
    Vector<String> TextureFilePath;
    VkGuid TextureId;
    VkFormat TextureByteLayout;
    TextureTypeEnum TextureType;
    TextureUsageTypeEnum TextureUsageType;
    VkSamplerCreateInfo SamplerCreateInfo;
    uint32 MipMapCount;
};

struct Texture
{
    TextureGuid           textureGuid = TextureGuid();
    uint32                gpuTextureBufferIndex;
    VulkanTexture         texture;
    VkDescriptorSet       imGuiDescriptorSet = VK_NULL_HANDLE;
};

struct TextureReturnFileData
{
    Vector<byte>       TextureData;
    uint32             MipMapCount = 1;
    uint32             ArrayLayers = 1;
    uint32             BytesPerChannel = 0;
    ivec3              TextureDimensions = { 0, 0, 0 };
    VkFormat           TextureByteLayout = VK_FORMAT_UNDEFINED;
    VkImageAspectFlags TextureAspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
    VkImageLayout      TextureImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    bool               IsCubeMap = false;
    bool               IsDepthFormat = false;
    bool               IsStencil = false;
};

struct VulkanRenderPass;
struct RenderAttachmentLoader;
class ENGINE_DLL_EXPORT TextureSystem
{
public:
    static TextureSystem& Get();

private:
    TextureSystem() = default;
    ~TextureSystem() = default;
    TextureSystem(const TextureSystem&) = delete;
    TextureSystem& operator=(const TextureSystem&) = delete;
    TextureSystem(TextureSystem&&) = delete;
    TextureSystem& operator=(TextureSystem&&) = delete;

    TextureDescriptorSetManager Texture2dManager;
    TextureDescriptorSetManager Texture3dManager;
    TextureDescriptorSetManager CubeMapManager;

    TextureReturnFileData       LoadGeneralTexture(const TextureLoader& textureLoader);
    TextureReturnFileData       LoadPngTexture(const TextureLoader& textureLoader);
    TextureReturnFileData       LoadKtxTexture(const TextureLoader& textureLoader);

public:

    Vector<Texture>             TextureList;
    Vector<Texture>             Texture3DList;
    Vector<Texture>             CubeMapTextureList;

    Texture                     LoadTexture(const String& texturePath);
    Texture                     LoadTexture(const TextureLoader& textureLoader);
    void                        GenerateTexture(VkGuid& renderPassId, Vector<PushConstantUpdateRule>* pushConstantUpdates = nullptr);
    uint32                      AddToMemoryPool(VulkanTexture& texture);

    Texture                     FindTexture(const VkGuid& textureId);
    Texture                     FindTexture3D(const VkGuid& textureId);
    Texture                     FindCubeMapTexture(const VkGuid& textureId);
    const bool                  TextureExists(const TextureGuid& textureGuid) const;
    const bool                  Texture3DExists(const TextureGuid& textureGuid) const;
    const bool                  CubeMapTextureExists(const TextureGuid& textureGuid) const;
    void                        DestroyTexture(const VkGuid& textureId);
    void                        Destroy();
};
ENGINE_DLL_EXPORT extern  TextureSystem& textureSystem;
inline TextureSystem& TextureSystem::Get()
{
    static TextureSystem instance;
    return instance;
}

namespace nlohmann
{
}