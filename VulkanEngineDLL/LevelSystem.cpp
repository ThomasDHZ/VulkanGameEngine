#include "LevelSystem.h"
#include "EngineConfigSystem.h"
#include "GameObjectSystem.h"
#include "MeshSystem.h"
#include "RenderSystem.h"
#include "CameraSystem.h"
#include "LightSystem.h"
#include "PushConstantRegistry.h"
#include "Camera.h"
#include <algorithm>
#include "InputSystem.h"
#include "GameObjectComponentRegistry.h"
#include "CustomDrawCommandRegistry.h"
#include "GltfLoaderSystem.h"

LevelSystem& levelSystem = LevelSystem::Get();

void LevelSystem::LoadLevel(const char* levelPath)
{
    cameraSystem.CreateCamera(CameraTypeEnum::kPixelPerfectOrthographicCam, vec2((float)vulkan.RenderPassResolution().x, (float)vulkan.RenderPassResolution().y), vec2(0.0f, 0.0f));
    PerspectiveCamera = std::make_shared<Camera>(Camera_PerspectiveCamera(vec2((float)vulkan.RenderPassResolution().x, (float)vulkan.RenderPassResolution().y), vec3(0.0f, 0.0f, 0.0f)));

    nlohmann::json json = fileSystem.LoadJsonFile(levelPath);
    
    gltfLoaderSystem.LoadModel("Models//TestAnimModel//model.glb");

    LoadSkyBox(json["SkyBox"]);
    LoadMaterials(json["Materials"]);
    LoadSpriteVram(json["SpriteVram"]);
    LoadGameObjectBehaviors(json["GameObjectBehaviors"]);
    LoadGameObjects(json["GameObjectList"]);
    VkGuid tileSetId = LoadTileSetVram(json["TileSetVRAM"]);
    meshSystem.CreateSpriteMesh();

    LoadSkyBoxMesh();
    LoadLevelLayout(json["LoadLevelLayout"].get<String>().c_str());
    LoadLevelMesh(tileSetId);

    std::optional<MemoryPoolLoader> memoryPool = memoryPoolSystem.GetMemoryPoolInfo();
    iblRenderSystem.StartUp("TextureLoader/HDRITexture.json");
    for (auto& renderPass : json["MainRenderPassList"])
    {
        RenderPassDrawList.emplace_back(renderSystem.LoadRenderPass(renderPass, memoryPool));
    }
  //  LevelEditorRenderPass(levelPath);
    SceneDataBuffer& sceneDataBuffer = memoryPoolSystem.UpdateSceneDataBuffer();
    sceneDataBuffer.EnvironmentMapIndex = 0;

    std::string temp;
    json["PresentingAttachmentTextureId"].get_to(temp);
    PresentingAttachmentTextureId = VkGuid(temp.c_str());
}

void LevelSystem::LoadSkyBox(nlohmann::json& json)
{
    auto a = json.dump();
    textureSystem.LoadTexture(json);
}

void LevelSystem::LoadMaterials(nlohmann::json& json)
{
    for (auto& material : json)
    {
        materialSystem.LoadMaterial(material.get<String>());
    }
}

void LevelSystem::LoadSpriteVram(nlohmann::json& json)
{
    for (auto& spriteVRAM : json)
    {
        spriteSystem.LoadSpriteVRAM(spriteVRAM);
    }
}

VkGuid LevelSystem::LoadTileSetVram(nlohmann::json& json)
{
    return LoadTileSetVRAM(json.get<String>().c_str());
}

void LevelSystem::LoadGameObjectBehaviors(nlohmann::json& json)
{
    Vector<String> gameObjectTempleteList;
    for (size_t x = 0; x < json.size(); x++)
    {
        gameObjectTempleteList.emplace_back(json[x]);
    }
    gameObjectSystem.LoadGameObjectTemplete(gameObjectTempleteList);
}

void LevelSystem::LoadGameObjects(nlohmann::json& json)
{
    for (auto& gameObject : json)
    {
        gameObjectSystem.CreateGameObject(gameObject, std::nullopt);
    }
}

void LevelSystem::LoadPrefabObject(nlohmann::json& json)
{
}

