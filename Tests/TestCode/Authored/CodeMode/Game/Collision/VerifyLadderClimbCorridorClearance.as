/**
 * @version v1
 * @summary Sweeps a climbing capsule along the front face of ladder volumes to verify unobstructed vertical climb corridors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-ladder-climb-corridor-clearance
 */
/**
 * @begin verify-ladder-climb-corridor-clearance
 * @summary Performs vertical capsule sweeps offset in front of LadderVolume actors from base to top dismount height.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for ladder climb corridor audit.");
}

TArray<AActor> Ladders;
GetAllActorsOfClassWithTag(FName("LadderVolume"), Ladders);

const float32 ClimberRadius = 36.0f;
const float32 ClimberHalfHeight = 88.0f;
const float64 FrontOffsetCm = 52.0;
FCollisionShape ClimberCapsule = FCollisionShape::MakeCapsule(ClimberRadius, ClimberHalfHeight);

int32 ClearLadders = 0;
int32 BlockedLadders = 0;
FJsonArray Obstructions;

for (int32 Index = 0; Index < Ladders.Num(); ++Index)
{
	AActor Ladder = Ladders[Index];
	if (Ladder == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Ladder.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	FVector Origin = Prims[0].GetBoundsOrigin();
	FVector Extent = Prims[0].GetBoundsExtent();
	FVector FrontNormal = Ladder.GetActorRotation().Vector().GetSafeNormal();

	FVector Start = FVector(Origin.X, Origin.Y, Origin.Z - Extent.Z + float64(ClimberHalfHeight)) + FrontNormal * FrontOffsetCm;
	FVector End = FVector(Origin.X, Origin.Y, Origin.Z + Extent.Z + float64(ClimberHalfHeight)) + FrontNormal * FrontOffsetCm;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Ladder);

	FHitResult Hit;
	bool bBlocked = World.SweepSingleByChannel(
		Hit,
		Start,
		End,
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		ClimberCapsule,
		Params
	);

	if (bBlocked)
	{
		BlockedLadders += 1;
		FJsonObject Item;
		Item.SetStringField("ladder", Ladder.GetActorNameOrLabel());
		Item.SetNumberField("blockedHeightCm", Hit.Distance);
		Item.SetStringField("blocker", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
		Obstructions.AddObject(Item);
	}
	else
	{
		ClearLadders += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("laddersAudited", Ladders.Num());
Report.SetNumberField("clearLadders", ClearLadders);
Report.SetNumberField("blockedLadders", BlockedLadders);
Report.SetArrayField("obstructions", Obstructions);

UE_LOGFMT(LogAngelscript, Log, "Ladder climb corridor audit: {} clear, {} blocked.", ClearLadders, BlockedLadders);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
