#pragma once
#include "DLL.h"
#include <Platform.h>
#define TINYGLTF3_ENABLE_FS
#include <tinygltf/tiny_gltf_v3.h>

struct GltfNode
{
    uint32		   NodeId = UINT32_MAX;
    uint32		   ParentNodeId = UINT32_MAX;
    String		   NodeName;
    uint32         MeshId = UINT32_MAX;
    vec3           Position = vec3(0.0f);
    Quaternion     Rotation = Quaternion(0.0f, 0.0f, 0.0f, 1.0f);
    vec3           Scale = vec3(0.0f);
    Vector<uint32> ChildNodeList;
};

class GltfLoaderSystem
{
public:
    static GltfLoaderSystem& Get();

private:
    GltfLoaderSystem() = default;
    ~GltfLoaderSystem() = default;
    GltfLoaderSystem(const GltfLoaderSystem&) = delete;
    GltfLoaderSystem operator=(const GltfLoaderSystem&) = delete;
    GltfLoaderSystem(GltfLoaderSystem&&) = delete;
    GltfLoaderSystem& operator=(GltfLoaderSystem&&) = delete;

    vec3       CalcNodePosition(const tg3_node& node);
    Quaternion CalcNodeRotation(const tg3_node& node);
    vec3       CalcNodeScale(const tg3_node& node);

private:
    Vector<tg3_model> m_modelList;
public:
    uint32           LoadModel(const char* filePath);
    void             LoadNode(tg3_model* model, tg3_node& node, GltfNode& parentNode, uint32 index);
    const tg3_model* GetModel(uint32_t index) const;
    void             Shutdown();
};
extern GltfLoaderSystem& gltfLoaderSystem;
inline GltfLoaderSystem& GltfLoaderSystem::Get()
{
    static GltfLoaderSystem instance;
    return instance;
}
