/**
 * @version v1
 * @summary Tunes Mesh Distance Field resolution scale and two-sided generation flags on SourceModel(0) for Lumen GI and shadow quality.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * configure-distance-field-resolution-scale
 */
/**
 * @begin configure-distance-field-resolution-scale
 * @summary Adjusts FMeshBuildSettings::DistanceFieldResolutionScale and bGenerateDistanceFieldAsIfTwoSided based on thin-wall geometry bounds and folder conventions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray TunedMeshes;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr || StaticMesh.GetNumSourceModels() == 0)
	{
		continue;
	}

	AuditedCount += 1;
	FString AssetPath = StaticMesh.GetPathName();
	FVector Extent = StaticMesh.GetBounds().BoxExtent;
	float MinAxis = FMath::Min(Extent.X, FMath::Min(Extent.Y, Extent.Z));
	float MaxAxis = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z));
	bool bThinShell = MaxAxis > 100.0 && MinAxis < 12.0;
	bool bIsFoliage = AssetPath.Contains("/Foliage/");

	float DesiredScale = 1.0;
	if (bIsFoliage)
	{
		DesiredScale = 0.0;
	}
	else if (bThinShell)
	{
		DesiredScale = 2.0;
	}

	FMeshBuildSettings& BuildSettings = StaticMesh.GetSourceModel(0).BuildSettings;
	bool bDesiredTwoSided = bThinShell && !bIsFoliage;

	if (FMath::Abs(BuildSettings.DistanceFieldResolutionScale - DesiredScale) > 0.01 || BuildSettings.bGenerateDistanceFieldAsIfTwoSided != bDesiredTwoSided)
	{
		StaticMesh.Modify();
		BuildSettings.DistanceFieldResolutionScale = DesiredScale;
		BuildSettings.bGenerateDistanceFieldAsIfTwoSided = bDesiredTwoSided;
		StaticMesh.Build(false);
		StaticMesh.PostEditChange();

		FJsonObject Item;
		Item.SetStringField("asset", AssetPath);
		Item.SetNumberField("distanceFieldScale", DesiredScale);
		Item.SetBoolField("twoSidedDistanceField", bDesiredTwoSided);
		Item.SetBoolField("thinShellDetected", bThinShell);
		TunedMeshes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("tunedCount", TunedMeshes.Num());
Report.SetArrayField("tunedMeshes", TunedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Tuned Mesh Distance Field settings on {} of {} environment static meshes.", TunedMeshes.Num(), AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
