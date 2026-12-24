#pragma once
#include "DLL.h"
#include <Platform.h>
#include <Animation3d.h>
#include "MeshSystem.h"

class ENGINE_DLL_EXPORT AnimationSystem
{
public:
	static AnimationSystem& Get();

private:
	AnimationSystem() = default;
	~AnimationSystem() = default;
	AnimationSystem(const AnimationSystem&) = delete;
	AnimationSystem& operator=(const AnimationSystem&) = delete;
	AnimationSystem(AnimationSystem&&) = delete;
	AnimationSystem& operator=(AnimationSystem&&) = delete;

	Vector<Animation3d> Animation3dList;

public:
	vec3 InterpolatePosition(Model& model);
};

ENGINE_DLL_EXPORT extern  AnimationSystem& animationSystem;
inline AnimationSystem& AnimationSystem::Get()
{
	static AnimationSystem instance;
	return instance;
}
