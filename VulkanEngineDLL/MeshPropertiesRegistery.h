#pragma once
#include <Platform.h>
#include "JsonStruct.h"
#include "VertexLayoutRegistry.h"

using MeshPropertiesTypeId = uint32;
class ENGINE_DLL_EXPORT MeshPropertiesRegistery
{
public:
    static MeshPropertiesRegistery& Get();
    using UpdateFunc = std::function<void(VertexTypeId vertexType, UpdateTypeEnum updateType)>;

private:
    MeshPropertiesRegistery() = default;
    MeshPropertiesRegistery(const MeshPropertiesRegistery&) = delete;
    MeshPropertiesRegistery& operator=(const MeshPropertiesRegistery&) = delete;
    MeshPropertiesRegistery(MeshPropertiesRegistery&&) = delete;
    MeshPropertiesRegistery& operator=(MeshPropertiesRegistery&&) = delete;

    UnorderedMap<VertexTypeId, UpdateFunc> _registry;

public:
    void RegisterMeshProperty(VertexTypeId vertexType, UpdateFunc func);
    void MeshPropertiesUpdate(VertexTypeId vertexType, UpdateTypeEnum updateType);
};
ENGINE_DLL_EXPORT extern MeshPropertiesRegistery& meshPropertiesRegistery;
inline MeshPropertiesRegistery& MeshPropertiesRegistery::Get()
{
    static MeshPropertiesRegistery instance;
    return instance;
}



