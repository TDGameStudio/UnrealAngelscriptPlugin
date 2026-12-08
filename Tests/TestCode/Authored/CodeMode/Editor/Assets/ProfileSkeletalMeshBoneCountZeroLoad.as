/**
 * @version v1
 * @summary Performs a zero-load audit of SkeletalMesh bone counts and morph target counts to catch character rigs exceeding skinning budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * profile-skeletal-mesh-bone-count-zero-load
 */
/**
 * @begin profile-skeletal-mesh-bone-count-zero-load
 * @summary Reads Bones and MorphTargets AssetRegistry tags on /Game/Characters/ SkeletalMeshes and reports assets exceeding 120 bones or 40 morph targets.
 * @topic CodeMode
 */
TArray<FAssetData> CharacterAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), CharacterAssets, true);

const int32 MaxBoneBudget = 120;
const int32 MaxMorphBudget = 40;
int32 SkeletalMeshesAudited = 0;
int32 PeakBoneCount = 0;
FJsonArray OverBudgetRigs;

for (int32 Index = 0; Index < CharacterAssets.Num(); ++Index)
{
	FAssetData Asset = CharacterAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("SkeletalMesh"))
	{
		continue;
	}

	SkeletalMeshesAudited += 1;

	FString BoneStr;
	FString MorphStr;
	IAssetRegistry::GetAssetTagValue(Asset, FName("Bones"), BoneStr);
	IAssetRegistry::GetAssetTagValue(Asset, FName("MorphTargets"), MorphStr);

	int32 BoneCount = String::Conv_StringToInt(BoneStr);
	int32 MorphCount = String::Conv_StringToInt(MorphStr);

	if (BoneCount > PeakBoneCount)
	{
		PeakBoneCount = BoneCount;
	}

	if (BoneCount > MaxBoneBudget || MorphCount > MaxMorphBudget)
	{
		FJsonObject RigIssue;
		RigIssue.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		RigIssue.SetNumberField("boneCount", BoneCount);
		RigIssue.SetNumberField("morphTargetCount", MorphCount);
		RigIssue.SetBoolField("exceedsBoneBudget", BoneCount > MaxBoneBudget);
		RigIssue.SetBoolField("exceedsMorphBudget", MorphCount > MaxMorphBudget);
		OverBudgetRigs.AddObject(RigIssue);
	}
}

FJsonObject Report;
Report.SetNumberField("skeletalMeshesAudited", SkeletalMeshesAudited);
Report.SetNumberField("maxBoneBudget", MaxBoneBudget);
Report.SetNumberField("maxMorphBudget", MaxMorphBudget);
Report.SetNumberField("peakBoneCount", PeakBoneCount);
Report.SetNumberField("overBudgetCount", OverBudgetRigs.Num());
Report.SetArrayField("overBudgetRigs", OverBudgetRigs);

if (OverBudgetRigs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "SkeletalMesh rig audit flagged {} assets over bone or morph budgets (peak {} bones).", OverBudgetRigs.Num(), PeakBoneCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} character SkeletalMeshes fit within bone and morph budgets.", SkeletalMeshesAudited);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
