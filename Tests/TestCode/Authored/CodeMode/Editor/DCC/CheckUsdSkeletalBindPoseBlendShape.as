/**
 * @version v1
 * @summary Audits USD-imported SkeletalMeshes for root bone scale drift, excessive joint counts, and zero-delta orphaned blendshape morph targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-usd-skeletal-bind-pose-blend-shape
 */
/**
 * @begin check-usd-skeletal-bind-pose-blend-shape
 * @summary Scans /Game/USD/Characters SkeletalMeshes to verify reference skeleton root scale, bone count budgets, and empty morph target vertex deltas.
 * @topic CodeMode
 */
TArray<FAssetData> SkelAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/USD/Characters"), SkelAssets, true);

const int32 MaxUsdJointBudget = 256;
const float32 RootScaleTolerance = 0.01f;
int32 MeshesScanned = 0;
int32 RootScaleDriftCount = 0;
int32 EmptyMorphTargetTotal = 0;
int32 OverBoneBudgetCount = 0;
FJsonArray AuditFindings;

for (int32 Index = 0; Index < SkelAssets.Num(); ++Index)
{
	FAssetData Asset = SkelAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("SkeletalMesh"))
	{
		continue;
	}

	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(Asset.GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	MeshesScanned += 1;
	int32 BoneCount = AnimAudit::GetReferenceSkeletonBoneCount(SkelMesh);
	FVector RootBindScale = AnimAudit::GetReferenceSkeletonRootScale(SkelMesh);
	bool bRootScaleDrift = FMath::Abs(RootBindScale.X - 1.0) > RootScaleTolerance
		|| FMath::Abs(RootBindScale.Y - 1.0) > RootScaleTolerance
		|| FMath::Abs(RootBindScale.Z - 1.0) > RootScaleTolerance;

	TArray<FName> EmptyMorphNames;
	AnimAudit::FindZeroDeltaMorphTargets(SkelMesh, EmptyMorphNames);

	bool bOverBones = BoneCount > MaxUsdJointBudget;
	if (bRootScaleDrift)
	{
		RootScaleDriftCount += 1;
	}
	if (bOverBones)
	{
		OverBoneBudgetCount += 1;
	}
	EmptyMorphTargetTotal += EmptyMorphNames.Num();

	if (bRootScaleDrift || bOverBones || EmptyMorphNames.Num() > 0)
	{
		FJsonArray MorphJson;
		for (int32 MorphIdx = 0; MorphIdx < EmptyMorphNames.Num(); ++MorphIdx)
		{
			MorphJson.AddString(FString::Format("{}", EmptyMorphNames[MorphIdx]));
		}

		FJsonObject Finding;
		Finding.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Finding.SetNumberField("boneCount", BoneCount);
		Finding.SetBoolField("exceedsBoneBudget", bOverBones);
		Finding.SetBoolField("rootScaleDrift", bRootScaleDrift);
		Finding.SetNumberField("rootScaleX", RootBindScale.X);
		Finding.SetNumberField("emptyMorphCount", EmptyMorphNames.Num());
		Finding.SetArrayField("emptyMorphTargets", MorphJson);
		AuditFindings.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetNumberField("skeletalMeshesScanned", MeshesScanned);
Report.SetNumberField("rootScaleDriftCount", RootScaleDriftCount);
Report.SetNumberField("overBoneBudgetCount", OverBoneBudgetCount);
Report.SetNumberField("emptyMorphTargetTotal", EmptyMorphTargetTotal);
Report.SetArrayField("findings", AuditFindings);

if (AuditFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "USD skeletal audit flagged {} meshes ({} root scale drift, {} empty blendshapes).", AuditFindings.Num(), RootScaleDriftCount, EmptyMorphTargetTotal);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "USD skeletal audit passed across {} SkeletalMeshes.", MeshesScanned);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
