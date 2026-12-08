/**
 * @version v1
 * @summary Audits LocalFogVolume overlap stacks, radial extinction density, and oversized volume footprints.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:LightingBake
 *
 * inspect-local-fog-volume-density-budget
 */
/**
 * @begin inspect-local-fog-volume-density-budget
 * @summary Scans all ALocalFogVolume actors for overlapping clusters exceeding four volumes and extreme radial or height fog extinction values.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TArray<AActor> FogVolumes;
TArray<FVector> Centers;
TArray<FVector> Extents;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}
	if (Actor.GetClass().GetName().Contains("LocalFogVolume"))
	{
		FVector Origin;
		FVector Extent;
		Actor.GetActorBounds(false, Origin, Extent);
		FogVolumes.Add(Actor);
		Centers.Add(Origin);
		Extents.Add(Extent);
	}
}

int32 HighOverlapCount = 0;
int32 ExtremeDensityCount = 0;
FJsonArray FlaggedEntries;

for (int32 FirstIdx = 0; FirstIdx < FogVolumes.Num(); ++FirstIdx)
{
	int32 OverlapPeers = 0;
	for (int32 SecondIdx = 0; SecondIdx < FogVolumes.Num(); ++SecondIdx)
	{
		if (FirstIdx == SecondIdx)
		{
			continue;
		}
		FVector Delta = Centers[FirstIdx] - Centers[SecondIdx];
		if (FMath::Abs(Delta.X) <= (Extents[FirstIdx].X + Extents[SecondIdx].X) &&
			FMath::Abs(Delta.Y) <= (Extents[FirstIdx].Y + Extents[SecondIdx].Y) &&
			FMath::Abs(Delta.Z) <= (Extents[FirstIdx].Z + Extents[SecondIdx].Z))
		{
			OverlapPeers += 1;
		}
	}

	float RadialExtinction = Reflection::GetEditorPropertyFloat(FogVolumes[FirstIdx], "LocalFogVolumeVolume.RadialFogExtinction");
	float HeightExtinction = Reflection::GetEditorPropertyFloat(FogVolumes[FirstIdx], "LocalFogVolumeVolume.HeightFogExtinction");
	bool bHighOverlap = OverlapPeers >= 4;
	bool bExtremeDensity = RadialExtinction > 1.5f || HeightExtinction > 1.5f;

	if (bHighOverlap)
	{
		HighOverlapCount += 1;
	}
	if (bExtremeDensity)
	{
		ExtremeDensityCount += 1;
	}

	if (bHighOverlap || bExtremeDensity)
	{
		FJsonObject Item;
		Item.SetStringField("actor", FogVolumes[FirstIdx].GetActorNameOrLabel());
		Item.SetNumberField("overlapPeers", OverlapPeers);
		Item.SetNumberField("radialExtinction", RadialExtinction);
		Item.SetNumberField("heightExtinction", HeightExtinction);
		FlaggedEntries.AddObject(Item);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} LocalFogVolume actors: {} heavy overlaps, {} extreme extinction.", FogVolumes.Num(), HighOverlapCount, ExtremeDensityCount);

FJsonObject Report;
Report.SetNumberField("localFogVolumeCount", FogVolumes.Num());
Report.SetNumberField("highOverlapCount", HighOverlapCount);
Report.SetNumberField("extremeDensityCount", ExtremeDensityCount);
Report.SetArrayField("flaggedVolumes", FlaggedEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
