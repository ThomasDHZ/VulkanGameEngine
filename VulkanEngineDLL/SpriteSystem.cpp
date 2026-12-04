#include "SpriteSystem.h"
#include "LevelSystem.h"

SpriteSystem& spriteSystem = SpriteSystem::Get();

void SpriteSystem::CreateSprite(entt::entity gameObjectId, VkGuid& spriteVramId)
{
    Sprite sprite = gameObjectSystem.EntityRegistry.emplace<Sprite>(gameObjectId, Sprite
        {
            .GameObjectId = gameObjectId,
            .SpriteInstanceId = memoryPoolSystem.FindMemoryPool(SpriteInstanceMemoryPoolId).AllocateObject(),
            .CurrentAnimationId = 0,
            .CurrentFrame = 0,
            .SpriteLayer = FindSpriteVram(spriteVramId).SpriteLayer,
            .FlipSprite = ivec2(0),
            .SpriteVramId = spriteVramId,
            .CurrentFrameTime = 0.0f
        });
}

VramSpriteGuid SpriteSystem::LoadSpriteVRAM(const nlohmann::json& json)
{
    nlohmann::json gameObjectSpriteJson = fileSystem.LoadJsonFile(json.get<String>());
    auto a = gameObjectSpriteJson.dump();

    VkGuid materialId = VkGuid(gameObjectSpriteJson["MaterialId"].get<String>());
    VramSpriteGuid vramId = VramSpriteGuid(gameObjectSpriteJson["VramSpriteId"].get<String>().c_str());
    if (SpriteVramExists(vramId))
    {
        return vramId;
    }

    const Material& material  = materialSystem.FindMaterial(materialId);
    const Texture& texture    = textureSystem.FindTexture(material.AlbedoTextureId);

    ivec2 spritePixelSize = ivec2{ gameObjectSpriteJson["SpritePixelSize"][0], gameObjectSpriteJson["SpritePixelSize"][1] };
    ivec2 spriteCells     = ivec2( texture.texture.m_textureSize.x / spritePixelSize.x, texture.texture.m_textureSize.y / spritePixelSize.y);
    ivec2 spriteScale     = ivec2{ gameObjectSpriteJson["SpriteScale"][0], gameObjectSpriteJson["SpriteScale"][1] };

    if(gameObjectSpriteJson.contains("AnimationList")) SpriteAnimationMap[vramId] = LoadSpriteAnimations(gameObjectSpriteJson);
    SpriteVramList.emplace_back(SpriteVram
    {
        .VramSpriteID = VkGuid(gameObjectSpriteJson["VramSpriteId"].get<String>().c_str()),
        .SpriteMaterialID = material.MaterialGuid,
        .SpriteLayer = gameObjectSpriteJson["SpriteLayer"],
        .SpriteColor = vec4{ gameObjectSpriteJson["SpriteColor"][0], gameObjectSpriteJson["SpriteColor"][1], gameObjectSpriteJson["SpriteColor"][2], gameObjectSpriteJson["SpriteColor"][3] },
        .SpritePixelSize = ivec2{ gameObjectSpriteJson["SpritePixelSize"][0], gameObjectSpriteJson["SpritePixelSize"][1] },
        .SpriteScale = ivec2{ gameObjectSpriteJson["SpriteScale"][0], gameObjectSpriteJson["SpriteScale"][1] },
        .SpriteDrawFlags = static_cast<DrawFlagBits>(gameObjectSpriteJson.value("SpriteDrawFlags", static_cast<uint64>(kDrawFlag_DrawInstance))),
        .SpriteCells = ivec2(texture.texture.m_textureSize.x / spritePixelSize.x, texture.texture.m_textureSize.y / spritePixelSize.y),
        .SpriteUVSize = vec2(1.0f / (float)spriteCells.x, 1.0f / (float)spriteCells.y),
        .SpriteSize = vec2(spritePixelSize.x * spriteScale.x, spritePixelSize.y * spriteScale.y),
    });
}

Vector<Animation2D> SpriteSystem::LoadSpriteAnimations(const nlohmann::json& json)
{
    Vector<Animation2D> animationList;
    for (size_t x = 0; x < json["AnimationList"].size(); ++x)
    {
        Vector<ivec2> spriteFrameList;
        for (size_t y = 0; y < json["AnimationList"][x]["FrameList"].size(); ++y)
        {
            ivec2 frame =
            {
                json["AnimationList"][x]["FrameList"][y][0].get<float>(),
                json["AnimationList"][x]["FrameList"][y][1].get<float>()
            };
            spriteFrameList.emplace_back(frame);
        }

        Animation2D animation =
        {
            .AnimationId = json["AnimationList"][x]["AnimationId"].get<uint>(),
            .FrameList = spriteFrameList,
            .FrameHoldTime = json["AnimationList"][x]["FrameHoldTime"].get<float>(),
        };
        animationList.emplace_back(animation);
    }

    if (animationList.empty())
    {
        Animation2D animation =
        {
            .AnimationId = 0,
            .FrameList = Vector<ivec2>{ ivec2(0,0) },
            .FrameHoldTime = 0.0f,
        };
        animationList.emplace_back(animation);
    }
    return animationList;
}


