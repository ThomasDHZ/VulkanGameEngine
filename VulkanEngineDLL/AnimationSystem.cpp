//#include "AnimationSystem.h"
//#include <glm/gtc/quaternion.hpp>
//
//AnimationSystem& animationSystem = AnimationSystem::Get();
//
//void AnimationSystem::Update(float deltaTime)
//{
//	for (auto& model : meshSystem.ModelList)
//	{
//		Node& node = meshSystem.FindNode(model.RootNodeId);
//		UpdateSkeleton(model, node, deltaTime, mat4(1.0f));
//	}
//}
//
//void AnimationSystem::UpdateSkeleton(Model& model, Node& node, float deltaTime, const mat4& parentMatrix)
//{
//	Animation3d& animation3d = Animation3dList[model.CurrentAnimationId];
//	model.AnimationTime = fmod(model.AnimationTime + deltaTime * model.AnimationPlaySpeed, animation3d.AnimationTime);
//	Bone* boneListPtr = static_cast<Bone*>( memoryPoolSystem.FindMemoryPool(meshSystem.BoneBufferMemoryPoolId).GetMemoryPoolListPtr(model.BoneStartIndex, model.BoneCount));
//
//	mat4 boneTransform = mat4(1.0f);
//	for (int x = 0; x < model.BoneCount; x++)
//	{
//		Bone* bone = &boneListPtr[x];
//		if (node.NodeName == bone->BoneName)
//		{
//			mat4 translateMat(1.0f);
//			translateMat[3] = vec4(InterpolatePosition(model, *bone, animation3d), 1.0f);
//			boneTransform *= translateMat;
//
//			boneTransform *= glm::mat4_cast(InterpolateRotation(model, *bone, animation3d));
//
//			vec3 scale = InterpolateScaling(model, *bone, animation3d);
//			mat4 scaleMat(1.0f);
//			scaleMat[0] *= scale.x;
//			scaleMat[1] *= scale.y;
//			scaleMat[2] *= scale.z;
//			boneTransform *= scaleMat;
//			break;
//		}
//	}
//
//	mat4 globalTransform = parentMatrix * boneTransform;
//	for (int x = 0; x < model.BoneCount; x++)
//	{
//		Bone* bone = &boneListPtr[x];
//		if (node.NodeName == bone->BoneName)
//		{
//			bone->FinalTransformMatrix = glm::inverse(model.ModelTransform) * globalTransform * bone->OffsetMatrix;
//			break;
//		}
//	}
//
//	for (int x = 0; x < node.ChildNodeList.size(); x++)
//	{
//		Node& childNode = meshSystem.FindNode(node.ChildNodeList[x]);
//		UpdateSkeleton(model, childNode, deltaTime, globalTransform);
//	}
//}
//
//vec3 AnimationSystem::InterpolatePosition(Model& model, Bone& bone, Animation3d& animation3d)
//{
//	if (animation3d.BoneKeyFrameList[bone.BoneId].BonePosition.size() == 1)
//	{
//		return animation3d.BoneKeyFrameList[bone.BoneId].BonePosition[0].BonePosition;
//	}
//
//	uint32 frame = 0;
//	for (int x = (int)animation3d.BoneKeyFrameList[bone.BoneId].BonePosition.size() - 1; x > 0; x--)
//	{
//		if (model.AnimationTime >= animation3d.BoneKeyFrameList[bone.BoneId].BonePosition[x].KeyFramePositionTime)
//		{
//			frame = x;
//			break;
//		}
//	}
//
//	uint32 nextFrame = frame + 1u;
//	if (nextFrame >= (uint32)animation3d.BoneKeyFrameList[bone.BoneId].BonePosition.size()) nextFrame = 0;
//
//	float delta_time = (float)(animation3d.BoneKeyFrameList[bone.BoneId].BonePosition[nextFrame].KeyFramePositionTime - animation3d.BoneKeyFrameList[bone.BoneId].BonePosition[frame].KeyFramePositionTime);
//	float factor = (model.AnimationTime - (float)animation3d.BoneKeyFrameList[bone.BoneId].BonePosition[frame].KeyFramePositionTime) / delta_time;
//
//	vec3 StartPos = animation3d.BoneKeyFrameList[bone.BoneId].BonePosition[frame].BonePosition;
//	vec3 EndPos = animation3d.BoneKeyFrameList[bone.BoneId].BonePosition[nextFrame].BonePosition;
//	vec3 Diffrence = EndPos - StartPos;
//	return StartPos + factor * Diffrence;
//}
//
//Quaternion AnimationSystem::InterpolateRotation(Model& model, Bone& bone, Animation3d& animation3d)
//{
//	if (animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation.size() == 1)
//	{
//		return animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation[0].BoneRotation;
//	}
//
//	uint32 frame = 0;
//	for (uint32 x = (uint32)animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation.size() - 1; x > 0; x--)
//	{
//		if (model.AnimationTime >= animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation[x].KeyFrameRotationTime)
//		{
//			frame = x;
//			break;
//		}
//	}
//
//	uint32 nextFrame = frame + 1u;
//	if (nextFrame >= (uint32)animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation.size()) nextFrame = 0;
//
//	float delta_time = (float)(animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation[nextFrame].KeyFrameRotationTime - animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation[frame].KeyFrameRotationTime);
//	float factor = (model.AnimationTime - (float)animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation[frame].KeyFrameRotationTime) / delta_time;
//
//	Quaternion startPos = animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation[frame].BoneRotation;
//	Quaternion endPos = animation3d.BoneKeyFrameList[bone.BoneId].BoneRotation[nextFrame].BoneRotation;
//	if (glm::dot(startPos, endPos) <= 0.0f) endPos = -endPos;
//	return glm::normalize(glm::mix(startPos, endPos, factor));
//}
//
//vec3 AnimationSystem::InterpolateScaling(Model& model, Bone& bone, Animation3d& animation3d)
//{
//	if (animation3d.BoneKeyFrameList[bone.BoneId].BoneScale.size() == 1)
//	{
//		return animation3d.BoneKeyFrameList[bone.BoneId].BoneScale[0].BoneScale;
//	}
//
//	uint32 frame = 0;
//	for (uint x = (uint32)animation3d.BoneKeyFrameList[bone.BoneId].BoneScale.size() - 1; x > 0; x--)
//	{
//		if (model.AnimationTime >= animation3d.BoneKeyFrameList[bone.BoneId].BoneScale[x].KeyFrameScaleTime)
//		{
//			frame = x;
//			break;
//		}
//	}
//
//	uint32 nextFrame = frame + 1u;
//	if (nextFrame >= (uint32)animation3d.BoneKeyFrameList[bone.BoneId].BoneScale.size()) nextFrame = 0;
//
//	float delta_time = (float)(animation3d.BoneKeyFrameList[bone.BoneId].BoneScale[nextFrame].KeyFrameScaleTime - animation3d.BoneKeyFrameList[bone.BoneId].BoneScale[frame].KeyFrameScaleTime);
//	float factor = (model.AnimationTime - (float)animation3d.BoneKeyFrameList[bone.BoneId].BoneScale[frame].KeyFrameScaleTime) / delta_time;
//
//	vec3 StartPos = animation3d.BoneKeyFrameList[bone.BoneId].BoneScale[frame].BoneScale;
//	vec3 EndPos = animation3d.BoneKeyFrameList[bone.BoneId].BoneScale[nextFrame].BoneScale;
//	vec3 Diffrence = EndPos - StartPos;
//
//	return StartPos + factor * Diffrence;
//}