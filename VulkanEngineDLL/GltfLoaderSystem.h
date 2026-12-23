#pragma once
#include "DLL.h"
#include <Platform.h>
#define TINYGLTF3_ENABLE_FS
#include <tinygltf/tiny_gltf_v3.h>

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

private:
    Vector<tg3_model> m_modelList;
public:
    uint32 LoadModel(const char* filePath);
    const tg3_model* GetModel(uint32_t index) const;
    void Shutdown();
};
extern GltfLoaderSystem& gltfLoaderSystem;
inline GltfLoaderSystem& GltfLoaderSystem::Get()
{
    static GltfLoaderSystem instance;
    return instance;
}
