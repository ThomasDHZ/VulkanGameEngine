#pragma once
#include <Platform.h>
#include "JsonStruct.h"

enum UpdateTypeEnum
{
    kUpdate_Cpu,
    kUpdate_Compute,
    kUpdate_Cuda
};

using VertexTypeId = uint32;
using VertexExtPropertiesTypeId = uint32;
class ENGINE_DLL_EXPORT VertexLayoutRegistry
{
public:
    static VertexLayoutRegistry& Get();
    using UpdateFunc = std::function<void(VertexTypeId vertexType, UpdateTypeEnum updateType)>;

private:
    VertexLayoutRegistry() = default;
    VertexLayoutRegistry(const VertexLayoutRegistry&) = delete;
    VertexLayoutRegistry& operator=(const VertexLayoutRegistry&) = delete;
    VertexLayoutRegistry(VertexLayoutRegistry&&) = delete;
    VertexLayoutRegistry& operator=(VertexLayoutRegistry&&) = delete;

    UnorderedMap<VertexTypeId, UpdateFunc> _registry;

public:
    void RegisterMemoryPool(VertexTypeId vertexType, UpdateFunc func);
    void VertexUpdate(VertexTypeId vertexType, UpdateTypeEnum updateType);
};
ENGINE_DLL_EXPORT extern VertexLayoutRegistry& vertexLayoutRegistry;
inline VertexLayoutRegistry& VertexLayoutRegistry::Get()
{
    static VertexLayoutRegistry instance;
    return instance;
}