void LevelSystem::LevelEditorRenderPass(const char* levelPath)
{
    nlohmann::json json = fileSystem.LoadJsonFile(levelPath);
    std::optional<MemoryPoolLoader> memoryPool = memoryPoolSystem.GetMemoryPoolInfo();
    for (auto& renderPass : json["LevelEditorRenderPass"])
    {
        RenderPassDrawList.emplace_back(renderSystem.LoadRenderPass(renderPass, memoryPool));
    }
}

void LevelSystem::Update(const float& deltaTime)
{
    Camera_UpdateOrthographicPixelPerfect(cameraSystem.CameraList[cameraSystem.ActiveCameraIndex]);
    Camera_PerspectiveUpdate(*PerspectiveCamera);

    const Camera& ortho = cameraSystem.CameraList[cameraSystem.ActiveCameraIndex];
    Camera& persp = *PerspectiveCamera;

    vec3 lookAt = ortho.Position + vec3(ortho.Width * 0.5f, ortho.Height * 0.5f, 0.0f);
    float eyeDist = ortho.Height; 

    vec3 eye = lookAt + vec3(0.0f, 0.0f, eyeDist); 
    float fovY = 2.0f * atan((ortho.Height * 0.5f) / eyeDist);

    persp.Position = eye;
    persp.Front = normalize(lookAt - eye);
    persp.ViewMatrix = glm::lookAt(eye, lookAt, vec3(0.0f, 1.0f, 0.0f));
    persp.ProjectionMatrix = glm::perspective(fovY, ortho.Width / ortho.Height, 0.1f, 10000.0f);
    persp.ProjectionMatrix[1][1] *= -1.0f;

    SceneDataBuffer& sceneDataBuffer = memoryPoolSystem.UpdateSceneDataBuffer();
    sceneDataBuffer.OrthoProjection = ortho.ProjectionMatrix;
    sceneDataBuffer.OrthoView = ortho.ViewMatrix;
    sceneDataBuffer.PerspectiveCameraPosition = eye;
    sceneDataBuffer.PerspectiveViewDirection = persp.Front;
    sceneDataBuffer.InversePerspectiveView = glm::inverse(persp.ViewMatrix);
    sceneDataBuffer.InversePerspectiveProjection = glm::inverse(persp.ProjectionMatrix);
    sceneDataBuffer.InverseOrthoProjection = glm::inverse(ortho.ProjectionMatrix);
    sceneDataBuffer.InverseOrthoView = glm::inverse(ortho.ViewMatrix);
    sceneDataBuffer.PerspectiveViewDirection = vec3(0.0f, 0.0f, -1.0f);
    sceneDataBuffer.InvertResolution = vec2(1.0f / (float)vulkan.RenderPassResolution().x, 1.0f / (float)vulkan.RenderPassResolution().y);
    sceneDataBuffer.PointLightViewIndex = 0;
    sceneDataBuffer.PointLightShadowMapCellSize = 64.0f;
}

int LevelSystem::FindLevelLayer(uint meshId)
{
    auto it = std::find_if(LevelLayerList.begin(), LevelLayerList.end(), [meshId](const LevelLayer& levelLayer) 
        {
            return levelLayer.MeshId == meshId;
        });
    if (it != LevelLayerList.end())  return it->LevelLayerIndex;
    else return 0;
}

