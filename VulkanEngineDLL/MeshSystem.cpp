#include "MeshSystem.h"
#include "BufferSystem.h"
#include "MaterialSystem.h"
#include "RenderSystem.h"
#include "EngineConfigSystem.h"
#include "GameObjectSystem.h"
#include "SpriteSystem.h"
#include "LevelSystem.h"

MeshSystem& meshSystem = MeshSystem::Get();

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
				.VertexBufferId = bufferSystem.CreateStaticBuffer(vertexData.VertexData, vertexData.VertexDataSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT),
			});
		MeshAssetLookup[meshHash] = MeshAssetDataList.size() - 1;
	}

	uint32 objectIndex = memoryPoolSystem.MemoryPoolMap[MeshMemoryPoolId].AllocateObject();
	MeshPropertiesStruct& properties = memoryPoolSystem.MemoryPoolMap[MeshMemoryPoolId].UpdateMemoryPoolObject<MeshPropertiesStruct>(objectIndex);
	properties.MaterialIndex = UINT32_MAX;
	properties.MeshTransform = mat4(1.0f);

	MeshList.emplace_back(Mesh
		{
			.MeshId = meshId,
			.SharedAssetId = meshHash,
			.ObjectDataIndex = static_cast<uint32>(objectIndex),
			.MeshDrawFlags = meshDrawFlags,
			.Type = meshType,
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
				.VertexBufferId = bufferSystem.CreateStaticBuffer(vertexData.VertexData, vertexData.VertexDataSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT),
				.IndexBufferId = bufferSystem.CreateVulkanBuffer<uint32>(indexList, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true),
				.IndexCount = static_cast<uint>(indexList.size()),
			});
		MeshAssetLookup[meshHash] = MeshAssetDataList.size() - 1;
	}

	uint32 objectIndex = memoryPoolSystem.MemoryPoolMap[MeshMemoryPoolId].AllocateObject();
	MeshPropertiesStruct& properties = memoryPoolSystem.MemoryPoolMap[MeshMemoryPoolId].UpdateMemoryPoolObject<MeshPropertiesStruct>(objectIndex);
	properties.MaterialIndex = UINT32_MAX;
	properties.MeshLayerIndex = meshLayer;
	properties.MeshTransform = mat4(1.0f);

	MeshList.emplace_back(Mesh
		{
			.MeshId = meshId,
			.SharedAssetId = meshHash,
			.ObjectDataIndex = static_cast<uint32>(objectIndex),
			.MeshDrawFlags = meshDrawFlags,
			.Type = meshType,
			.Position = vec3(0.0f),
			.Rotation = vec3(0.0f),
			.Scale = vec3(1.0f),
			.MaterialId = materialId,
			.MeshLayer = meshLayer
		});
	return meshId;
}

uint MeshSystem::CreateSpriteMesh()
{

	Vector<Vertex2DLayout> spriteVertexList =
	{
		Vertex2DLayout(vec2(0.0f, 1.0f), vec2(0.0f, 0.0f)),
		Vertex2DLayout(vec2(1.0f, 1.0f), vec2(1.0f, 0.0f)),
		Vertex2DLayout(vec2(1.0f, 0.0f), vec2(1.0f, 1.0f)),
		Vertex2DLayout(vec2(0.0f, 0.0f), vec2(0.0f, 1.0f))
	};

	Vector<uint32> spriteIndexList =
	{
		0, 3, 1,
		1, 3, 2
	};

	VertexLayout vertexData =
	{
		.VertexDataSize = sizeof(Vertex2DLayout) * spriteVertexList.size(),
		.VertexData = spriteVertexList.data(),
	};

	return meshSystem.CreateMesh("__SpriteMesh__", kMesh_InstanceMesh, vertexData, spriteIndexList, 0, DrawFlagBits::kDrawFlag_DrawInstance);
}

