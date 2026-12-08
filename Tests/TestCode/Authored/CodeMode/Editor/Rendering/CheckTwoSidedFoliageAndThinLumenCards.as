/**
 * @version v1
 * @summary Audits two-sided foliage and thin cloth static meshes for missing two-sided distance field baking that darkens Lumen Surface Cache cards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-two-sided-foliage-and-thin-lumen-cards
 */
/**
 * @begin check-two-sided-foliage-and-thin-lumen-cards
 * @summary Cross-references static meshes using two-sided materials against FMeshBuildSettings bGenerateDistanceFieldAsIfTwoSided.
 * @topic CodeMode
 */
TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StaticMesh")), MeshAssets);

FJsonArray MissingTwoSidedSdf;
int32 TwoSidedMeshCount = 0;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", MeshAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UStaticMesh StaticMesh = Cast<UStaticMesh>(MeshAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	bool bUsesTwoSidedMaterial = false;
	FString MatchedMaterial = "None";
	int32 MatCount = StaticMesh.GetStaticMaterials().Num();
	for (int32 SlotIdx = 0; SlotIdx < MatCount; ++SlotIdx)
	{
		UMaterialInterface MatInterface = StaticMesh.GetMaterial(SlotIdx);
		if (MatInterface == nullptr)
		{
			continue;
		}
		UMaterial BaseMat = MatInterface.GetMaterial();
		if (BaseMat != nullptr && BaseMat.TwoSided)
		{
			bUsesTwoSidedMaterial = true;
			MatchedMaterial = MatInterface.GetPathName();
			break;
		}
	}

	if (!bUsesTwoSidedMaterial)
	{
		continue;
	}

	TwoSidedMeshCount += 1;
	FMeshSourceModelSettings SourceSettings = MeshAudit::GetSourceModelSettings(StaticMesh, 0);
	if (!SourceSettings.bGenerateDistanceFieldAsIfTwoSided)
	{
		FJsonObject Entry;
		Entry.SetStringField("meshPath", StaticMesh.GetPathName());
		Entry.SetStringField("twoSidedMaterial", MatchedMaterial);
		Entry.SetNumberField("distanceFieldResolutionScale", SourceSettings.DistanceFieldResolutionScale);
		MissingTwoSidedSdf.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("twoSidedMeshesFound", TwoSidedMeshCount);
Report.SetNumberField("missingTwoSidedSdfCount", MissingTwoSidedSdf.Num());
Report.SetArrayField("missingTwoSidedSdf", MissingTwoSidedSdf);

if (MissingTwoSidedSdf.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} two-sided static meshes without bGenerateDistanceFieldAsIfTwoSided enabled.", MissingTwoSidedSdf.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} two-sided static meshes are configured for two-sided distance field baking.", TwoSidedMeshCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
