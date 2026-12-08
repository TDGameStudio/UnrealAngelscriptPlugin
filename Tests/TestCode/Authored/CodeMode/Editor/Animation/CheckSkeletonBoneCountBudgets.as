/**
 * @version v1
 * @summary Audits skeleton raw bone counts and maximum hierarchy depth against character and prop rig budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-skeleton-bone-count-budgets
 */
/**
 * @begin check-skeleton-bone-count-budgets
 * @summary Walks FReferenceSkeleton parent indices on USkeleton assets under /Game/Characters to flag rigs exceeding bone count or depth budgets.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxHeroBoneCount = 150;
int32 MaxPropBoneCount = 45;
int32 MaxHierarchyDepth = 18;

int32 ScannedSkeletons = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeleton Skeleton = Cast<USkeleton>(Assets[Index].GetAsset());
	if (Skeleton == nullptr)
	{
		continue;
	}

	ScannedSkeletons += 1;
	FReferenceSkeleton RefSkel = Skeleton.GetReferenceSkeleton();
	int32 RawBoneCount = RefSkel.GetRawBoneNum();
	FString AssetPath = Skeleton.GetPathName();

	int32 Budget = AssetPath.Contains("/Props/") ? MaxPropBoneCount : MaxHeroBoneCount;
	int32 MaxDepth = 0;
	FName DeepestBone = NAME_None;

	for (int32 BoneIdx = 0; BoneIdx < RawBoneCount; ++BoneIdx)
	{
		int32 Depth = 0;
		int32 Cursor = BoneIdx;
		int32 SafetySteps = 0;
		while (Cursor != INDEX_NONE && SafetySteps < RawBoneCount)
		{
			Cursor = RefSkel.GetRawParentIndex(Cursor);
			if (Cursor != INDEX_NONE)
			{
				Depth += 1;
			}
			SafetySteps += 1;
		}

		if (Depth > MaxDepth)
		{
			MaxDepth = Depth;
			DeepestBone = RefSkel.GetBoneName(BoneIdx);
		}
	}

	if (RawBoneCount > Budget || MaxDepth > MaxHierarchyDepth)
	{
		FJsonObject Entry;
		Entry.SetStringField("skeleton", AssetPath);
		Entry.SetNumberField("rawBoneCount", RawBoneCount);
		Entry.SetNumberField("boneBudget", Budget);
		Entry.SetNumberField("maxHierarchyDepth", MaxDepth);
		Entry.SetStringField("deepestBone", FString::Format("{}", DeepestBone));
		Entry.SetBoolField("overBoneBudget", RawBoneCount > Budget);
		Entry.SetBoolField("overDepthBudget", MaxDepth > MaxHierarchyDepth);
		Violations.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Skeleton budget violation on {}: bones={}/{}, depth={}.", AssetPath, RawBoneCount, Budget, MaxDepth);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSkeletons", ScannedSkeletons);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} skeletons; found {} bone count or hierarchy depth violations.", ScannedSkeletons, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
