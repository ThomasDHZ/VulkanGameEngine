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

	static constexpr size_t				MeshInitialCapacity = 16;
	static constexpr size_t				MaterialInitialCapacity = 16;
	static constexpr size_t				DirectionalLightInitialCapacity = 16;
	static constexpr size_t				PointLightInitialCapacity = 16;

	static constexpr uint32				Texture2DInitialCapacity = 4096;
	static constexpr uint32				Texture3DInitialCapacity = 128;
	static constexpr uint32				TextureCubeMapInitialCapacity = 128;


	uint								NextMemoryPoolIndex = 0;
	Vector<uint32>					    FreeMemoryPoolIds;

	void*								SceneDataPtr = nullptr;
	bool								IsSceneBufferDirty = true;

	UnorderedMap<uint32, MemoryPool>	MemoryPoolMap;

	uint32								GetNextMemoryPoolId();
	void								CreateGlobalBindlessDescriptorSet();

public:

	static constexpr uint				Texture2DBinding = 0;
	static constexpr uint				Texture3DBinding = 1;
	static constexpr uint				CubeMapDescriptorBinding = 2;

	uint32								SceneDataBufferIndex = UINT32_MAX;
	VulkanBoundDescriptorSet			DescripterPool;

	template<typename T>
	uint AddMemoryPool(Vector<T>& objectList, uint32 initialCapacity, bool compactMemoryPool)
	{
		return AddMemoryPool(objectList.data(), sizeof(T), objectList.size(), compactMemoryPool);
	}

	template<typename T>
	uint AddMemoryPool(Vector<T>& objectList, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, bool compactMemoryPool)
	{
		return AddMemoryPool(objectList.data(), sizeof(T), objectList.size(), memoryPoolGpuHeaderSize, compactMemoryPool);
	}

	void								 StartUp();
	void								 UpdateMemoryPool();
	SceneDataBuffer&					 UpdateSceneDataBuffer();
	//uint								 AddMemoryPool(uint32 objectSize, uint32 initialCapacity, bool compactMemoryPool);
	//uint								 AddMemoryPool(void* initialData, uint32 objectSize, uint32 objectCount, uint32 initialCapacity, bool compactMemoryPool);
	//uint								 AddMemoryPool(uint32 objectSize, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, bool compactMemoryPool);
	//uint								 AddMemoryPool(void* initialData, uint32 objectSize, uint32 objectCount, uint32 initialCapacity, uint32 memoryPoolGpuHeaderSize, bool compactMemoryPool);
	MemoryPool&							 FindMemoryPool(uint32 memoryPoolId);
	const Vector<VkDescriptorBufferInfo> GetSceneDataBufferDescriptor() const;
	const Vector<VkDescriptorImageInfo>	 GetSubPassInputTextureDescriptor(VkGuid& renderPassId) const;
	const MemoryPoolLoader				 GetMemoryPoolInfo();
};
ENGINE_DLL_EXPORT extern  MemoryPoolSystem& memoryPoolSystem;
inline MemoryPoolSystem& MemoryPoolSystem::Get()
{
	static MemoryPoolSystem instance;
	return instance;
}
