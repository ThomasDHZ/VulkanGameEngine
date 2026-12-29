#include "MeshSystem.h"
#include "BufferSystem.h"
#include "MaterialSystem.h"
#include "RenderSystem.h"
#include "EngineConfigSystem.h"
#include "GameObjectSystem.h"
#include "SpriteSystem.h"
#include "LevelSystem.h"
#include <Bone.h>
#include "GltfLoaderSystem.h"

MeshSystem& meshSystem = MeshSystem::Get();

void MeshSystem::StartUp()
{
	BoneBufferMemoryPoolId	= memoryPoolSystem.AddMemoryPool(sizeof(Bone),	 BoneCapacity, true);
	IndexBufferMemoryPoolId = memoryPoolSystem.AddMemoryPool(sizeof(uint32), IndexCapacity, true);
}

void MeshSystem::CreateVertexLayoutMemoryPool(VertexTypeId vertexType, size_t sizeOfVertex, uint32 vertexStartCapacity, bool compactMemoryPool)
{
	MeshVertexBufferLookup[vertexType] = memoryPoolSystem.AddMemoryPool(sizeOfVertex, vertexStartCapacity, compactMemoryPool);
}

void MeshSystem::CreateVertexExtPropertiesMemoryPool(VertexExtPropertiesTypeId vertexExtPropertiesType, size_t sizeOfMeshProperties, uint32 meshPropertiesStartCapacity, bool compactMemoryPool)
{
	VertexExtPropertiesMemoryPoolLookUp[vertexExtPropertiesType] = memoryPoolSystem.AddMemoryPool(sizeOfMeshProperties, meshPropertiesStartCapacity, sizeof(GpuMemoryPoolHeader), compactMemoryPool);
}

void MeshSystem::CreateMeshPropertiesMemoryPool(MeshPropertiesTypeId meshPropertiesType, size_t sizeOfMeshProperties, uint32 meshPropertiesStartCapacity, bool compactMemoryPool)
{
	MeshPropertiesBufferLookup[meshPropertiesType] = memoryPoolSystem.AddMemoryPool(sizeOfMeshProperties, meshPropertiesStartCapacity, sizeof(GpuMemoryPoolHeader), compactMemoryPool);
}

uint32 MeshSystem::GetNextNodeId()
{
	if (!FreeNodeIds.empty())
	{
		uint32 id = FreeNodeIds.back();
		FreeNodeIds.pop_back();
		return id;
	}
	return NodeList.size();
}

uint32 MeshSystem::GetNextMeshId()
{
	if (!FreeMeshIds.empty())
	{
		uint32 id = FreeMeshIds.back();
		FreeMeshIds.pop_back();
		return id;
	}
	return MeshList.size();
}

uint32 MeshSystem::GetNextModelId()
{
	if (!FreeModelIds.empty())
	{
		uint32 id = FreeModelIds.back();
		FreeModelIds.pop_back();
		return id;
	}
	return MeshList.size();
}

