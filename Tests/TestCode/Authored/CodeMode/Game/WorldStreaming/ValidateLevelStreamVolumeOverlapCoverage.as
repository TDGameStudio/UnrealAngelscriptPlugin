/**
 * @version v1
 * @summary Audits runtime ALevelStreamingVolume actors for disabled states, degenerate brush bounds, and active pawn overlap coverage.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LevelStreaming
 *
 * validate-level-stream-volume-overlap-coverage
 */
/**
 * @begin validate-level-stream-volume-overlap-coverage
 * @summary Checks every ALevelStreamingVolume against live APawn locations to detect disabled volumes, zero extents, or uncovered players.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for streaming volume overlap audit.");
}

TArray<ALevelStreamingVolume> Volumes;
GetAllActorsOfClass(Volumes);

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 ActiveVolumeCount = 0;
int32 DisabledVolumeCount = 0;
int32 PreVisOnlyCount = 0;
int32 DegenerateBoundsCount = 0;
int32 PawnsInsideAnyVolume = 0;
FJsonArray VolumeIssues;

for (int32 VolIdx = 0; VolIdx < Volumes.Num(); ++VolIdx)
{
	ALevelStreamingVolume Volume = Volumes[VolIdx];
	if (Volume == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Volume.GetActorBounds(false, Origin, Extent);

	FJsonArray Issues;
	if (Volume.IsHidden())
	{
		DisabledVolumeCount += 1;
		Issues.AddString("streaming-volume-hidden");
	}
	else
	{
		ActiveVolumeCount += 1;
	}

	if (Volume.ActorHasTag(FName("EditorPreVisOnly")))
	{
		PreVisOnlyCount += 1;
		Issues.AddString("editor-previs-only-in-runtime-world");
	}

	if (Extent.X < 10.0 || Extent.Y < 10.0 || Extent.Z < 10.0)
	{
		DegenerateBoundsCount += 1;
		Issues.AddString("degenerate-streaming-volume-bounds");
	}

	if (Issues.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("volume", Volume.GetActorNameOrLabel());
		Item.SetNumberField("extentX", Extent.X);
		Item.SetNumberField("extentY", Extent.Y);
		Item.SetNumberField("extentZ", Extent.Z);
		Item.SetArrayField("issues", Issues);
		VolumeIssues.AddObject(Item);
	}
}

for (int32 PawnIdx = 0; PawnIdx < Pawns.Num(); ++PawnIdx)
{
	APawn Pawn = Pawns[PawnIdx];
	if (Pawn == nullptr)
	{
		continue;
	}

	FVector PawnLoc = Pawn.GetActorLocation();
	bool bCovered = false;
	for (int32 VolIdx = 0; VolIdx < Volumes.Num(); ++VolIdx)
	{
		ALevelStreamingVolume Volume = Volumes[VolIdx];
		if (Volume == nullptr || Volume.IsHidden())
		{
			continue;
		}

		FVector Origin;
		FVector Extent;
		Volume.GetActorBounds(false, Origin, Extent);
		if (FMath::Abs(PawnLoc.X - Origin.X) <= Extent.X &&
			FMath::Abs(PawnLoc.Y - Origin.Y) <= Extent.Y &&
			FMath::Abs(PawnLoc.Z - Origin.Z) <= Extent.Z)
		{
			bCovered = true;
			break;
		}
	}

	if (bCovered)
	{
		PawnsInsideAnyVolume += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalStreamingVolumes", Volumes.Num());
Report.SetNumberField("activeVolumeCount", ActiveVolumeCount);
Report.SetNumberField("disabledVolumeCount", DisabledVolumeCount);
Report.SetNumberField("preVisOnlyCount", PreVisOnlyCount);
Report.SetNumberField("degenerateBoundsCount", DegenerateBoundsCount);
Report.SetNumberField("totalPawns", Pawns.Num());
Report.SetNumberField("pawnsCoveredByVolume", PawnsInsideAnyVolume);
Report.SetArrayField("volumeIssues", VolumeIssues);

UE_LOGFMT(LogAngelscript, Log, "Streaming volume audit: {} active volumes, {}/{} pawns covered, {} volume warnings.", ActiveVolumeCount, PawnsInsideAnyVolume, Pawns.Num(), VolumeIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
