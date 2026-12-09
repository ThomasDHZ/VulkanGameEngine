#include "MeshSystem.h"
#include "BufferSystem.h"
#include "MaterialSystem.h"
#include "RenderSystem.h"
#include "EngineConfigSystem.h"
#include "GameObjectSystem.h"
#include "SpriteSystem.h"
#include "LevelSystem.h"

MeshSystem& meshSystem = MeshSystem::Get();

void MeshSystem::StartUp()
{
	MeshVertexBufferLookup[kVertexLayout_Vertex2D]			   = memoryPoolSystem.AddMemoryPool(sizeof(Vertex2d),			  Vertex2dCapacity, true);
	MeshVertexBufferLookup[kVertexLayout_SpriteInstanceVertex] = memoryPoolSystem.AddMemoryPool(sizeof(SpriteInstance),		  SpriteInstanceCapacity, true);
	MeshVertexBufferLookup[kVertexLayout_SkyBoxVertex]		   = memoryPoolSystem.AddMemoryPool(sizeof(SkyboxVertex),		  SkyboxCapacity, true);
	MeshVertexBufferLookup[kVertexLayout_Line2DVertex]		   = memoryPoolSystem.AddMemoryPool(sizeof(LineVertex2d),		  Line2dCapacity, true);
	MeshVertexBufferLookup[kVertexLayout_Line3DVertex]		   = memoryPoolSystem.AddMemoryPool(sizeof(LineVertex3d),		  Line3dCapacity, true);
	MeshVertexBufferLookup[kVertexLayout_PointVertex]		   = memoryPoolSystem.AddMemoryPool(sizeof(PointVertex),		  PointVertexCapacity, true);
	IndexBufferMemoryPoolId									   = memoryPoolSystem.AddMemoryPool(sizeof(uint32),				  IndexCapacity, true);
	//MeshPropertiesBufferLookup[kMeshPropertiesDefault]		   = memoryPoolSystem.AddMemoryPool(sizeof(MeshPropertiesStruct), Vertex2dCapacity, sizeof(GpuMemoryPoolHeader), true);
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
				.VertexCount = (uint32)vertexData.VertexCount,
				.SizeofVertex = vertexData.SizeOfVertex,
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
			.SharedAssetId = meshHash,
			.VertexMemoryPoolIndex = memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[vertexData.VertexLayoutType]).AllocateObjectBlock(vertexData.VertexData, vertexData.SizeOfVertex, (uint32)vertexData.VertexCount),
			.IndiceMemoryPoolIndex = UINT32_MAX,
			.MeshPropertiesIndex = static_cast<uint32>(meshPropertiesIndex),
			.Position = vec3(0.0f),
			.Rotation = vec3(0.0f),
			.Scale = vec3(1.0f),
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
				.IndexBufferId = bufferSystem.CreateVulkanBuffer<uint32>(indexList, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true),
				.VertexCount = (uint32)vertexData.VertexCount,
				.IndexCount = static_cast<uint>(indexList.size()),
				.SizeofVertex = vertexData.SizeOfVertex,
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
			.SharedAssetId = meshHash,
			.VertexMemoryPoolIndex = memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[vertexData.VertexLayoutType]).AllocateObjectBlock(vertexData.VertexData, vertexData.SizeOfVertex, (uint32)vertexData.VertexCount),
			.IndiceMemoryPoolIndex = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).AllocateObjectBlock(indexList.data(), sizeof(uint32), indexList.size()),
			.MeshPropertiesIndex = static_cast<uint32>(objectIndex),
			.Position = vec3(0.0f),
			.Rotation = vec3(0.0f),
			.Scale = vec3(1.0f),
			.MaterialId = materialId,
			.MeshLayer = meshLayer
		});
	if (MeshList.back().VertexMemoryPoolIndex == 7168)
	{
		void* ptr = memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[vertexData.VertexLayoutType]).m_mappedMemoryPoolBufferPtr;
		float* f = static_cast<float*>(ptr) + (7168 * (vertexData.SizeOfVertex / 4));
		int a = 234;
	}

	uint32 start = MeshList.back().IndiceMemoryPoolIndex;
	// immediately read back
	uint32* p = static_cast<uint32*>(memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).m_mappedMemoryPoolBufferPtr)
		+ memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).SizeOfHeader() / 4   // if any header
		+ start;
	for (int i = 0; i < 8; ++i)
		printf("%u ", p[i]);   // should print 0 1 2 3 … or whatever is in indexList
	printf("\n");

	printf("Allocated index block at %u  (count %zu)\n",
		MeshList.back().IndiceMemoryPoolIndex,
		indexList.size());

	const MeshAssetData& meshAsset = meshSystem.FindMeshAssetData(MeshList.back().SharedAssetId);
	printf("Drawing mesh %u  IndiceMemoryPoolIndex=%u  IndexCount=%u\n",
		MeshList.back().MeshId,
		MeshList.back().IndiceMemoryPoolIndex,
		meshAsset.IndexCount);

	VkBuffer poolBuffer = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId)
		.MemoryPoolBufferData().Buffer();
	printf("Index pool VkBuffer = %p\n", (void*)poolBuffer);
	return meshId;
}

