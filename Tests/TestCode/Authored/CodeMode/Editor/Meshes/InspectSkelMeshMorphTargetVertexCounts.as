/**
 * @version v1
 * @summary Audits USkeletalMesh morph target counts and LOD0 morph delta vertex budgets to control character memory and GPU skinning overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-skel-mesh-morph-target-vertex-counts
 */
/**
 * @begin inspect-skel-mesh-morph-target-vertex-counts
 * @summary Iterates USkeletalMesh::GetMorphTargets() and sums LOD0 morph delta counts to flag bloated facial or cloth morph libraries.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxMorphCount = 60;
int32 MaxTotalMorphDeltas = 150000;
FJsonArray HeavyAssets;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(Assets[Index].GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	const TArray<UMorphTarget>& MorphTargets = SkelMesh.GetMorphTargets();
	int32 MorphCount = MorphTargets.Num();
	int32 TotalLod0Deltas = 0;
	int32 EmptyMorphTargets = 0;

	for (int32 MorphIdx = 0; MorphIdx < MorphCount; ++MorphIdx)
	{
		UMorphTarget Morph = MorphTargets[MorphIdx];
		if (Morph == nullptr)
		{
			continue;
		}

		int32 DeltaCount = Morph.GetNumMorphDeltas(0);
		if (DeltaCount == 0)
		{
			EmptyMorphTargets += 1;
		}
		TotalLod0Deltas += DeltaCount;
	}

	if (MorphCount > MaxMorphCount || TotalLod0Deltas > MaxTotalMorphDeltas || EmptyMorphTargets > 0)
	{
		FJsonObject Item;
		Item.SetStringField("asset", SkelMesh.GetPathName());
		Item.SetNumberField("morphTargetCount", MorphCount);
		Item.SetNumberField("totalLod0Deltas", TotalLod0Deltas);
		Item.SetNumberField("emptyMorphTargets", EmptyMorphTargets);
		HeavyAssets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSkeletalMeshes", AuditedCount);
Report.SetNumberField("heavyAssetCount", HeavyAssets.Num());
Report.SetArrayField("heavyAssets", HeavyAssets);

UE_LOGFMT(LogAngelscript, Log, "Audited morph targets on {} skeletal meshes; flagged {} over delta/count budgets or with empty morphs.", AuditedCount, HeavyAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
