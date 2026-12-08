/**
 * @version v1
 * @summary Audits MetaHuman face skeletal mesh morph target counts, LOD retention, and degenerate near-zero vertex deltas.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MetaHumanRigLogic
 *
 * check-mh-face-morph-target-vertex-deltas
 */
/**
 * @begin check-mh-face-morph-target-vertex-deltas
 * @summary Inspects MetaHuman face USkeletalMesh assets to detect excessive morph target counts, unstripped low-LOD morphs, and empty delta channels.
 * @topic CodeMode
 */
int32 MaxMorphTargetCount = 750;
int32 MaxMorphDeltaLodIndex = 2;
float32 MinDeltaThresholdCm = 0.0005f;

TArray<FAssetData> SkelMeshAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("SkeletalMesh")), SkelMeshAssets);

FJsonArray MorphFindings;
int32 InspectedFaceMeshes = 0;

for (int32 Index = 0; Index < SkelMeshAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", SkelMeshAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/") || (!PackageStr.Contains("Face") && !PackageStr.Contains("MetaHuman")))
	{
		continue;
	}

	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(SkelMeshAssets[Index].GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	InspectedFaceMeshes += 1;
	int32 MorphCount = MetaHumanAudit::GetMorphTargetCount(SkelMesh);
	int32 EmptyDeltaMorphs = MetaHumanAudit::CountDegenerateMorphTargets(SkelMesh, MinDeltaThresholdCm);
	int32 HighestLodWithMorphs = MetaHumanAudit::GetHighestLodWithMorphDeltas(SkelMesh);

	if (MorphCount > MaxMorphTargetCount || EmptyDeltaMorphs > 0 || HighestLodWithMorphs > MaxMorphDeltaLodIndex)
	{
		FJsonObject Entry;
		Entry.SetStringField("meshPath", SkelMesh.GetPathName());
		Entry.SetNumberField("morphTargetCount", MorphCount);
		Entry.SetNumberField("emptyDeltaMorphCount", EmptyDeltaMorphs);
		Entry.SetNumberField("highestLodWithMorphs", HighestLodWithMorphs);
		MorphFindings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFaceMeshes", InspectedFaceMeshes);
Report.SetNumberField("maxMorphTargetCount", MaxMorphTargetCount);
Report.SetNumberField("maxMorphDeltaLodIndex", MaxMorphDeltaLodIndex);
Report.SetNumberField("findingCount", MorphFindings.Num());
Report.SetArrayField("morphFindings", MorphFindings);

if (MorphFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "MetaHuman morph target audit flagged {} face meshes with budget, LOD retention, or empty delta issues.", MorphFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} MetaHuman face meshes with clean morph target budgets and LOD stripping.", InspectedFaceMeshes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