uint MeshSystem::CreateMesh(const String& key, MeshTypeEnum meshType, VertexLayout& vertexData, int meshLayer, DrawFlagBits meshDrawFlags, VkGuid materialId)
{
	uint meshId = meshSystem.GetNextMeshId();
	uint64 meshHash = HashAssetKey(key);
	uint assetId = UINT32_MAX;
	auto it = MeshAssetLookup.find(meshHash);
	if (it != MeshAssetLookup.end())
	{
		assetId = it->second;
	}
	if (assetId == UINT32_MAX)
	{
		MeshAssetDataList.emplace_back(MeshAssetData
			{
				.VertexBufferId = MeshVertexBufferLookup[vertexData.VertexLayoutType],
				.VertexExtPropertiesBufferId = VertexExtPropertiesMemoryPoolLookUp[vertexData.VertexExtPropertiesType],
				.VertexCount = (uint32)vertexData.VertexCount,
				.SizeofVertex = vertexData.SizeOfVertex,
				.SizeofVertexProperties = vertexData.SizeOfVertexProperties,
				.MeshType = meshType,
				.MeshDrawFlags = meshDrawFlags,
				.MeshVertexType = vertexData.VertexLayoutType
			});
		MeshAssetLookup[meshHash] = MeshAssetDataList.size() - 1;

	}

	uint32 meshPropertiesIndex = memoryPoolSystem.FindMemoryPool(MeshMemoryPoolId).AllocateObject();
	MeshPropertiesStruct& properties = memoryPoolSystem.FindMemoryPool(MeshMemoryPoolId).UpdateMemoryPoolObject<MeshPropertiesStruct>(meshPropertiesIndex);
	properties.MaterialIndex = UINT32_MAX;
	properties.MeshTransform = mat4(1.0f);

	MeshList.emplace_back(Mesh
		{
			.MeshId = meshId,
			.MeshSharedAssetId = meshHash,
			.VertexMemoryPoolIndex = meshType == MeshTypeEnum::kMesh_InstanceMesh ? UINT32_MAX : memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[vertexData.VertexLayoutType]).AllocateObjectBlock(vertexData.VertexData, vertexData.SizeOfVertex, (uint32)vertexData.VertexCount),
			.IndiceMemoryPoolIndex = UINT32_MAX,
			.MeshPropertiesIndex = static_cast<uint32>(meshPropertiesIndex),
			.MaterialId = materialId,
			.MeshLayer = meshLayer
		});
	return meshId;
}

uint MeshSystem::CreateMesh(const String& key, MeshTypeEnum meshType, VertexLayout& vertexData, Vector<uint32>& indexList, int meshLayer, DrawFlagBits meshDrawFlags, VkGuid materialId)
{
	uint meshId = meshSystem.GetNextMeshId();
	uint64 meshHash = HashAssetKey(key);
	uint assetId = UINT32_MAX;
	auto it = MeshAssetLookup.find(meshHash);
	if (it != MeshAssetLookup.end())
	{
		assetId = it->second;
	}
	if (assetId == UINT32_MAX)
	{
		MeshAssetDataList.emplace_back(MeshAssetData
			{
				.VertexBufferId = MeshVertexBufferLookup[vertexData.VertexLayoutType],
				.IndexBufferId = IndexBufferMemoryPoolId,
				.VertexExtPropertiesBufferId = VertexExtPropertiesMemoryPoolLookUp[vertexData.VertexExtPropertiesType],
				.VertexCount = (uint32)vertexData.VertexCount,
				.IndexCount = static_cast<uint>(indexList.size()),
				.SizeofVertex = vertexData.SizeOfVertex,
				.SizeofVertexProperties = vertexData.SizeOfVertexProperties,
				.MeshType = meshType,
				.MeshDrawFlags = meshDrawFlags,
				.MeshVertexType = vertexData.VertexLayoutType
			});
		MeshAssetLookup[meshHash] = MeshAssetDataList.size() - 1;
	}

	uint32 objectIndex = memoryPoolSystem.FindMemoryPool(MeshMemoryPoolId).AllocateObject();
	MeshPropertiesStruct& properties = memoryPoolSystem.FindMemoryPool(MeshMemoryPoolId).UpdateMemoryPoolObject<MeshPropertiesStruct>(objectIndex);
	properties.MaterialIndex = UINT32_MAX;
	properties.MeshLayerIndex = meshLayer;
	properties.MeshTransform = mat4(1.0f);

	MeshList.emplace_back(Mesh
		{
			.MeshId = meshId,
			.MeshSharedAssetId = meshHash,
			.VertexMemoryPoolIndex = meshType == MeshTypeEnum::kMesh_InstanceMesh ? UINT32_MAX : memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[vertexData.VertexLayoutType]).AllocateObjectBlock(vertexData.VertexData, vertexData.SizeOfVertex, (uint32)vertexData.VertexCount),
			.IndiceMemoryPoolIndex = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).AllocateObjectBlock(indexList.data(), sizeof(uint32), indexList.size()),
			.MeshPropertiesIndex = static_cast<uint32>(objectIndex),
			.MaterialId = materialId,
			.MeshLayer = meshLayer
		});
	return meshId;
}

