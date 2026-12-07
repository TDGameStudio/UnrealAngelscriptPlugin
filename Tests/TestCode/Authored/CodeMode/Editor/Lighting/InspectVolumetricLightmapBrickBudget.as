/**
 * @version v1
 * @summary Estimates Volumetric Lightmap brick density and memory truncation risk across importance volumes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LightingBake
 *
 * inspect-volumetric-lightmap-brick-budget
 */
/**
 * @begin inspect-volumetric-lightmap-brick-budget
 * @summary Evaluates VolumetricLightmapDetailCellSize and VolumetricLightmapMaximumBrickMemoryMb against LightmassImportanceVolume volume to forecast brick cap truncation.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world for Volumetric Lightmap brick audit.");
}

AWorldSettings Settings = World.GetWorldSettings();
float DetailCellSizeCm = LightingBake::GetVolumetricLightmapDetailCellSize(Settings);
float MaxBrickMemoryMb = LightingBake::GetVolumetricLightmapMaxBrickMemoryMb(Settings);
float SphericalHarmonicSmoothing = LightingBake::GetVolumetricLightmapSphericalHarmonicSmoothing(Settings);

TArray<ALightmassImportanceVolume> Volumes;
GetAllActorsOfClass(Volumes);

float TotalImportanceVolumeCm3 = 0.0f;
for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	ALightmassImportanceVolume Vol = Volumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}
	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	TotalImportanceVolumeCm3 += (Extent.X * 2.0f) * (Extent.Y * 2.0f) * (Extent.Z * 2.0f);
}

float SafeCell = FMath::Max(10.0f, DetailCellSizeCm);
float BrickSpanCm = SafeCell * 4.0f;
float BrickVolumeCm3 = BrickSpanCm * BrickSpanCm * BrickSpanCm;
float EstimatedPeakBricks = TotalImportanceVolumeCm3 / FMath::Max(1.0f, BrickVolumeCm3);
float EstimatedSurfaceBricks = EstimatedPeakBricks * 0.15f;
float EstimatedMemoryMb = (EstimatedSurfaceBricks * 2500.0f) / (1024.0f * 1024.0f);
bool bAtRiskOfTruncation = EstimatedMemoryMb > MaxBrickMemoryMb;

if (bAtRiskOfTruncation)
{
	Warning(f"Volumetric Lightmap estimate ({EstimatedMemoryMb} MB) exceeds cap ({MaxBrickMemoryMb} MB); dynamic GI quality will truncate.");
}
else
{
	Log(f"Volumetric Lightmap brick estimate: {EstimatedMemoryMb} MB / {MaxBrickMemoryMb} MB cap (cell size {DetailCellSizeCm} cm).");
}

FJsonObject Report;
Report.SetNumberField("detailCellSizeCm", DetailCellSizeCm);
Report.SetNumberField("maxBrickMemoryMb", MaxBrickMemoryMb);
Report.SetNumberField("sphericalHarmonicSmoothing", SphericalHarmonicSmoothing);
Report.SetNumberField("importanceVolumeCount", Volumes.Num());
Report.SetNumberField("estimatedSurfaceBricks", EstimatedSurfaceBricks);
Report.SetNumberField("estimatedMemoryMb", EstimatedMemoryMb);
Report.SetBoolField("atRiskOfTruncation", bAtRiskOfTruncation);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
