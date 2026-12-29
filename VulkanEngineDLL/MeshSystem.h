#pragma once
#include "DLL.h"
#include <Platform.h>
#include "ShaderSystem.h"
#include "MemoryPoolSystem.h"
#include "RenderSystem.h"
#include "VertexLayoutRegistry.h"
#include "MeshPropertiesRegistery.h"
#include <xxhash.h>
#include <entt/entt.hpp>
#include <VulkanMesh.h>
#include "Vertex.h"
#include <Animation3d.h>
#include <Bone.h>

//#include <GltfLoaderSystem.h>

//enum VertexLayoutEnum2 : uint32
//{
//	kVertexLayout_NullVertex,
//	kVertexLayout_Vertex2D,
//	kVertexLayout_SkyBoxVertex,
//	kVertexLayout_Line2DVertex,
//	kVertexLayout_Line3DVertex,
//	kVertexLayout_PointVertex,
//	kVertexLayout_TextVertex,
//	kVertexLayout_Undefined
//};

enum MeshProperitesLayoutEnum : uint32
{
	kMeshPropertiesNone,
	kMeshPropertiesDefault,
	kMeshPropertiesPoint
};

struct MeshPropertiesStruct {
	alignas(16) uint  MaterialIndex;
	alignas(4)  uint  MeshLayerIndex;
	alignas(16) mat4  MeshTransform;
};
static_assert(sizeof(MeshPropertiesStruct) == 80, "size mismatch");

struct alignas(4) MeshBufferHeader
{
	uint MeshOffset;
	uint MeshCount;
	uint MeshSize;
};

struct Transform 
{
	vec3	   Translation = vec3(0.0f);
	Quaternion Rotation;
	vec3	   Scale	   = vec3(1.0f);
	mat4	   WorldMatrix = mat4(1.0f);
};

struct VertexLayout
{
	VertexTypeId			  VertexLayoutType			  = 0;
	VertexExtPropertiesTypeId VertexExtPropertiesType     = 0;
	size_t					  VertexCount				  = 0;
	uint32					  SizeOfVertex				  = 0;
	uint32					  SizeOfVertexProperties	  = 0;
	void*					  VertexData				  = nullptr;
	void*					  VertexPropertiesData		  = nullptr;
};

struct Node
{
	String		   NodeName;
	uint32		   ParentIndex = UINT32_MAX;
	uint32		   MeshIndex = UINT32_MAX;
	Transform	   NodeTransform;
};

typedef uint32 NodeIdKey;
typedef uint32 AnimationIdKey;
struct Model
{
	uint32								 ModelId = UINT32_MAX;
	uint32								 RootNodeId = UINT32_MAX;
	UnorderedMap<NodeIdKey, uint32>		 NodeIdMap;
};

struct Mesh
{
	uint32					  MeshId					  = UINT32_MAX;
	uint64					  MeshSharedAssetId			  = UINT64_MAX;
	uint32					  VertexMemoryPoolIndex		  = UINT32_MAX;
	uint32					  IndiceMemoryPoolIndex		  = UINT32_MAX;
	uint32					  InstanceMemoryPoolIndex	  = UINT32_MAX;
	uint32					  MeshPropertiesIndex		  = UINT32_MAX;
	VkGuid					  MaterialId;
	int						  MeshLayer;
	bool					  IsMaterialDirty			  = true;
};

struct SkeletonComponent
{
	uint32		 ModelId			   = UINT32_MAX;
	uint32		 RootNodeIndex		   = UINT32_MAX;
	uint32		 BoneCount			   = UINT32_MAX;
	uint32		 BoneStartIndex		   = UINT32_MAX;
	uint32		 CurrentAnimationIndex = 0;
	float		 AnimationTime		   = 0.0f;
	float		 PlaySpeed			   = 0.0f;
	Vector<Node> NodeList;
	Vector<mat4> FinalBoneTransformList;
	bool		 Playing			   = false;
	//	const tg3_skin* skins;          uint32_t skins_count;
};

