#include "MeshPropertiesRegistery.h"

MeshPropertiesRegistery& meshPropertiesRegistery = MeshPropertiesRegistery::Get();

void MeshPropertiesRegistery::RegisterMeshProperty(VertexTypeId vertexType, UpdateFunc func)
{
    _registry[vertexType] = std::move(func);
}

void MeshPropertiesRegistery::MeshPropertiesUpdate(VertexTypeId vertexType, UpdateTypeEnum updateType)
{
    auto it = _registry.find(vertexType);
    if (it != _registry.end())
    {
        it->second(vertexType, updateType);
    }
}