uint MeshSystem::CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec3& color)
{
	Vector<LineVertex2DLayout> lineVertexList =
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
		.VertexDataSize = sizeof(LineVertex2DLayout) * lineVertexList.size(),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh2D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec4& color)
{
	Vector<LineVertex2DLayout> lineVertexList =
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
		.VertexDataSize = sizeof(LineVertex2DLayout) * lineVertexList.size(),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh2D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec3& startColor, const vec3& endColor)
{
	Vector<LineVertex2DLayout> lineVertexList =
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
		.VertexDataSize = sizeof(LineVertex2DLayout) * lineVertexList.size(),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh2D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh2D(const vec2& startPoint, const vec2& endPoint, const vec4& startColor, const vec4& endColor)
{
	Vector<LineVertex2DLayout> lineVertexList =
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
		.VertexDataSize = sizeof(LineVertex2DLayout) * lineVertexList.size(),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh2D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec3& color)
{
	Vector<LineVertex3DLayout> lineVertexList =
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
		.VertexDataSize = sizeof(LineVertex3DLayout) * lineVertexList.size(),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh3D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec4& color)
{
	Vector<LineVertex3DLayout> lineVertexList =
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
		.VertexDataSize = sizeof(LineVertex3DLayout) * lineVertexList.size(),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh3D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec3& startColor, const vec3& endColor)
{
	Vector<LineVertex3DLayout> lineVertexList =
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
		.VertexDataSize = sizeof(LineVertex3DLayout) * lineVertexList.size(),
		.VertexData = lineVertexList.data(),
	};

	return CreateMesh("__LineMesh3D__", kMesh_StaticMesh, vertexData, lineIndexList, 0, DrawFlagBits::kDrawFlag_DrawLine);
}

uint MeshSystem::CreateLineMesh3D(const vec3& startPoint, const vec3& endPoint, const vec4& startColor, const vec4& endColor)
{
	Vector<LineVertex3DLayout> lineVertexList =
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
		.VertexDataSize = sizeof(LineVertex3DLayout) * lineVertexList.size(),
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
		MeshPropertiesStruct& properties = memoryPoolSystem.MemoryPoolMap[MeshMemoryPoolId].UpdateMemoryPoolObject<MeshPropertiesStruct>(mesh.ObjectDataIndex);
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
	memoryPoolSystem.MemoryPoolMap[meshSystem.MeshMemoryPoolId].UpdateMemoryPool(memoryPoolSystem.descripterPool);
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
		if (mesh.Type == meshType && mesh.MeshId != UINT32_MAX)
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
				.MeshObjectIndex = mesh.ObjectDataIndex,
				.FirstIndex = 0,
				.StartInstanceIndex = 0,
				.VertexOffset = 0,
				.VertexBuffer = bufferSystem.FindVulkanBuffer(meshAsset.VertexBufferId).Buffer(),
				.IndexBuffer = bufferSystem.FindVulkanBuffer(meshAsset.IndexBufferId).Buffer(),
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
				.MeshObjectIndex = mesh.ObjectDataIndex,
				.FirstIndex = 0,
				.StartInstanceIndex = 0,
				.VertexOffset = 0,
				.VertexBuffer = bufferSystem.FindVulkanBuffer(meshAsset.VertexBufferId).Buffer(),
				.IndexBuffer = bufferSystem.FindVulkanBuffer(meshAsset.IndexBufferId).Buffer(),
			});
	}
	return meshDrawMessageList;
}

const Vector<MeshDrawMessage> MeshSystem::DrawInstancedMesh(uint32 instanceMeshId, bool alphaPass)
{
	//memoryPoolSystem.SortSpriteInstancePool();
	//const uint32 firstAlpha = memoryPoolSystem.FindFirstAlphaSpriteIndex();
	//const uint32 start = alphaPass ? firstAlpha : 0;
	//const uint32 count = alphaPass ? memoryPoolSystem.MemoryPoolSubBufferInfo(kSpriteInstanceBuffer).ActiveCount - firstAlpha : memoryPoolSystem.MemoryPoolSubBufferInfo(kSpriteInstanceBuffer).ActiveCount;

	const Mesh& spriteMesh = meshSystem.FindMesh(instanceMeshId);
	const MeshAssetData& meshAsset = meshSystem.FindMeshAssetData(spriteMesh.SharedAssetId);
	const VulkanBuffer& instanceBuffer = spriteSystem.SpriteInstanceMemoryPool.MemoryPoolBufferData();

	Vector<MeshDrawMessage> meshDrawMessageList;
	meshDrawMessageList.emplace_back(MeshDrawMessage
		{
			.MeshId = spriteMesh.MeshId,
			.Drawlayer = 0,
			.VertexBufferBinding = 0,
			.VertexCount = meshAsset.VertexCount,
			.IndexCount = meshAsset.IndexCount,
			.InstanceCount = spriteSystem.SpriteInstanceMemoryPool.ActiveCount(),
			.MeshObjectIndex = spriteMesh.ObjectDataIndex,
			.FirstIndex = 0,
			.StartInstanceIndex = 0,
			.VertexOffset = spriteSystem.SpriteInstanceMemoryPool.MemoryPoolDataStartOffset(),
			.InstanceOffset = spriteSystem.SpriteInstanceMemoryPool.MemoryPoolDataStartOffset(),
			.VertexBuffer = instanceBuffer.Buffer(),
			.IndexBuffer = bufferSystem.FindVulkanBuffer(meshAsset.IndexBufferId).Buffer(),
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