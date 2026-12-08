/**
 * @version v1
 * @summary Audits NavMeshBoundsVolume coverage against active AI pawn locations to detect agents operating outside baked bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * verify-nav-mesh-bounds-coverage
 */
/**
 * @begin verify-nav-mesh-bounds-coverage
 * @summary Compares every AI-controlled pawn position against all ANavMeshBoundsVolume axis-aligned bounds in the world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for NavMeshBoundsVolume coverage audit.");
}

TArray<ANavMeshBoundsVolume> NavVolumes;
GetAllActorsOfClass(NavVolumes);

TArray<FVector> VolMinList;
TArray<FVector> VolMaxList;
for (int32 VolIdx = 0; VolIdx < NavVolumes.Num(); ++VolIdx)
{
	ANavMeshBoundsVolume Vol = NavVolumes[VolIdx];
	if (Vol == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	VolMinList.Add(Origin - Extent);
	VolMaxList.Add(Origin + Extent);
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray OutOfBoundsAgents;
int32 InsideCount = 0;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AAIController AI = Controllers[Idx];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	APawn Pawn = AI.GetPawn();
	FVector Pos = Pawn.GetActorLocation();
	bool bInsideAny = false;

	for (int32 VolIdx = 0; VolIdx < VolMinList.Num(); ++VolIdx)
	{
		FVector MinPt = VolMinList[VolIdx];
		FVector MaxPt = VolMaxList[VolIdx];
		if (Pos.X >= MinPt.X && Pos.X <= MaxPt.X &&
			Pos.Y >= MinPt.Y && Pos.Y <= MaxPt.Y &&
			Pos.Z >= MinPt.Z && Pos.Z <= MaxPt.Z)
		{
			bInsideAny = true;
			break;
		}
	}

	if (!bInsideAny)
	{
		FJsonObject Entry;
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetNumberField("x", Pos.X);
		Entry.SetNumberField("y", Pos.Y);
		Entry.SetNumberField("z", Pos.Z);
		OutOfBoundsAgents.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "AI pawn {} is outside all {} NavMeshBoundsVolumes.", Pawn.GetActorNameOrLabel(), VolMinList.Num());
	}
	else
	{
		InsideCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("navBoundsVolumeCount", NavVolumes.Num());
Report.SetNumberField("agentsInsideBounds", InsideCount);
Report.SetNumberField("agentsOutsideBounds", OutOfBoundsAgents.Num());
Report.SetArrayField("outOfBoundsAgents", OutOfBoundsAgents);

UE_LOGFMT(LogAngelscript, Log, "NavMeshBoundsVolume coverage: {} AI pawns outside {} volumes.", OutOfBoundsAgents.Num(), NavVolumes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
