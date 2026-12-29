//#pragma once
//#include "DLL.h"
//#include <Platform.h>
//#include <Animation3d.h>
//#include "MeshSystem.h"
//
//class ENGINE_DLL_EXPORT AnimationSystem
//{
//public:
//	static AnimationSystem& Get();
//
//private:
//	AnimationSystem() = default;
//	~AnimationSystem() = default;
//	AnimationSystem(const AnimationSystem&) = delete;
//	AnimationSystem& operator=(const AnimationSystem&) = delete;
//	AnimationSystem(AnimationSystem&&) = delete;
//	AnimationSystem& operator=(AnimationSystem&&) = delete;
//
//	Vector<Animation3d> Animation3dList;
//
//	void	   UpdateSkeleton(Model& model, Node& node, float deltaTime, const mat4& parentMatrix = glm::mat4(1.0f));
//	vec3	   InterpolatePosition(Model& model, Bone& bone, Animation3d& animation3d);
//	Quaternion InterpolateRotation(Model& model, Bone& bone, Animation3d& animation3d);
//	vec3	   InterpolateScaling(Model& model, Bone& bone, Animation3d& animation3d);
//
//public:
//	
//	void Update(float deltaTime);
//};
//
//ENGINE_DLL_EXPORT extern  AnimationSystem& animationSystem;
//inline AnimationSystem& AnimationSystem::Get()
//{
//	static AnimationSystem instance;
//	return instance;
//}