void SpriteSystem::Update(const float& deltaTime)
{
    auto view = gameObjectSystem.EntityRegistry.view<GameObject, Sprite, Transform2DComponent>();
    for (auto [entity, gameObject, sprite, transform] : view.each())
    {
        mat4 spriteMatrix = mat4(1.0f);
        spriteMatrix = glm::translate(spriteMatrix, vec3(transform.GameObjectPosition.x, transform.GameObjectPosition.y, 0.0f));
        spriteMatrix = glm::rotate(spriteMatrix, glm::radians(transform.GameObjectRotation.x), vec3(1.0f, 0.0f, 0.0f));
        spriteMatrix = glm::rotate(spriteMatrix, glm::radians(transform.GameObjectRotation.y), vec3(0.0f, 1.0f, 0.0f));
        spriteMatrix = glm::rotate(spriteMatrix, glm::radians(0.0f), vec3(0.0f, 0.0f, 1.0f));
        spriteMatrix = glm::scale(spriteMatrix, vec3(transform.GameObjectScale.x, transform.GameObjectScale.y, 1.0f));

        const auto& vram = FindSpriteVram(sprite.SpriteVramId);
        SpriteInstance& spriteInstance = memoryPoolSystem.FindMemoryPool(SpriteInstanceMemoryPoolId).UpdateMemoryPoolObject<SpriteInstance>(sprite.SpriteInstanceId);
        spriteInstance.SpritePosition = transform.GameObjectPosition;
        spriteInstance.InstanceTransform = spriteMatrix;
        spriteInstance.MaterialId = materialSystem.FindMaterialPoolIndex(vram.SpriteMaterialID);
        spriteInstance.SpriteSize = vram.SpriteSize;
        spriteInstance.FlipSprite = sprite.FlipSprite;
        //spriteInstance.Color = materialSystem.FindMaterialPoolIndex(vram.SpriteMaterialID);
        spriteInstance.SpriteId = static_cast<uint>(entity);
        spriteInstance.SpriteLayer = sprite.SpriteLayer;

        sprite.CurrentFrameTime += deltaTime;
        const auto& animation = FindSpriteAnimation(vram.VramSpriteID, sprite.CurrentAnimationId);
        if (animation.FrameList.empty()) continue;

        sprite.CurrentFrameTime += deltaTime;
        if (animation.FrameHoldTime > 0.0f && sprite.CurrentFrameTime >= animation.FrameHoldTime)
        {
            sprite.CurrentFrameTime = 0.0f;
            sprite.CurrentFrame = (sprite.CurrentFrame + 1) % (uint32)animation.FrameList.size();
        }
        const ivec2 frame = animation.FrameList[sprite.CurrentFrame];
        spriteInstance.UVOffset = vec4(vram.SpriteUVSize.x * frame.x, vram.SpriteUVSize.y * frame.y, vram.SpriteUVSize.x, vram.SpriteUVSize.y);

        memoryPoolSystem.FindMemoryPool(SpriteInstanceMemoryPoolId).UpdateMemoryPoolObject<SpriteInstance>(sprite.SpriteInstanceId, spriteInstance);
    }
    memoryPoolSystem.FindMemoryPool(SpriteInstanceMemoryPoolId).UpdateMemoryPool(memoryPoolSystem.DescripterPool);
}

