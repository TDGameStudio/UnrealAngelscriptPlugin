/**
 * @version v1
 * @summary Audits pressure plate actors by comparing live pawn overlap occupancy against their State:Pressed runtime tag.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-pressure-plate-ovlp-count-activated-st
 */
/**
 * @begin inspect-pressure-plate-ovlp-count-activated-st
 * @summary Checks each PressurePlate actor bounding box against live APawn positions to detect stuck-pressed or unresponsive plates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for pressure plate occupancy audit.");
}

TArray<AActor> Plates;
GetAllActorsOfClassWithTag(FName("PressurePlate"), Plates);

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 ConsistentCount = 0;
int32 DesyncCount = 0;
FJsonArray Desyncs;

for (int32 PlateIdx = 0; PlateIdx < Plates.Num(); ++PlateIdx)
{
	AActor Plate = Plates[PlateIdx];
	if (Plate == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Plate.GetActorBounds(false, Origin, Extent);
	FVector ExpandedExtent = Extent + FVector(30.0, 30.0, 120.0);

	int32 OverlappingPawns = 0;
	for (int32 PawnIdx = 0; PawnIdx < Pawns.Num(); ++PawnIdx)
	{
		APawn Pawn = Pawns[PawnIdx];
		if (Pawn == nullptr)
		{
			continue;
		}
		FVector PawnLoc = Pawn.GetActorLocation();
		if (FMath::Abs(PawnLoc.X - Origin.X) <= ExpandedExtent.X &&
			FMath::Abs(PawnLoc.Y - Origin.Y) <= ExpandedExtent.Y &&
			FMath::Abs(PawnLoc.Z - Origin.Z) <= ExpandedExtent.Z)
		{
			OverlappingPawns += 1;
		}
	}

	bool bTaggedPressed = Plate.ActorHasTag(FName("State:Pressed"));
	bool bMismatch = (bTaggedPressed && OverlappingPawns == 0) || (!bTaggedPressed && OverlappingPawns > 0);

	if (bMismatch)
	{
		DesyncCount += 1;
		FJsonObject Item;
		Item.SetStringField("pressurePlate", Plate.GetActorNameOrLabel());
		Item.SetBoolField("taggedPressed", bTaggedPressed);
		Item.SetNumberField("overlappingPawns", OverlappingPawns);
		Item.SetStringField("issue", bTaggedPressed ? "stuck-pressed-with-zero-occupants" : "unpressed-despite-pawn-standing-on-plate");
		Desyncs.AddObject(Item);
	}
	else
	{
		ConsistentCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalPressurePlates", Plates.Num());
Report.SetNumberField("consistentPlates", ConsistentCount);
Report.SetNumberField("desyncCount", DesyncCount);
Report.SetArrayField("desyncs", Desyncs);

UE_LOGFMT(LogAngelscript, Log, "Pressure plate state audit: {} occupancy/state mismatches across {} plates.", DesyncCount, Plates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
