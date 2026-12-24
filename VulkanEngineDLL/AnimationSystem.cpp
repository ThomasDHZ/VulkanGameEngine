#include "AnimationSystem.h"

AnimationSystem& animationSystem = AnimationSystem::Get();

vec3 AnimationSystem::InterpolatePosition(Model& model)
{
	Animation3d& animation3d = Animation3dList[model.CurrentAnimationId];
	Bone* bone = static_cast<Bone*>(memoryPoolSystem.FindMemoryPool(meshSystem.BoneBufferMemoryPoolId).GetMemoryPoolListPtr(model.BoneStartIndex, model.BoneCount));
	if (animation3d.BoneKeyFrameList[bone->BoneId].BonePosition.size() == 1)
	{
		return animation3d.BoneKeyFrameList[bone->BoneId].BonePosition[0].BonePosition;
	}

	int Frame = 0;
	for (int x = animation3d.BoneKeyFrameList[0].BonePosition.size() - 1; x > 0; x--)
	{
		if (model.AnimationTime >= animation3d.BoneKeyFrameList[0].BonePosition[x].KeyFramePositionTime)
		{
			Frame = x;
			break;
		}
	}

	int NextFrame = Frame + 1;
	if (NextFrame >= animation3d.BoneKeyFrameList[0].BonePosition.size() - 1)
	{
		NextFrame = 0;
	}

	float delta_time = (float)(animation3d.BoneKeyFrameList[bone->BoneId].BonePosition[NextFrame].KeyFramePositionTime - animation3d.BoneKeyFrameList[bone->BoneId].BonePosition[Frame].KeyFramePositionTime);
	float factor = (model.AnimationTime - (float)animation3d.BoneKeyFrameList[bone->BoneId].BonePosition[Frame].KeyFramePositionTime) / delta_time;

	vec3 StartPos = animation3d.BoneKeyFrameList[bone->BoneId].BonePosition[Frame].BonePosition;
	vec3 EndPos = animation3d.BoneKeyFrameList[bone->BoneId].BonePosition[NextFrame].BonePosition;
	vec3 Diffrence = EndPos - StartPos;
	return StartPos + factor * Diffrence;
}