Vector<RenderPassNode> LevelSystem::CreateDrawCommands(VkCommandBuffer& commandBuffer, uint32 instanceMemoryPoolId, const float& deltaTime)
{
    Vector<RenderPassNode> renderPassNodeList;
    if (UseIblLighting) renderPassNodeList = iblRenderSystem.CreateDrawCommands(commandBuffer, deltaTime);
    for (auto& renderPassGuid : RenderPassDrawList)
    {
        const VulkanRenderPass& renderPass = renderSystem.FindRenderPass(renderPassGuid);

        uint32 maxMipLevelCount = 1;
        Vector<Vector<VulkanDrawMessage>> vulkanDrawMessageList;
        for (auto& renderPassList : renderPass.SubPassList())
        {
            Vector<VulkanDrawMessage> vulkanSubPassMessageList;
            for (auto& subPass : renderPassList)
            {
                for (auto& inputTexture : subPass.InputTextureList)
                {
                    const Texture& texture = renderSystem.FindRenderPassAttachment(inputTexture);
                    if (maxMipLevelCount < texture.texture.MipMapLevels()) maxMipLevelCount = texture.texture.MipMapLevels() - 1;
                }

                Vector<MeshDrawMessage> meshList;
            //    if (UseIblLighting && renderPass.RenderAsCubemap())             meshList = meshSystem.DrawMesh("__SkyBoxMesh__", false);
                if (subPass.MeshType == MeshTypeEnum::kMesh_StaticMesh)    meshList = meshSystem.DrawMesh(subPass.MeshType, subPass.AlphaRenderPass);
                else if (subPass.MeshType == MeshTypeEnum::kMesh_InstanceMesh)  meshList = meshSystem.DrawInstancedMesh(spriteSystem.SpriteMeshId, instanceMemoryPoolId, subPass.AlphaRenderPass);

                VulkanPipelinePackage pipelinePackage = renderSystem.FindPipelinePackage(subPass.PipelinePackageId);
                const VulkanPipeline& pipeline = renderSystem.FindRenderPipeline(pipelinePackage.PipelineMap[PipelineTypeEnum::DefaultPipeline]);
                vulkanSubPassMessageList.emplace_back(VulkanDrawMessage
                    {
                        .RenderPassGuid = renderPassGuid,
                        .PipelinePackageGuid = subPass.PipelinePackageId,
                        .PrimitiveTopology = pipeline.PrimitiveTopology(),
                        .PushConstant = subPass.ShaderPushConstant,
                        .PushConstantUpdateRules = subPass.PushConstantUpdates,
                        .DrawMeshList = meshList,
                        .RenderPassInputs = subPass.InputTextureList,
                        .RenderPassOutputs = subPass.OutputTextureList,
                        .CustomDrawCommand = subPass.CustomDrawCommand,
                        .CustomDrawCommandContext = subPass.CustomDrawCommandContext,
                        .OffScreenRenderPass = subPass.OffScreenRenderPass,
                        .UseCustomDrawCommand = subPass.UseCustomDrawCommand,
                    });
            }
            vulkanDrawMessageList.emplace_back(vulkanSubPassMessageList);
        }
        renderPassNodeList.emplace_back(RenderPassNode
            {
               .RenderPassGuid = renderPassGuid,
               .SubPassDrawMessage = vulkanDrawMessageList,
               .MipCount = maxMipLevelCount
            });

    }
    return renderPassNodeList;
}

LevelLayer LevelSystem::LoadLevelInfo(VkGuid& levelId, const LevelTileSet& tileSet, uint* tileIdMap, size_t tileIdMapCount, ivec2& levelBounds, int levelLayerIndex)
{
    Vector<Tile> tileMap;
    Vector<uint32> indexList;
    Vector<Vertex2d> vertexList;
    Vector<Tile> tileSetList = Vector<Tile>(tileSet.LevelTileListPtr, tileSet.LevelTileListPtr + tileSet.LevelTileCount);
    Vector<uint> tileIdMapList = Vector<uint>(tileIdMap, tileIdMap + tileIdMapCount);

    for (uint x = 0; x < levelBounds.x; x++)
    {
        for (uint y = 0; y < levelBounds.y; y++)
        {
            const uint& tileId = tileIdMapList[(y * levelBounds.x) + x];
            if (tileId == 0) continue;

            const Tile& tile = tileSetList[tileId];
            const float LeftSideUV = tile.TileUVOffset.x;
            const float RightSideUV = tile.TileUVOffset.x + tileSet.TileUVSize.x;
            const float TopSideUV = tile.TileUVOffset.y;
            const float BottomSideUV = tile.TileUVOffset.y + tileSet.TileUVSize.y;

            const uint VertexCount = vertexList.size();
            const vec2 TilePixelSize = tileSet.TilePixelSize * tileSet.TileScale;
            const Vertex2d BottomLeftVertex =  { {  x * TilePixelSize.x,                     y * TilePixelSize.y },                    { LeftSideUV, BottomSideUV } };
            const Vertex2d BottomRightVertex = { { (x * TilePixelSize.x) + TilePixelSize.x,  y * TilePixelSize.y },                    { RightSideUV, BottomSideUV } };
            const Vertex2d TopRightVertex =    { { (x * TilePixelSize.x) + TilePixelSize.x, (y * TilePixelSize.y) + TilePixelSize.y }, { RightSideUV, TopSideUV } };
            const Vertex2d TopLeftVertex =     { {  x * TilePixelSize.x,                    (y * TilePixelSize.y) + TilePixelSize.y }, { LeftSideUV, TopSideUV } };

            vertexList.emplace_back(BottomLeftVertex);
            vertexList.emplace_back(BottomRightVertex);
            vertexList.emplace_back(TopRightVertex);
            vertexList.emplace_back(TopLeftVertex);

            indexList.emplace_back(VertexCount + 0);
            indexList.emplace_back(VertexCount + 1);
            indexList.emplace_back(VertexCount + 2);
            indexList.emplace_back(VertexCount + 0);
            indexList.emplace_back(VertexCount + 2);
            indexList.emplace_back(VertexCount + 3);

            tileMap.emplace_back(tile);
        }
    }

    return LevelLayer
    {
        .LevelId = levelId,
        .MaterialId = tileSet.MaterialId,
        .TileSetId = tileSet.TileSetId,
        .LevelLayerIndex = levelLayerIndex,
        .LevelBounds = levelBounds,
        .TileIdMap = tileIdMapList,
        .TileMap = tileMap,
        .VertexList = vertexList,
        .IndexList = indexList,
    };
}

