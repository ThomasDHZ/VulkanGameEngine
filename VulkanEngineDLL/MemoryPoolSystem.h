#pragma once
#include "DLL.h"
#include <Platform.h>
#include "ShaderSystem.h"
#include <MemoryPool.h>
#include <VulkanBoundDescriptorSet.h>

enum MemoryPoolTypes
{
	kTexture2DMetadataBuffer,
	kTexture3DMetadataBuffer,
	kTextureCubeMapMetadataBuffer,
	kEndofPool
};

struct alignas(16) DirectionalLight
{
	vec3  LightColor = vec3(1.0f);
	float _pad0 = 0.0f;
	vec3  LightDirection = vec3(0.3f, 0.3f, 1.0f);
	float _pad1 = 0.0f;
	float LightIntensity = 1.5f;
	float ShadowStrength = 1.0f;
	float ShadowBias = 0.012f;
	float ShadowSoftness = 0.008f;
	uint  LightActive = 1;
	uint  _pad2 = 0;
	uint  _pad3 = 0;
	uint  _pad4 = 0;
	mat4  LightSpaceMatrix = mat4(1.0f);
};
static_assert(sizeof(DirectionalLight) % 16 == 0);
static_assert(offsetof(DirectionalLight, LightSpaceMatrix) % 16 == 0);


struct alignas(16) PointLight
{
	vec3  LightPosition = vec3(0.0f);
	float _pad0 = 0.0f;
	vec3  LightColor = vec3(1.0f, 0.95f, 0.8f);
	float LightRadius = 200.0f;
	float LightIntensity = 2.0f;
	float ShadowStrength = 1.0f;
	float ShadowBias = 0.012f;
	float ShadowSoftness = 0.008f;
	int   LightLayer = 0;
	uint  LightActive = 1;
	uint  _pad1 = 0;
	uint  _pad2 = 0;
	mat4  LightSpaceMatrix[6] = { mat4(1.0f), mat4(1.0f), mat4(1.0f), mat4(1.0f), mat4(1.0f), mat4(1.0f) };
};
static_assert(sizeof(PointLight) % 16 == 0);
static_assert(offsetof(PointLight, LightSpaceMatrix) % 16 == 0);

struct SpriteInstance
{
	vec2  SpritePosition;
	vec4  UVOffset;
	vec2  SpriteSize;
	ivec2 FlipSprite;
	vec4  Color;
	mat4  InstanceTransform;
	uint  MaterialId;
	uint  SpriteId;
	uint  SpriteLayer;
};

struct TextureDescriptorSetManager
{
	uint32              ActiveCount = 0;
	uint32              Capacity = 0;
	Vector<byte>        IsSlotActive;   // 0 = inactive, 1 = active
	Vector<uint32>      FreeIndices;

	uint32 AllocateTexture()
	{
		if (!FreeIndices.empty())
		{
			uint32 index = FreeIndices.back();
			FreeIndices.pop_back();
			IsSlotActive[index] = 1;
			if (index + 1 > ActiveCount)
				ActiveCount = index + 1;
			return index;
		}
		if (ActiveCount == Capacity) Resize(Capacity == 0 ? 16 : Capacity * 2);

		uint32 index = ActiveCount++;
		IsSlotActive[index] = 1;
		return index;
	}

	void FreeTexture(uint32 index)
	{
		if (index >= Capacity || !IsSlotActive[index])
			return;

		IsSlotActive[index] = 0;
		FreeIndices.push_back(index);
		while (ActiveCount > 0 && !IsSlotActive[ActiveCount - 1]) ActiveCount--;
	}

	void Resize(uint32 newCapacity)
	{
		if (newCapacity < ActiveCount) throw std::invalid_argument("New capacity can't be less than ActiveCount");

		Capacity = newCapacity;
		IsSlotActive.resize(newCapacity, 0);
	}
};

struct SceneDataBuffer
{
	alignas(4) uint32 HDRMapInputIndex;
	alignas(4) uint32 EnvironmentMapIndex;
	alignas(4) uint32 BRDFMapId;
	alignas(4) uint32 CubeMapId;
	alignas(4) uint32 IrradianceMapId;
	alignas(4) uint32 PrefilterMapId;
	alignas(4) uint32 DirectionalLightShadowMapId;
	alignas(4) uint32 DirectionalLightShadowTintMapId;
	alignas(4) uint32 PointLightShadowMapId;
	alignas(4) uint32 PointLightShadowTintMapId;
	alignas(4) float PointLightShadowMapCellSize;
	alignas(4) int   PointLightViewIndex;

