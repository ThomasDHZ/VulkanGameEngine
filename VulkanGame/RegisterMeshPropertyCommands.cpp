#include "RegisterMeshPropertyCommands.h"
#include <MeshSystem.h>

void RegisterMeshProperties()
{
	meshSystem.CreateMeshPropertiesMemoryPool(kMeshPropertiesDefault, sizeof(MeshPropertiesStruct), 16384u, true);
}

void RegisterMeshPropertyUpdateCommands()
{
    //gameObjectComponentRegistry.RegisterGameObjectComponent(kDebugObjectComponent, [](const ComponentInitContext& ctx)
    //    {
    //        ctx.Registry.emplace<DebugObjectComponent>(ctx.Entity);
    //    });
}