uint MeshSystem::CreateModel(const char* filename)
{
	GltfModelId modelId = gltfLoaderSystem.LoadModel("Models//TestAnimModel//model.glb");
	//GltfSceneId sceneId = gltfLoaderSystem.LoadScene(modelId);
	//const tg3_model* gltfModel = gltfLoaderSystem.GetModel(modelId);
	//const tg3_scene* gltfScene = gltfLoaderSystem.GetScene(sceneId);
	//for (auto x = 0; x < gltfScene->nodes_count; x++)
	//{
	//	gltfLoaderSystem.LoadNode(modelId, &gltfModel->nodes[gltfScene->nodes[x]], nullptr, (GltfNodeId)gltfScene->nodes[x]);
	//}
	//ModelList.emplace_back(Model
	//{
	//	.ModelId = GetNextModelId(),
	//	.CurrentAnimationId = 0,
	//});

	//for (auto node : Span(gltfModel->nodes, gltfModel->nodes_count))
	//{
	//	NodeIdMap[] = Node
	//	{
	//		.NodeId = GetNextNodeId(),
	//		.ParentNodeId = NodeIdMap[]
	//		.NodeName = String(node.name),
	//	}
	//	node.translation
	//}
	return uint();
}

uint MeshSystem::CreateSpriteMesh()
{
	Vector<uint32> spriteIndexList =
	{
		0, 3, 1,
		1, 3, 2
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = 1,
		.VertexCount = 0,
		.SizeOfVertex = 0,
		.VertexData = nullptr,
	};

	return meshSystem.CreateMesh("__SpriteMesh__", kMesh_InstanceMesh, vertexData, spriteIndexList, 0, DrawFlagBits::kDrawFlag_DrawInstance);
}