	alignas(16) mat4 OrthoProjection;
	alignas(16) mat4 OrthoView;
	alignas(16) mat4 InverseOrthoProjection;
	alignas(16) mat4 InverseOrthoView;
	alignas(16) mat4 InversePerspectiveProjection;
	alignas(16) mat4 InversePerspectiveView;

	alignas(16) vec3 PerspectiveCameraPosition;
	alignas(4)  float     Time;
	alignas(16) vec3 PerspectiveViewDirection;
	alignas(4)  uint32  FrameIndex;
	alignas(8)  vec2 InvertResolution;
	alignas(8)  vec2 _padEnd;
};

struct MeshPropertiesStruct;
struct GPUMaterial;
class ENGINE_DLL_EXPORT MemoryPoolSystem
{
public:
	static MemoryPoolSystem& Get();

private:
	MemoryPoolSystem() = default;
	~MemoryPoolSystem() = default;
	MemoryPoolSystem(const MemoryPoolSystem&) = delete;
	MemoryPoolSystem& operator=(const MemoryPoolSystem&) = delete;
	MemoryPoolSystem(MemoryPoolSystem&&) = delete;
	MemoryPoolSystem& operator=(MemoryPoolSystem&&) = delete;

	static constexpr size_t									 MeshInitialCapacity = 4;
	static constexpr size_t									 MaterialInitialCapacity = 4;
	static constexpr size_t									 DirectionalLightInitialCapacity = 4;
	static constexpr size_t									 PointLightInitialCapacity = 4;

	uint													 NextMemoryPoolIndex = 0;
	Vector<uint32>											 FreeMemoryPoolIds;
	uint32													 GetNextMemoryPoolId();
	void													 CreateGlobalBindlessDescriptorSet();
	//void													 SwapMemoryPoolElement(MemoryPoolTypes memoryPoolType, uint32 oldSlotIndex, uint32 newSlotIndex);
	//void													 SwapSpriteInstanceMemoryPoolElement(uint32 oldSlotIndex, uint32 newSlotIndex);

public:

	static constexpr uint									 Texture2DBinding = 0;
	static constexpr uint									 Texture3DBinding = 1;
	static constexpr uint									 CubeMapDescriptorBinding = 2;

	static constexpr size_t									 Texture2DInitialCapacity = 4096;
	static constexpr uint32									 Texture3DInitialCapacity = 128; 
	static constexpr uint32									 TextureCubeMapInitialCapacity = 128;

	VulkanBoundDescriptorSet								 descripterPool;
	UnorderedMap<uint32, MemoryPool>						 MemoryPoolMap;
	TextureDescriptorSetManager								 Texture2dManager;
	TextureDescriptorSetManager								 Texture3dManager;
	TextureDescriptorSetManager								 CubeMapManager;

	uint32													 SceneDataBufferIndex = UINT32_MAX;
	void*													 SceneDataPtr = nullptr;
	bool													 IsSceneBufferDirty = true;

	uint32													 GpuDataBufferIndex = UINT32_MAX;
	size_t													 GpuDataBufferMemoryPoolSize = UINT32_MAX;
	Vector<byte>											 GpuDataBufferMemoryPool;
	void*													 MappedBufferPtr = nullptr;
	bool													 IsHeaderDirty = true;
	bool													 IsDescriptorSetDirty = true;

	void													 StartUp();
	void													 UpdateMemoryPool();
	//void													 SortSpriteInstancePool();

	//SpriteInstance&											 UpdateSpriteInstance(uint32 index);
	SceneDataBuffer&										 UpdateSceneDataBuffer();

	uint32													 AddToMemoryPool(VulkanTexture& texture);
	//Vector<SpriteInstance*>									 GetActiveSpriteInstancePointers();

	//Vector<SpriteInstance>									 SpriteInstanceBufferList();
	//uint32													 FindFirstAlphaSpriteIndex();

	const Vector<VkDescriptorBufferInfo>					 GetSceneDataBufferDescriptor() const;
	const Vector<VkDescriptorImageInfo>						 GetSubPassInputTextureDescriptor(VkGuid& renderPassId) const;
	const MemoryPoolLoader									 GetMemoryPoolInfo();
};
ENGINE_DLL_EXPORT extern  MemoryPoolSystem& memoryPoolSystem;
inline MemoryPoolSystem& MemoryPoolSystem::Get()
{
	static MemoryPoolSystem instance;
	return instance;
}