uint MeshSystem::CreateSpriteMesh()
{

	Vector<Vertex2d> spriteVertexList =
	{
		Vertex2d(vec2(0.0f, 1.0f), vec2(0.0f, 0.0f)),
		Vertex2d(vec2(1.0f, 1.0f), vec2(1.0f, 0.0f)),
		Vertex2d(vec2(1.0f, 0.0f), vec2(1.0f, 1.0f)),
		Vertex2d(vec2(0.0f, 0.0f), vec2(0.0f, 1.0f))
	};

	Vector<uint32> spriteIndexList =
	{
		0, 3, 1,
		1, 3, 2
	};

	VertexLayout vertexData =
	{
		.VertexLayoutType = kVertexLayout_SpriteInstanceVertex,
		.VertexCount = spriteVertexList.size(),
		.SizeOfVertex = sizeof(Vertex2d),
		.VertexData = spriteVertexList.data(),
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
		.VertexLayoutType = kVertexLayout_Line2DVertex,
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
		.VertexLayoutType = kVertexLayout_Line2DVertex,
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
		.VertexLayoutType = kVertexLayout_Line2DVertex,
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
		.VertexLayoutType = kVertexLayout_Line2DVertex,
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
		.VertexLayoutType = kVertexLayout_Line3DVertex,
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
		.VertexLayoutType = kVertexLayout_Line3DVertex,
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
			.VertexLayoutType = kVertexLayout_Line3DVertex,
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
		.VertexLayoutType = kVertexLayout_Line3DVertex,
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
		if (mesh.MeshId == UINT32_MAX) continue;
		if (!mesh.IsTransformDirty && !mesh.IsMaterialDirty) continue;

		bool changed = false;
		MeshPropertiesStruct& properties = memoryPoolSystem.FindMemoryPool(MeshMemoryPoolId).UpdateMemoryPoolObject<MeshPropertiesStruct>(mesh.MeshPropertiesIndex);
		if (mesh.IsTransformDirty)
		{
			glm::mat4 model(1.0f);
			model = glm::translate(model, mesh.Position);
			model = glm::rotate(model, glm::radians(mesh.Rotation.x), glm::vec3(1, 0, 0));
			model = glm::rotate(model, glm::radians(mesh.Rotation.y), glm::vec3(0, 1, 0));
			model = glm::rotate(model, glm::radians(mesh.Rotation.z), glm::vec3(0, 0, 1));
			model = glm::scale(model, mesh.Scale);

			properties.MeshTransform = model;
			mesh.IsTransformDirty = false;
		}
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
		if (sharedAssetId == mesh.SharedAssetId)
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
		const MeshAssetData& meshAsset = FindMeshAssetData(mesh.SharedAssetId);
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

		const MeshAssetData& meshAsset = meshSystem.FindMeshAssetData(mesh.SharedAssetId);
		meshDrawMessageList.emplace_back(MeshDrawMessage
			{
				.MeshId = mesh.MeshId,
				.VertexCount = meshAsset.VertexCount,
				.IndexCount = meshAsset.IndexCount,
				.InstanceCount = 1,
				.MeshPropertiesIndex = mesh.MeshPropertiesIndex,
				.SizeofVertex = meshAsset.SizeofVertex,
				.FirstIndex = 0,
				.StartInstanceIndex = 0,
				.VertexOffset = 0,
				.IndiceOffset = 0,
				.VertexBuffer = memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[meshAsset.MeshVertexType]).MemoryPoolBufferData().Buffer(),
				.IndexBuffer = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).MemoryPoolBufferData().Buffer(),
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

		const MeshAssetData& meshAsset = meshSystem.FindMeshAssetData(mesh.SharedAssetId);
		meshDrawMessageList.emplace_back(MeshDrawMessage
			{
				.MeshId = mesh.MeshId,
				.VertexCount = meshAsset.VertexCount,
				.IndexCount = meshAsset.IndexCount,
				.InstanceCount = 1,
				.MeshPropertiesIndex = mesh.MeshPropertiesIndex,
				.SizeofVertex = meshAsset.SizeofVertex,
				.FirstIndex = 0,
				.StartInstanceIndex = 0,
				.VertexOffset = 0,
				.IndiceOffset = 0,
				.VertexBuffer = memoryPoolSystem.FindMemoryPool(MeshVertexBufferLookup[meshAsset.MeshVertexType]).MemoryPoolBufferData().Buffer(),
					.IndexBuffer = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).MemoryPoolBufferData().Buffer(),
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
	const MeshAssetData& meshAsset = meshSystem.FindMeshAssetData(spriteMesh.SharedAssetId);
	const MemoryPool& instanceMemoryPool = memoryPoolSystem.FindMemoryPool(instanceMemoryPoolId);
	const VulkanBuffer& instanceBuffer = instanceMemoryPool.MemoryPoolBufferData();

	Vector<MeshDrawMessage> meshDrawMessageList;
	meshDrawMessageList.emplace_back(MeshDrawMessage
		{
			.MeshId = spriteMesh.MeshId,
			.Drawlayer = 0,
			.VertexBufferBinding = 0,
			.VertexCount = meshAsset.VertexCount,
			.IndexCount = meshAsset.IndexCount,
			.InstanceCount = instanceMemoryPool.ActiveCount(),
			.MeshPropertiesIndex = spriteMesh.MeshPropertiesIndex,
			.SizeofVertex = meshAsset.SizeofVertex,
			.FirstIndex = 0,
			.StartInstanceIndex = 0,
			.VertexOffset = 0,
			.IndiceOffset = 0,
			.InstanceOffset = instanceMemoryPool.MemoryPoolDataStartOffset(),
			.VertexBuffer = instanceBuffer.Buffer(),
			.IndexBuffer = memoryPoolSystem.FindMemoryPool(IndexBufferMemoryPoolId).MemoryPoolBufferData().Buffer(),
		});
	return meshDrawMessageList;
}

MeshAssetData& MeshSystem::FindMeshAssetData(const uint64& meshAssetId)
{
	uint32 listId = MeshAssetLookup.find(meshAssetId)->second;
	return MeshAssetDataList[listId];
}

uint64 MeshSystem::HashAssetKey(std::string_view key)
{
	return XXH64(key.data(), key.size(), 0);
}