struct MeshAssetData
{
	Vector<uint32>			  MeshIdUsageList			  = Vector<uint32>();
	uint32					  VertexBufferId			  = UINT32_MAX;
	uint32					  IndexBufferId				  = UINT32_MAX;
	uint32					  InstanceBufferId			  = UINT32_MAX;
	uint32					  VertexExtPropertiesBufferId = UINT32_MAX;
	uint32					  MeshProperitesBufferId	  = UINT32_MAX;
	uint32					  VertexCount				  = UINT32_MAX;
	uint32					  IndexCount				  = UINT32_MAX;
	uint32					  SizeofVertex				  = UINT32_MAX;
	uint32					  SizeofVertexProperties	  = UINT32_MAX;
	MeshTypeEnum			  MeshType					  = kMesh_Undefined;
	DrawFlagBits			  MeshDrawFlags				  = kDrawFlag_DrawDefault;
	VertexTypeId			  MeshVertexType			  = 0;
	MeshProperitesLayoutEnum  MeshPropertiesType		  = kMeshPropertiesNone;
};

struct MeshBoneWeights
{
	ivec4					  BoneID					  = ivec4(0);
	vec4					  BoneWeights				  = vec4(0.0f);
	mat4					  BoneTransform				  = mat4(0.0f);
};

struct Scene
{
	//	const tg3_light* lights;         uint32_t lights_count;
	//	const tg3_audio_emitter* audio_emitters; uint32_t audio_emitters_count;
	//	const tg3_audio_source* audio_sources;  uint32_t audio_sources_count;
	//	const tg3_camera* cameras;        uint32_t cameras_count;

	//	const tg3_accessor* accessors;      uint32_t accessors_count;
	//	const tg3_animation* animations;     uint32_t animations_count;
	//	const tg3_material* materials;      uint32_t materials_count;
	//	const tg3_mesh* meshes;         uint32_t meshes_count;
	//	const tg3_node* nodes;          uint32_t nodes_count;
	//	const tg3_texture* textures;       uint32_t textures_count;
	//	const tg3_image* images;         uint32_t images_count;
	//	const tg3_skin* skins;          uint32_t skins_count;
	//	const tg3_sampler* samplers;       uint32_t samplers_count;
	//	const tg3_scene* scenes;         uint32_t scenes_count;
	//	const tg3_file* files;          uint32_t files_count;
	//	const int32_t* thumbnails;     uint32_t thumbnails_count;
};

class ENGINE_DLL_EXPORT MeshSystem
{
public:
	static MeshSystem& Get();

private:
	MeshSystem() = default;
	~MeshSystem() = default;
	MeshSystem(const MeshSystem&) = delete;
	MeshSystem& operator=(const MeshSystem&) = delete;
	MeshSystem(MeshSystem&&) = delete;
	MeshSystem& operator=(MeshSystem&&) = delete;

	static constexpr size_t							Vertex2dCapacity = 16384u;
	static constexpr size_t							SpriteInstanceCapacity = 2048u;
	static constexpr size_t							SkyboxCapacity = 32u;
	static constexpr size_t							Line2dCapacity = 16u;
	static constexpr size_t							Line3dCapacity = 16u;
	static constexpr size_t							PointVertexCapacity = 4096u;
	static constexpr size_t							IndexCapacity = 32768u;
	static constexpr size_t							BoneCapacity = 4096u;

	uint32											IndexBufferMemoryPoolId = UINT32_MAX;
	Vector<uint32>									FreeNodeIds;
	Vector<uint32>									FreeMeshIds;
	Vector<uint32>									FreeModelIds;
	UnorderedMap<uint64, uint32>					MeshAssetLookup;
	UnorderedMap<VertexTypeId, uint32>				MeshVertexBufferLookup;
	UnorderedMap<VertexExtPropertiesTypeId, uint32> VertexExtPropertiesMemoryPoolLookUp;
	UnorderedMap<MeshPropertiesTypeId, uint32>		MeshPropertiesBufferLookup;
	Vector<MeshAssetData>							MeshAssetDataList;
	Vector<Mesh>									MeshList;
	Vector<Node>									NodeList;

