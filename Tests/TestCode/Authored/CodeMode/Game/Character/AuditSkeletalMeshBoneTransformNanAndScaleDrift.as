/**
 * @version v1
 * @summary Audit runtime skeletal mesh root and bone transforms for NaN locations, degenerate bone scales, and excessive mesh-to-capsule drift.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AnimRuntime
 *
 * audit-skeletal-mesh-bone-transform-nan-and-scale-drift
 */
/**
 * @begin audit-skeletal-mesh-bone-transform-nan-and-scale-drift
 * @summary Evaluates GetBoneTransform across active character skeletons to catch exploded ragdolls, NaN bones, zero scales, or root drift.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for bone transform sanity audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray BoneIssues;
int32 TotalBonesChecked = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.Mesh == nullptr)
	{
		continue;
	}

	USkeletalMeshComponent Mesh = Char.Mesh;
	int32 NumBones = Mesh.GetNumBones();
	if (NumBones <= 0)
	{
		continue;
	}

	FVector ActorLoc = Char.GetActorLocation();
	int32 SampleLimit = Math::Min(NumBones, 32);

	for (int32 BoneIdx = 0; BoneIdx < SampleLimit; ++BoneIdx)
	{
		FName BoneName = Mesh.GetBoneName(BoneIdx);
		FTransform BoneXform = Mesh.GetSocketTransform(BoneName, ERelativeTransformSpace::RTS_World);
		FVector BoneLoc = BoneXform.GetLocation();
		FVector BoneScale = BoneXform.GetScale3D();
		TotalBonesChecked += 1;

		bool bLocNan = !Math::IsFinite(BoneLoc.X) || !Math::IsFinite(BoneLoc.Y) || !Math::IsFinite(BoneLoc.Z);
		bool bZeroScale = Math::Abs(BoneScale.X) < 0.001 || Math::Abs(BoneScale.Y) < 0.001 || Math::Abs(BoneScale.Z) < 0.001;
		float64 DistFromActor = bLocNan ? 0.0 : BoneLoc.Distance(ActorLoc);

		if (bLocNan || bZeroScale || DistFromActor > 2500.0)
		{
			FJsonObject Issue;
			Issue.SetStringField("actor", Char.GetActorNameOrLabel());
			Issue.SetStringField("boneName", f"{BoneName}");
			Issue.SetBoolField("locationNonFinite", bLocNan);
			Issue.SetBoolField("degenerateScale", bZeroScale);
			Issue.SetNumberField("distanceFromActorCm", DistFromActor);
			BoneIssues.AddObject(Issue);
			break;
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("bonesChecked", TotalBonesChecked);
Report.SetNumberField("issueCount", BoneIssues.Num());
Report.SetArrayField("boneIssues", BoneIssues);

Log(f"Bone transform audit checked {TotalBonesChecked} bones across {Characters.Num()} characters ({BoneIssues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