VkGuid LevelSystem::LoadTileSetVRAM(const char* tileSetPath)
{
    if (!tileSetPath)
    {
        return VkGuid();
    }

    auto json = fileSystem.LoadJsonFile(tileSetPath);
    VkGuid tileSetId = VkGuid(json["TileSetId"].get<String>().c_str());
    VkGuid materialId = VkGuid(json["MaterialId"].get<String>().c_str());
    if (LevelTileSetMap.find(tileSetId) != LevelTileSetMap.end())
    {
        return tileSetId;
    }

    const Material& material = materialSystem.FindMaterial(materialId);
    const Texture& tileSetTexture = textureSystem.FindTexture(material.AlbedoTextureId);

    LevelTileSetMap[tileSetId] = LoadTileSetVRAM(tileSetPath, material, tileSetTexture);
    LoadTileSets(tileSetPath, LevelTileSetMap[tileSetId]);

    return tileSetId;
}

void LevelSystem::LoadLevelLayout(const char* levelLayoutPath)
{
    if (!levelLayoutPath)
    {
        return;
    }

    levelLayout = LoadLevelInfo(levelLayoutPath);

    Vector<Vector<uint>> levelLayerList;
    nlohmann::json json = fileSystem.LoadJsonFile(levelLayoutPath);
    for (int x = 0; x < json["LevelLayoutLayerList"].size(); x++)
    {
        Vector<uint> levelLayerMap;
        for (int y = 0; y < json["LevelLayoutLayerList"][x].size(); y++)
        {
            for (int z = 0; z < json["LevelLayoutLayerList"][x][y].size(); z++)
            {
                levelLayerMap.push_back(json["LevelLayoutLayerList"][x][y][z]);
            }
        }
        levelLayerList.push_back(levelLayerMap);
    }
    LevelTileMapList = levelLayerList;
}

void LevelSystem::LoadLevelMesh(VkGuid& tileSetId)
{
    for (size_t x = 0; x < LevelTileMapList.size(); x++)
    {
        const LevelTileSet& levelTileSet = LevelTileSetMap[tileSetId];
        LevelLayerList.emplace_back(LoadLevelInfo(levelLayout.LevelLayoutId, levelTileSet, LevelTileMapList[x].data(), LevelTileMapList[x].size(), levelLayout.LevelBounds, x));

        VertexLayout vertexData =
        {
            .VertexLayoutType = 1,
            .VertexCount = LevelLayerList[x].VertexList.size(),
            .SizeOfVertex = sizeof(Vertex2d),
            .VertexData = LevelLayerList[x].VertexList.data()
        };
        meshSystem.CreateMesh("__LevelMesh__" + std::to_string(x), MeshTypeEnum::kMesh_StaticMesh, vertexData, LevelLayerList[x].IndexList, x, DrawFlagBits::kDrawFlag_DrawMesh, LevelLayerList[x].MaterialId);
    }
}