	uint32											GetNextNodeId();
	uint32											GetNextMeshId();
	uint32											GetNextModelId();
	uint64											HashAssetKey(std::string_view key);
	//void											UpdateGameObjectTransform(Transform2DComponent* transform);
	//void											UpdateGameObjectTransform(Transform3DComponent* transform);
	//void											UpdateModelTransform(Model* model, const mat4& parentMatrix);
	//void											UpdateNodeTransform(Node* node, const mat4& parentMatrix);

public:
	Vector<Model>									ModelList;
	uint32											BoneBufferMemoryPoolId = UINT32_MAX;
	uint32											VertexMemoryPoolId = UINT32_MAX;
	uint32											MeshMemoryPoolId = UINT32_MAX;

	void											StartUp();
	void											CreateVertexLayoutMemoryPool(VertexTypeId vertexType, size_t sizeOfVertex, uint32 vertexStartCapacity, bool compactMemoryPool);
	void											CreateVertexExtPropertiesMemoryPool(VertexExtPropertiesTypeId vertexExtPropertiesType, size_t sizeOfMeshProperties, uint32 meshPropertiesStartCapacity, bool compactMemoryPool);
	void											CreateMeshPropertiesMemoryPool(MeshPropertiesTypeId meshPropertiesType, size_t sizeOfVertex, uint32 vertexStartCapacity, bool compactMemoryPool);
	uint											CreateMesh(const String& key, MeshTypeEnum meshType, VertexLayout& vertexData, int meshLayer, DrawFlagBits meshDrawFlags, VkGuid materialId = VkGuid());
	uint											CreateMesh(const String& key, MeshTypeEnum meshType, VertexLayout& vertexData, Vector<uint32>& indexList, int meshLayer, DrawFlagBits meshDrawFlags, VkGuid materialId = VkGuid());
	uint											CreateModel(const char* filename);
	uint											CreateSpriteMesh();
	uint											CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec3& color);
	uint											CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec4& color);
	uint											CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec3& startColor, const vec3& endColor);
	uint											CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec4& startColor, const vec4& endColor);
	uint											CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec3& color);
	uint											CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec4& color);
	uint											CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec3& startColor, const vec3& endColor);
	uint											CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec4& startColor, const vec4& endColor);
	const Vector<Mesh>								FindMeshByMeshKey(const String& meshKey);
	const Vector<Mesh>								FindMeshByMeshType(MeshTypeEnum meshType);
	const Vector<MeshDrawMessage>					DrawMesh(const String& meshKey, bool alphaPass);
	const Vector<MeshDrawMessage>					DrawMesh(MeshTypeEnum meshType, bool alphaPass);
	const Vector<MeshDrawMessage>					DrawInstancedMesh(uint32 instanceMeshId, uint32 instanceMemoryPoolId, bool alphaPass);

	void											Update(const float& deltaTime);
	void											Destroy(uint meshId);
	void											Destroy();
	Node&											FindNode(const uint32 nodeId);
	Node&											FindNode(const uint32 modelId, const uint32 nodeId);
	const Mesh&										FindMesh(const uint& meshId);
	MeshAssetData&									FindMeshAssetData(const uint64& meshAssetId);
	Mesh&											GetMesh(const uint& listIndex) { return MeshList[listIndex]; }
	void*											GetVertexData(const uint& meshId, size_t& returnVertexCount);
	void*											GetVertexPropertiesData(const uint& meshId, size_t& returnVertexCount);
};
ENGINE_DLL_EXPORT extern  MeshSystem& meshSystem;
inline MeshSystem& MeshSystem::Get()
{
	static MeshSystem instance;
	return instance;
}