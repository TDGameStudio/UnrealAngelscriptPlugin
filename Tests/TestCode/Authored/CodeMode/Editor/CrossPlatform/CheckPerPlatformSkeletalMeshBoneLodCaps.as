/**
 * @version v1
 * @summary Audits SkeletalMesh per-platform MinLOD and active GPU skinning bone counts per section against Mobile ES3.1 and Switch limits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-per-platform-skeletal-mesh-bone-lod-caps
 */
/**
 * @begin check-per-platform-skeletal-mesh-bone-lod-caps
 * @summary Inspects /Game/Characters SkeletalMeshes to verify Mobile MinLOD sections stay within 75 active bones per chunk and 4 max bone influences per vertex.
 * @topic CodeMode
 */
TArray<FAssetData> CharAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Characters", CharAssets, true);

const int32 MobileMaxBonesPerChunk = 75;
const int32 MobileMaxBoneInfluences = 4;
int32 MeshesChecked = 0;
int32 OverBoneChunkCount = 0;
int32 OverInfluenceCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < CharAssets.Num(); ++Index)
{
	FAssetData Asset = CharAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"SkeletalMesh")
	{
		continue;
	}

	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(Asset.GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	MeshesChecked += 1;
	int32 MobileMinLod = PlatformOverrideAudit::GetPerPlatformInt(SkelMesh, "MinLOD", "Mobile");
	int32 MaxBonesInSection = 0;
	int32 MaxInfluences = 0;
	AnimAudit::GetLodSkinningLimits(SkelMesh, MobileMinLod, MaxBonesInSection, MaxInfluences);

	bool bOverBones = MaxBonesInSection > MobileMaxBonesPerChunk;
	bool bOverInfluences = MaxInfluences > MobileMaxBoneInfluences;

	if (bOverBones)
	{
		OverBoneChunkCount += 1;
	}
	if (bOverInfluences)
	{
		OverInfluenceCount += 1;
	}

	if (bOverBones || bOverInfluences)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", f"{Asset.PackageName}");
		Hit.SetNumberField("mobileMinLod", MobileMinLod);
		Hit.SetNumberField("maxBonesInSection", MaxBonesInSection);
		Hit.SetNumberField("maxBoneInfluences", MaxInfluences);
		Hit.SetNumberField("boneChunkLimit", MobileMaxBonesPerChunk);
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("skeletalMeshesChecked", MeshesChecked);
Report.SetNumberField("overBoneChunkCount", OverBoneChunkCount);
Report.SetNumberField("overInfluenceCount", OverInfluenceCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	Warning(f"Mobile skeletal skinning audit flagged {Violations.Num()} meshes exceeding {MobileMaxBonesPerChunk} bones/chunk or {MobileMaxBoneInfluences} influences.");
}
else
{
	Log(f"Mobile skeletal skinning audit passed across {MeshesChecked} SkeletalMeshes.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