uint MeshSystem::CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec3& color)
{
	Vector<LineVertex2d> lineVertexList =
	{
		{startPoint, vec4(color.x, color.y, color.z, 1.0f)},
		{endPoint  , vec4(color.x, color.y, color.z, 1.0f)}
	};
	
	Vector<uint32> lineIndexList = 
	{
		0, 1
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = 3,
		.VertexCount = lineVertexList.size(),
		.SizeOfVertex = sizeof(LineVertex2d),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh2D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec4& color)
{
	Vector<LineVertex2d> lineVertexList =
	{
		{startPoint, color},
		{endPoint  , color}
	};

	Vector<uint32> lineIndexList =
	{
		0, 1
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = 3,
		.VertexCount = lineVertexList.size(),
		.SizeOfVertex = sizeof(LineVertex2d),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh2D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec3& startColor, const vec3& endColor)
{
	Vector<LineVertex2d> lineVertexList =
	{
		{startPoint, vec4(startColor.x, startColor.y, startColor.z, 1.0f)},
		{endPoint  , vec4(endColor.x, endColor.y, endColor.z, 1.0f)}
	};

	Vector<uint32> lineIndexList =
	{
		0, 1
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = 3,
		.VertexCount = lineVertexList.size(),
		.SizeOfVertex = sizeof(LineVertex2d),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh2D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec4& startColor, const vec4& endColor)
{
	Vector<LineVertex2d> lineVertexList =
	{
		{startPoint, startColor},
		{endPoint  , endColor}
	};

	Vector<uint32> lineIndexList =
	{
		0, 1
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = 3,
		.VertexCount = lineVertexList.size(),
		.SizeOfVertex = sizeof(LineVertex2d),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh2D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec3& color)
{
	Vector<LineVertex3d> lineVertexList =
	{
		{startPoint, vec4(color.x, color.y, color.z, 1.0f)},
		{endPoint  , vec4(color.x, color.y, color.z, 1.0f)}
	};

	Vector<uint32> lineIndexList =
	{
		0, 1
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = 4,
		.VertexCount = lineVertexList.size(),
		.SizeOfVertex = sizeof(LineVertex3d),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh3D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec4& color)
{
	Vector<LineVertex3d> lineVertexList =
	{
		{startPoint, color},
		{endPoint  , color}
	};

	Vector<uint32> lineIndexList =
	{
		0, 1
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = 4,
		.VertexCount = lineVertexList.size(),
		.SizeOfVertex = sizeof(LineVertex3d),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh3D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec3& startColor, const vec3& endColor)
{
	Vector<LineVertex3d> lineVertexList =
	{
		{startPoint, vec4(startColor.x, startColor.y, startColor.z, 1.0f)},
		{endPoint  , vec4(endColor.x, endColor.y, endColor.z, 1.0f)}
	};

	Vector<uint32> lineIndexList =
	{
		0, 1
	};

	VertexLayout vertexData =
	{
			.VertexLayoutType = 4,
		.VertexCount = lineVertexList.size(),
		.SizeOfVertex = sizeof(LineVertex3d),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh3D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec4& startColor, const vec4& endColor)
{
	Vector<LineVertex3d> lineVertexList =
	{
		{startPoint, startColor},
		{endPoint  , endColor}
	};

	Vector<uint32> lineIndexList =
	{
		0, 1
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = 4,
		.VertexCount = lineVertexList.size(),
		.SizeOfVertex = sizeof(LineVertex3d),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh3D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

void MeshSystem::Update(const float& deltaTime)
{
	for (size_t x = 0; x < MeshList.size(); ++x)
	{
		Mesh& mesh = MeshList[x];
		//if (mesh.MeshId == UINT32_MAX) continue;
		//if (!mesh.IsTransformDirty && !mesh.IsMaterialDirty) continue;

		bool changed = false;
		MeshPropertiesStruct& properties = memoryPoolSystem.FindMemoryPool(MeshMemoryPoolId).UpdateMemoryPoolObject<MeshPropertiesStruct>(mesh.MeshPropertiesIndex);
		//if (mesh.IsTransformDirty)
		//{
		//	glm::mat4 model(1.0f);
		//	model = glm::translate(model, mesh.Position);
		//	model = glm::rotate(model, glm::radians(mesh.Rotation.x), glm::vec3(1, 0, 0));
		//	model = glm::rotate(model, glm::radians(mesh.Rotation.y), glm::vec3(0, 1, 0));
		//	model = glm::rotate(model, glm::radians(mesh.Rotation.z), glm::vec3(0, 0, 1));
		//	model = glm::scale(model, mesh.Scale);

		//	properties.MeshTransform = model;
		//	mesh.IsTransformDirty = false;
		//}
		properties.MeshLayerIndex = mesh.MeshLayer;
		if (mesh.IsMaterialDirty)
		{
			uint32 matIndex = (mesh.MaterialId != VkGuid()) ? materialSystem.FindMaterialPoolIndex(mesh.MaterialId) : 0u;
			if (properties.MaterialIndex != matIndex)
			{
				properties.MaterialIndex = matIndex;
				changed = true;
			}
			mesh.IsMaterialDirty = false;
		}
	}
}

void MeshSystem::Destroy(uint meshId)
{
	Mesh& mesh = MeshList[meshId];
	//ObjectDataPool.FreeDataSlot(mesh.ObjectDataIndex);
	// Assets are shared — only destroy if no references left (optional refcounting later)
	// For now: never destroy shared assets (leak ok for simple engine, or add refcount)
	mesh.MeshId = UINT32_MAX;
	FreeMeshIds.push_back(meshId);
}

void MeshSystem::Destroy()
{
	for (auto& mesh : MeshList)
	{
		if (mesh.MeshId != UINT32_MAX)
		{
			//ObjectDataPool.FreeDataSlot(mesh.ObjectDataIndex);
		}
	}
	for (auto& asset : MeshAssetDataList)
	{
		bufferSystem.DestroyBuffer(bufferSystem.FindVulkanBuffer(asset.VertexBufferId));
		bufferSystem.DestroyBuffer(bufferSystem.FindVulkanBuffer(asset.IndexBufferId));
	}
	MeshAssetDataList.clear();
	MeshList.clear();
	FreeMeshIds.clear();
}
Node& MeshSystem::FindNode(const uint32 nodeId)
{
	return NodeList[nodeId];
}

Node& MeshSystem::FindNode(const uint32 modelId, const uint32 nodeId)
{
	return NodeList[ModelList[modelId].NodeIdMap[nodeId]];
}

const Mesh& MeshSystem::FindMesh(const uint& meshId)
{
	return MeshList[meshId];
}

const Vector<Mesh> MeshSystem::FindMeshByMeshKey(const String& meshKey)
{
	Vector<Mesh> result;
	uint64 sharedAssetId = HashAssetKey(meshKey);
	for (const auto& mesh : MeshList)
	{
		if (sharedAssetId == mesh.MeshSharedAssetId)
		{
			result.emplace_back(mesh);
		}
	}
	return result;
}

const Vector<Mesh> MeshSystem::FindMeshByMeshType(MeshTypeEnum meshType)
{
	Vector<Mesh> result;
	for (const auto& mesh : MeshList)
	{
		const MeshAssetData& meshAsset = FindMeshAssetData(mesh.MeshSharedAssetId);
		if (meshAsset.MeshType == meshType && mesh.MeshId != UINT32_MAX)
		{
			result.emplace_back(mesh);
		}
	}
	return result;
}

const Vector<MeshDrawMessage> MeshSystem::DrawMesh(const String& meshKey, bool alphaPass)
{
	Vector<MeshDrawMessage> meshDrawMessageList;
	const Vector<Mesh>& meshList = meshSystem.FindMeshByMeshKey(meshKey);
	for (auto& mesh : meshList)
	{
		if (alphaPass)
		{
			if (mesh.MaterialId == VkGuid()) continue;
			const Material material = materialSystem.FindMaterial(mesh.MaterialId);
			if ((material.FeatureMask & kMaterialFeature_UsingAlpha) != alphaPass) continue;
		}

		const MeshAssetData& meshAsset = meshSystem.FindMeshAssetData(mesh.MeshSharedAssetId);
		meshDrawMessageList.emplace_back(MeshDrawMessage
			{
				.VertexBuffer = memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[meshAsset.MeshVertexType]).MemoryPoolBufferData().Buffer(),
				.VertexExtBuffer = meshAsset.VertexExtPropertiesBufferId == UINT32_MAX ? nullptr : memoryPoolSystem.FindMemoryPool(meshAsset.VertexExtPropertiesBufferId).MemoryPoolBufferData().Buffer(),
				.IndexBuffer = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).MemoryPoolBufferData().Buffer(),
				.InstanceBuffer = nullptr,
				.MeshAssetId = mesh.MeshSharedAssetId,
				.VertexBufferBinding = 0,
				.MeshPropertiesIndex = mesh.MeshPropertiesIndex,
				.SizeOfVertex = meshAsset.SizeofVertex,
				.VertexCount = meshAsset.VertexCount,
				.IndexCount = meshAsset.IndexCount,
				.InstanceCount = 1,
				.VertexOffset = mesh.VertexMemoryPoolIndex,
				.IndiceOffset = 0,
				.InstanceOffset = 0
			});
	}
	return meshDrawMessageList;
}

const Vector<MeshDrawMessage> MeshSystem::DrawMesh(MeshTypeEnum meshType, bool alphaPass)
{
	Vector<MeshDrawMessage> meshDrawMessageList;
	const Vector<Mesh>& meshList = meshSystem.FindMeshByMeshType(meshType);
	for (auto& mesh : meshList)
	{
		if (alphaPass)
		{
			if (mesh.MaterialId == VkGuid()) continue;
			const Material material = materialSystem.FindMaterial(mesh.MaterialId);
			if ((material.FeatureMask & kMaterialFeature_UsingAlpha) != alphaPass) continue;
		}

		const MeshAssetData& meshAsset = meshSystem.FindMeshAssetData(mesh.MeshSharedAssetId);
		meshDrawMessageList.emplace_back(MeshDrawMessage
			{
				.VertexBuffer = memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[meshAsset.MeshVertexType]).MemoryPoolBufferData().Buffer(),
				.VertexExtBuffer = meshAsset.VertexExtPropertiesBufferId == UINT32_MAX ? nullptr : memoryPoolSystem.FindMemoryPool(meshAsset.VertexExtPropertiesBufferId).MemoryPoolBufferData().Buffer(),
				.IndexBuffer = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).MemoryPoolBufferData().Buffer(),
				.InstanceBuffer = nullptr,
				.MeshAssetId = mesh.MeshSharedAssetId,
				.VertexBufferBinding = 0,
				.MeshPropertiesIndex = mesh.MeshPropertiesIndex,
				.SizeOfVertex = meshAsset.SizeofVertex,
				.VertexCount = meshAsset.VertexCount,
				.IndexCount = meshAsset.IndexCount,
				.InstanceCount = 1,
				.VertexOffset = mesh.VertexMemoryPoolIndex,
				.IndiceOffset = 0,
				.InstanceOffset = 0
			});
	}
	return meshDrawMessageList;
}

const Vector<MeshDrawMessage> MeshSystem::DrawInstancedMesh(uint32 instanceMeshId, uint32 instanceMemoryPoolId, bool alphaPass)
{
	//memoryPoolSystem.SortSpriteInstancePool();
	//const uint32 firstAlpha = memoryPoolSystem.FindFirstAlphaSpriteIndex();
	//const uint32 start = alphaPass ? firstAlpha : 0;
	//const uint32 count = alphaPass ? memoryPoolSystem.MemoryPoolSubBufferInfo(kSpriteInstanceBuffer).ActiveCount - firstAlpha : memoryPoolSystem.MemoryPoolSubBufferInfo(kSpriteInstanceBuffer).ActiveCount;

	const Mesh& spriteMesh = meshSystem.FindMesh(instanceMeshId);
	const MeshAssetData& meshAsset = meshSystem.FindMeshAssetData(spriteMesh.MeshSharedAssetId);
	const MemoryPool& instanceMemoryPool = memoryPoolSystem.FindMemoryPool(instanceMemoryPoolId);
	const VulkanBuffer& instanceBuffer = instanceMemoryPool.MemoryPoolBufferData();

	Vector<MeshDrawMessage> meshDrawMessageList;
	meshDrawMessageList.emplace_back(MeshDrawMessage
		{
			.VertexBuffer = instanceBuffer.Buffer(),
			.VertexExtBuffer = meshAsset.VertexExtPropertiesBufferId == UINT32_MAX ? nullptr : memoryPoolSystem.FindMemoryPool(meshAsset.VertexExtPropertiesBufferId).MemoryPoolBufferData().Buffer(),
			.IndexBuffer = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).MemoryPoolBufferData().Buffer(),
			.InstanceBuffer = nullptr,
			.MeshAssetId = spriteMesh.MeshSharedAssetId,
			.VertexBufferBinding = 0,
			.MeshPropertiesIndex = spriteMesh.MeshPropertiesIndex,
			.SizeOfVertex = meshAsset.SizeofVertex,
			.VertexCount = meshAsset.VertexCount,
			.IndexCount = meshAsset.IndexCount,
			.InstanceCount = instanceMemoryPool.ActiveCount(),
			.VertexOffset = 0,
			.IndiceOffset = 0,
			.InstanceOffset = instanceMemoryPool.MemoryPoolDataStartOffset(),
			.Drawlayer = 0,
		});
	return meshDrawMessageList;
}

MeshAssetData& MeshSystem::FindMeshAssetData(const uint64& meshAssetId)
{
	uint32 listId = MeshAssetLookup.find(meshAssetId)->second;
	return MeshAssetDataList[listId];
}

void* MeshSystem::GetVertexData(const uint& meshId, size_t& returnVertexCount)
{
	const Mesh& mesh = FindMesh(meshId);
	const MeshAssetData& meshAsset = FindMeshAssetData(mesh.MeshSharedAssetId);

	void* memoryPoolBasePtr = memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[meshAsset.MeshVertexType]).RawMemoryPoolData(returnVertexCount);
	return static_cast<byte*>(memoryPoolBasePtr) + mesh.VertexMemoryPoolIndex * meshAsset.SizeofVertex;
}

void* MeshSystem::GetVertexPropertiesData(const uint& meshId, size_t& returnVertexCount)
{
	const Mesh& mesh = FindMesh(meshId);
	const MeshAssetData& meshAsset = FindMeshAssetData(mesh.MeshSharedAssetId);
	
	void* memoryPoolBasePtr = memoryPoolSystem.FindMemoryPool(meshAsset.VertexExtPropertiesBufferId).RawMemoryPoolData(returnVertexCount);
	return static_cast<byte*>(memoryPoolBasePtr) + mesh.VertexMemoryPoolIndex * meshAsset.SizeofVertexProperties;
}

uint64 MeshSystem::HashAssetKey(std::string_view key)
{
	return XXH64(key.data(), key.size(), 0);
}

//void MeshSystem::UpdateGameObjectTransform(Transform2DComponent* transform)
//{
//
//}
//
//void MeshSystem::UpdateGameObjectTransform(Transform2DComponent* transform)
//{
//
//}
//
//void MeshSystem::UpdateModelTransform(Model* model, const mat4& parentMatrix)
//{
//	model->ModelTransformMatrix = glm::mat4(1.0f);
//	model->ModelTransformMatrix = glm::translate(model->ModelTransformMatrix, model->Position);
//	model->ModelTransformMatrix = glm::rotate(model->ModelTransformMatrix, glm::radians(model->Rotation.x), vec3(1.0f, 0.0f, 0.0f));
//	model->ModelTransformMatrix = glm::rotate(model->ModelTransformMatrix, glm::radians(model->Rotation.y), vec3(0.0f, 1.0f, 0.0f));
//	model->ModelTransformMatrix = glm::rotate(model->ModelTransformMatrix, glm::radians(model->Rotation.z), vec3(0.0f, 0.0f, 1.0f));
//	model->ModelTransformMatrix = glm::scale(model->ModelTransformMatrix, model->Scale);
//	
//	mat4 globalTransform = parentMatrix * model->ModelTransformMatrix;
//	UpdateNodeTransform(&NodeList[model->RootNodeId], globalTransform);
//}
//
//void MeshSystem::UpdateNodeTransform(Node* node, const mat4& parentMatrix) 
//{
//	node->NodeMatrix = glm::translate(glm::mat4(1.0f), node->Position);
//	node->NodeMatrix = glm::rotate(node->NodeMatrix, glm::radians(node->Rotation.x), vec3(1.0f, 0.0f, 0.0f));
//	node->NodeMatrix = glm::rotate(node->NodeMatrix, glm::radians(node->Rotation.y), vec3(0.0f, 1.0f, 0.0f));
//	node->NodeMatrix = glm::rotate(node->NodeMatrix, glm::radians(node->Rotation.z), vec3(0.0f, 0.0f, 1.0f));
//	node->NodeMatrix = glm::scale(node->NodeMatrix, node->Scale);
//
//	mat4 globalTransform = parentMatrix * node->NodeMatrix;
//	for (auto& child : node->ChildNodeList) 
//	{
//		UpdateNodeTransform(&NodeList[child], globalTransform);
//	}
//}