//void SpriteSystem::SortSpriteInstancePool()
//{
//    auto& pool = MemorySubPoolHeader[kSpriteInstanceBuffer];
//    if (!MappedBufferPtr || pool.ActiveCount == 0) return;
//
//    byte* base = static_cast<byte*>(MappedBufferPtr) + pool.Offset;
//    auto spriteAt = [&](uint32 slot) -> const SpriteInstance&
//        {
//            return *reinterpret_cast<const SpriteInstance*>(base + slot * pool.Size);
//        };
//    auto hasAlpha = [&](uint32 slot)
//        {
//            const SpriteInstance& sprite = spriteAt(slot);
//            const Material& material = materialSystem.FindMaterial(materialSystem.FindMemoryPoolIndexByGuid(sprite.MaterialId));
//            return (material.FeatureMask & MaterialPropertiesEnum::kMaterialFeature_UsingAlpha) != 0;
//        };
//
//    Vector<uint32> slots;
//    slots.reserve(pool.ActiveCount);
//    for (uint32 x = 0; x < pool.IsSlotActive.size(); ++x)
//    {
//        if (pool.IsSlotActive[x]) slots.push_back(x);
//    }
//
//    std::stable_sort(slots.begin(), slots.end(), [&](uint32 a, uint32 b)
//        {
//            return !hasAlpha(a) && hasAlpha(b);
//        });
//
//    const uint32 slotSize = static_cast<uint32>(slots.size());
//    Vector<byte> packed(slotSize * pool.Size);
//    for (uint32 x = 0; x < slotSize; ++x)
//    {
//        std::memcpy(packed.data() + x * pool.Size, base + slots[x] * pool.Size, pool.Size);
//    }
//    if (slotSize > 0) std::memcpy(base, packed.data(), slotSize * pool.Size);
//
//    std::fill(pool.IsSlotActive.begin(), pool.IsSlotActive.end(), byte{ 0x00 });
//    pool.FreeIndices.clear();
//    for (uint32 x = 0; x < slotSize; ++x)
//    {
//        pool.IsSlotActive[x] = 1;
//    }
//    for (uint32 x = slotSize; x < pool.Capacity; ++x)
//    {
//        pool.FreeIndices.push_back(pool.Capacity - 1 - x);
//    }
//    pool.ActiveCount = slotSize;
//    pool.IsDirty = true;
//    RefreshGpuHeaderCounts();
//}
//
//Vector<SpriteInstance*> SpriteSystem::GetActiveSpriteInstancePointers()
//{
//    auto& sub = MemorySubPoolHeader[kSpriteInstanceBuffer];
//    if (sub.ActiveCount == 0 || !MappedBufferPtr) return {};
//
//    Vector<SpriteInstance*> pointers;
//    pointers.reserve(sub.ActiveCount);
//    byte* base = static_cast<byte*>(MappedBufferPtr) + sub.Offset;
//    for (uint32 x = 0; x < sub.Capacity; ++x)
//    {
//        if (sub.IsSlotActive[x])
//        {
//            pointers.push_back(reinterpret_cast<SpriteInstance*>(base + x * sub.Size));
//        }
//    }
//    sub.IsDirty = true;
//    return pointers;
//}

Animation2D& SpriteSystem::FindSpriteAnimation(const VramSpriteGuid& vramId, const AnimationListId& animationId)
{
    return SpriteAnimationMap.at(vramId)[animationId];
}

SpriteInstance& SpriteSystem::FindPlayerSpriteInstance()
{
    auto view = gameObjectSystem.EntityRegistry.view<GameObject, Sprite, Transform2DComponent>();
    for (auto [entity, gameObject, sprite, transform] : view.each())
    {
        if (gameObject.GameObjectType == kGameObjectMegaMan)
        {
            SpriteInstance& spriteInstance = memoryPoolSystem.FindMemoryPool(SpriteInstanceMemoryPoolId).UpdateMemoryPoolObject<SpriteInstance>(sprite.SpriteInstanceId);
            return spriteInstance;
        }
    }
}

SpriteVram& SpriteSystem::FindSpriteVram(VramSpriteGuid vramSpriteId)
{
    return *std::find_if(SpriteVramList.begin(), SpriteVramList.end(), [vramSpriteId](const SpriteVram& sprite) { return sprite.VramSpriteID == vramSpriteId; });
}

//uint32 SpriteSystem::FindFirstAlphaSpriteIndex()
//{
//    auto& pool = MemorySubPoolHeader[kSpriteInstanceBuffer];
//    if (!MappedBufferPtr || pool.ActiveCount == 0) return pool.ActiveCount;
//
//    const byte* base = static_cast<const byte*>(MappedBufferPtr) + pool.Offset;
//    const uint32 limit = std::min(pool.ActiveCount, static_cast<uint32>(pool.IsSlotActive.size()));
//
//    for (uint32 x = 0; x < limit; ++x)
//    {
//        if (!pool.IsSlotActive[x]) continue;
//
//        const SpriteInstance& sprite = *reinterpret_cast<const SpriteInstance*>(base + x * pool.Size);
//        const Material& material = materialSystem.FindMaterial(materialSystem.FindMemoryPoolIndexByGuid(sprite.MaterialId));
//        if ((material.FeatureMask & MaterialPropertiesEnum::kMaterialFeature_UsingAlpha) != 0) return x;
//    }
//    return pool.ActiveCount;
//}

void SpriteSystem::SetSpriteAnimation(Sprite* sprite, uint spriteAnimationEnum)
{
    if (sprite->CurrentAnimationId == spriteAnimationEnum) return;

    sprite->CurrentAnimationId = spriteAnimationEnum;
    sprite->CurrentFrame = 0;
    sprite->CurrentFrameTime = 0.0f;
}

bool SpriteSystem::SpriteVramExists(const VkGuid& vramId)
{
    return std::any_of(spriteSystem.SpriteVramList.begin(), spriteSystem.SpriteVramList.end(), [vramId](const SpriteVram& sprite) { return sprite.VramSpriteID == vramId; });
}

void SpriteSystem::Destroy(Sprite& sprite)
{

}