void LevelSystem::LoadSkyBoxMesh()
{
    Vector<SkyboxVertex> skyBoxVertices =
    {
        {{-1.0f, -1.0f, -1.0f}},
        {{ 1.0f, -1.0f, -1.0f}},
        {{ 1.0f,  1.0f, -1.0f}},
        {{-1.0f,  1.0f, -1.0f}},
        {{-1.0f, -1.0f,  1.0f}},
        {{ 1.0f, -1.0f,  1.0f}},
        {{ 1.0f,  1.0f,  1.0f}},
        {{-1.0f,  1.0f,  1.0f}}
    };

    Vector<uint32> indexList =
    {
        0, 2, 1,   0, 3, 2,
        4, 5, 6,   4, 6, 7,
        4, 3, 0,   4, 7, 3,
        1, 6, 5,   1, 2, 6,
        0, 5, 4,   0, 1, 5,
        3, 6, 2,   3, 7, 6
    };

    VertexLayout vertexData =
    {
        .VertexLayoutType = 2,
        .VertexCount = skyBoxVertices.size(),
        .SizeOfVertex = sizeof(SkyboxVertex),
        .VertexData = skyBoxVertices.data()
    };

    meshSystem.CreateMesh("__SkyBoxMesh__", MeshTypeEnum::kMesh_StaticMesh, vertexData, indexList, 0, DrawFlagBits::kDrawFlag_DrawCubeMap, VkGuid());
}

LevelTileSet LevelSystem::LoadTileSetVRAM(const char* tileSetPath, const Material& material, const Texture& tileVramTexture)
{
    nlohmann::json json = fileSystem.LoadJsonFile(tileSetPath);

    LevelTileSet tileSet = LevelTileSet();
    tileSet.TileSetId = VkGuid(json["TileSetId"].get<String>().c_str());
    tileSet.MaterialId = material.MaterialGuid;
    tileSet.TilePixelSize = ivec2{ json["TilePixelSize"][0], json["TilePixelSize"][1] };
    tileSet.TileSetBounds = ivec2{ tileVramTexture.texture.m_textureSize.x / tileSet.TilePixelSize.x,  tileVramTexture.texture.m_textureSize.y / tileSet.TilePixelSize.y};
    tileSet.TileUVSize = vec2(1.0f / (float)tileSet.TileSetBounds.x, 1.0f / (float)tileSet.TileSetBounds.y);

    return tileSet;
}

void LevelSystem::LoadTileSets(const char* tileSetPath, LevelTileSet& tileSet)
{
    nlohmann::json json = fileSystem.LoadJsonFile(tileSetPath);

    Vector<Tile> tileList;
    for (int x = 0; x < json["TileList"].size(); x++)
    {
        Tile tile;
        tile.TileId = json["TileList"][x]["TileId"];
        tile.TileUVCellOffset = ivec2(json["TileList"][x]["TileUVCellOffset"][0], json["TileList"][x]["TileUVCellOffset"][1]);
        tile.TileLayer = json["TileList"][x]["TileLayer"];
        tile.TileCollider = json["TileList"][x]["TileCollider"];
        tile.IsAnimatedTile = json["TileList"][x]["IsAnimatedTile"];
        tile.TileUVOffset = vec2(tile.TileUVCellOffset.x * tileSet.TileUVSize.x, tile.TileUVCellOffset.y * tileSet.TileUVSize.y);
        tileList.emplace_back(tile);
    }
    tileSet.LevelTileCount = tileList.size();

    tileSet.LevelTileListPtr = memorySystem.AddPtrBuffer<Tile>(tileList.size(), __FILE__, __LINE__, __func__);
    std::memcpy(tileSet.LevelTileListPtr, tileList.data(), tileList.size() * sizeof(Tile));
}

LevelLayout LevelSystem::LoadLevelInfo(const char* levelLayoutPath)
{
    nlohmann::json json = fileSystem.LoadJsonFile(levelLayoutPath);

    LevelLayout levelLayout;
    levelLayout.LevelLayoutId = VkGuid(json["LevelLayoutId"].get<String>().c_str());
    levelLayout.LevelBounds = ivec2(json["LevelBounds"][0], json["LevelBounds"][1]);
    levelLayout.TileSizeinPixels = ivec2(json["TileSizeInPixels"][0], json["TileSizeInPixels"][1]);
    return levelLayout;
}

LevelLayout LevelSystem::GetLevelLayout()
{
    return levelLayout;
}

Vector<LevelLayer> LevelSystem::GetLevelLayerList()
{
    return LevelLayerList;
}

Vector<Vector<uint>> LevelSystem::GetLevelTileMapList()
{
    return LevelTileMapList;
}

Vector<LevelTileSet> LevelSystem::GetLevelTileSetList()
{
    Vector<LevelTileSet> levelTileSetList;
    for (auto& levelTile : LevelTileSetMap)
    {
        levelTileSetList.push_back(levelTile.second);
    }
    return levelTileSetList;
}
