#include "VertexLayoutRegistry.h"

VertexLayoutRegistry& vertexLayoutRegistry = VertexLayoutRegistry::Get();

void VertexLayoutRegistry::RegisterMemoryPool(VertexTypeId vertexType, UpdateFunc func)
{
    _registry[vertexType] = std::move(func);
}

void VertexLayoutRegistry::VertexUpdate(VertexTypeId vertexType, UpdateTypeEnum updateType)
{
    auto it = _registry.find(vertexType);
    if (it != _registry.end())
    {
        it->second(vertexType, updateType);
    }
}