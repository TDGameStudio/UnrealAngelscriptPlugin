/**
 * @version v1
 * @summary Audits WaterZone coverage over all WaterBody actors, render target VRAM resolution, and overlapping zone priority conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WaterSystem
 *
 * check-water-zone-extent-tile-resolution
 */
/**
 * @begin check-water-zone-extent-tile-resolution
 * @summary Validates that every WaterBody lies inside an AWaterZone, checks WaterInfoTexture render target resolution budgets, and detects tied OverlapPriority pairs.
 * @topic CodeMode
 */
TArray<AWaterZone> WaterZones;
WaterSystem::GetAllWaterZones(WaterZones);

TArray<AWaterBody> WaterBodies;
WaterSystem::GetAllWaterBodies(WaterBodies);

TArray<FVector> ZoneOrigins;
TArray<FVector> ZoneExtents;
TArray<int32> ZonePriorities;
int32 HighResTargetCount = 0;
FJsonArray ZoneSummaries;

for (int32 Index = 0; Index < WaterZones.Num(); ++Index)
{
	AWaterZone Zone = WaterZones[Index];
	if (Zone == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Zone.GetActorBounds(false, Origin, Extent);
	int32 ResX = WaterSystem::GetWaterZoneRenderTargetWidth(Zone);
	int32 ResY = WaterSystem::GetWaterZoneRenderTargetHeight(Zone);
	int32 Priority = WaterSystem::GetWaterZoneOverlapPriority(Zone);
	float TessPercent = WaterSystem::GetWaterZoneTessellationPercent(Zone);

	ZoneOrigins.Add(Origin);
	ZoneExtents.Add(Extent);
	ZonePriorities.Add(Priority);

	bool bOverBudgetRes = ResX > 2048 || ResY > 2048;
	if (bOverBudgetRes)
	{
		HighResTargetCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("zone", Zone.GetActorNameOrLabel());
	Entry.SetNumberField("renderTargetWidth", ResX);
	Entry.SetNumberField("renderTargetHeight", ResY);
	Entry.SetNumberField("overlapPriority", Priority);
	Entry.SetNumberField("tessellationPercent", TessPercent);
	Entry.SetBoolField("exceedsResolutionBudget", bOverBudgetRes);
	ZoneSummaries.AddObject(Entry);
}

int32 OrphanWaterBodies = 0;
FJsonArray OrphanNames;
for (int32 BodyIdx = 0; BodyIdx < WaterBodies.Num(); ++BodyIdx)
{
	AWaterBody Body = WaterBodies[BodyIdx];
	if (Body == nullptr)
	{
		continue;
	}
	FVector Pos = Body.GetActorLocation();
	bool bCovered = false;
	for (int32 ZoneIdx = 0; ZoneIdx < ZoneOrigins.Num(); ++ZoneIdx)
	{
		FVector Delta = Pos - ZoneOrigins[ZoneIdx];
		if (FMath::Abs(Delta.X) <= ZoneExtents[ZoneIdx].X && FMath::Abs(Delta.Y) <= ZoneExtents[ZoneIdx].Y)
		{
			bCovered = true;
			break;
		}
	}
	if (!bCovered)
	{
		OrphanWaterBodies += 1;
		OrphanNames.AddString(Body.GetActorNameOrLabel());
	}
}

int32 PriorityConflictPairs = 0;
for (int32 FirstIdx = 0; FirstIdx < ZoneOrigins.Num(); ++FirstIdx)
{
	for (int32 SecondIdx = FirstIdx + 1; SecondIdx < ZoneOrigins.Num(); ++SecondIdx)
	{
		FVector Delta = ZoneOrigins[FirstIdx] - ZoneOrigins[SecondIdx];
		bool bOverlaps = FMath::Abs(Delta.X) <= (ZoneExtents[FirstIdx].X + ZoneExtents[SecondIdx].X)
			&& FMath::Abs(Delta.Y) <= (ZoneExtents[FirstIdx].Y + ZoneExtents[SecondIdx].Y);
		if (bOverlaps && ZonePriorities[FirstIdx] == ZonePriorities[SecondIdx])
		{
			PriorityConflictPairs += 1;
		}
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} WaterZones covering {} WaterBodies: {} orphans, {} high-res targets, {} priority ties.", WaterZones.Num(), WaterBodies.Num(), OrphanWaterBodies, HighResTargetCount, PriorityConflictPairs);

FJsonObject Report;
Report.SetNumberField("waterZoneCount", WaterZones.Num());
Report.SetNumberField("waterBodyCount", WaterBodies.Num());
Report.SetNumberField("orphanWaterBodyCount", OrphanWaterBodies);
Report.SetNumberField("highResTargetCount", HighResTargetCount);
Report.SetNumberField("priorityConflictPairs", PriorityConflictPairs);
Report.SetArrayField("orphanWaterBodies", OrphanNames);
Report.SetArrayField("zones", ZoneSummaries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
