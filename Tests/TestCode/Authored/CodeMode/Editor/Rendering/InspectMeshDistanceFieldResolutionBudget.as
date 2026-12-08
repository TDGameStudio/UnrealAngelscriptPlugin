/**
 * @version v1
 * @summary Audits static mesh distance field resolution scales across project assets to detect SDF atlas memory waste and underscaled architecture.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-mesh-distance-field-resolution-budget
 */
/**
 * @begin inspect-mesh-distance-field-resolution-budget
 * @summary Inspects UStaticMesh LOD0 BuildSettings DistanceFieldResolutionScale and flags meshes above 2.0 or zero-scaled large architectural assets.
 * @topic CodeMode
 */
float32 MaxRecommendedSdfScale = 2.0f;
float32 LargeMeshRadiusCm = 200.0f;

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StaticMesh")), MeshAssets);

FJsonArray OverscaledMeshes;
FJsonArray ZeroScaleLargeMeshes;
int32 InspectedCount = 0;
float32 PeakSdfScale = 0.0f;
FString PeakScaleAsset = "None";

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

	InspectedCount += 1;
	FMeshSourceModelSettings SourceSettings = MeshAudit::GetSourceModelSettings(StaticMesh, 0);
	float32 SdfScale = SourceSettings.DistanceFieldResolutionScale;
	FBoxSphereBounds MeshBounds = StaticMesh.GetBounds();
	float32 BoundsRadius = MeshBounds.SphereRadius;

	if (SdfScale > PeakSdfScale)
	{
		PeakSdfScale = SdfScale;
		PeakScaleAsset = StaticMesh.GetPathName();
	}

	if (SdfScale > MaxRecommendedSdfScale)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", StaticMesh.GetPathName());
		Entry.SetNumberField("distanceFieldResolutionScale", SdfScale);
		Entry.SetNumberField("boundsRadiusCm", BoundsRadius);
		OverscaledMeshes.AddObject(Entry);
	}
	else if (SdfScale <= 0.0f && BoundsRadius >= LargeMeshRadiusCm)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", StaticMesh.GetPathName());
		Entry.SetNumberField("distanceFieldResolutionScale", SdfScale);
		Entry.SetNumberField("boundsRadiusCm", BoundsRadius);
		ZeroScaleLargeMeshes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedStaticMeshes", InspectedCount);
Report.SetNumberField("maxRecommendedSdfScale", MaxRecommendedSdfScale);
Report.SetNumberField("peakSdfScale", PeakSdfScale);
Report.SetStringField("peakScaleAsset", PeakScaleAsset);
Report.SetNumberField("overscaledCount", OverscaledMeshes.Num());
Report.SetNumberField("zeroScaleLargeCount", ZeroScaleLargeMeshes.Num());
Report.SetArrayField("overscaledMeshes", OverscaledMeshes);
Report.SetArrayField("zeroScaleLargeMeshes", ZeroScaleLargeMeshes);

if (OverscaledMeshes.Num() > 0 || ZeroScaleLargeMeshes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "SDF audit flagged {} overscaled meshes and {} large meshes with zero SDF scale.", OverscaledMeshes.Num(), ZeroScaleLargeMeshes.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} static meshes passed the Distance Field resolution scale audit.", InspectedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
