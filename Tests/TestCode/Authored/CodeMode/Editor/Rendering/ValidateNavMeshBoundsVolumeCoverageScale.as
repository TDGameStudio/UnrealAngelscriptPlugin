/**
 * @version v1
 * @summary Audits NavMeshBoundsVolume actors for missing navigation coverage, tiny degenerate extents, or negative scale axes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-nav-mesh-bounds-volume-coverage-scale
 */
/**
 * @begin validate-nav-mesh-bounds-volume-coverage-scale
 * @summary Inspects all NavMeshBoundsVolume actors in the world for valid positive scale, minimum playable extent, and total coverage volume.
 * @topic CodeMode
 */
const float MinNavExtentCm = 50.0;

TArray<ANavMeshBoundsVolume> NavVolumes;
GetAllActorsOfClass(NavVolumes);

int32 NegativeScaleCount = 0;
int32 DegenerateCount = 0;
float TotalVolumeCubicMeters = 0.0;
FJsonArray Findings;

for (int32 Index = 0; Index < NavVolumes.Num(); ++Index)
{
	ANavMeshBoundsVolume NavVol = NavVolumes[Index];
	if (NavVol == nullptr)
	{
		continue;
	}

	FVector Scale = NavVol.GetActorScale3D();
	bool bNegativeScale = Scale.X < 0.0 || Scale.Y < 0.0 || Scale.Z < 0.0;

	FVector Origin;
	FVector Extent;
	NavVol.GetActorBounds(false, Origin, Extent);
	bool bTooSmall = Extent.X < MinNavExtentCm || Extent.Y < MinNavExtentCm || Extent.Z < MinNavExtentCm;

	float CubicMeters = (Extent.X * 2.0 * Extent.Y * 2.0 * Extent.Z * 2.0) / 1000000.0;
	TotalVolumeCubicMeters += CubicMeters;

	if (bNegativeScale)
	{
		NegativeScaleCount += 1;
	}
	if (bTooSmall)
	{
		DegenerateCount += 1;
	}

	if (bNegativeScale || bTooSmall)
	{
		FJsonObject Item;
		Item.SetStringField("actor", NavVol.GetActorNameOrLabel());
		Item.SetBoolField("hasNegativeScale", bNegativeScale);
		Item.SetBoolField("degenerateBounds", bTooSmall);
		Item.SetNumberField("cubicMeters", CubicMeters);
		Findings.AddObject(Item);
	}
}

if (NavVolumes.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "No NavMeshBoundsVolume actors found in the current world.");
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} NavMeshBoundsVolumes ({} m3 total, {} issues).", NavVolumes.Num(), TotalVolumeCubicMeters, Findings.Num());
}

FJsonObject Report;
Report.SetNumberField("navVolumeCount", NavVolumes.Num());
Report.SetNumberField("totalCoverageCubicMeters", TotalVolumeCubicMeters);
Report.SetNumberField("negativeScaleCount", NegativeScaleCount);
Report.SetNumberField("degenerateCount", DegenerateCount);
Report.SetArrayField("findings", Findings);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
