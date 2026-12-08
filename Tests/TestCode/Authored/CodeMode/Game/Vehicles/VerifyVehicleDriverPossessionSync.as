/**
 * @version v1
 * @summary Verifies PlayerController possession consistency when driving vehicles so seated driver pawns are not simultaneously possessed or ticking movement.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:Gameplay
 *
 * verify-vehicle-driver-possession-sync
 */
/**
 * @begin verify-vehicle-driver-possession-sync
 * @summary Cross-checks every PlayerController possessing a Vehicle or Mount pawn against attached ACharacter riders to catch dual possession or active walking movement inside seats.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vehicle driver possession sync audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 VehicleDriversAudited = 0;
FJsonArray PossessionAnomalies;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	APlayerController PC = Controllers[i];
	if (PC == nullptr)
	{
		continue;
	}

	APawn Controlled = PC.GetPawn();
	if (Controlled == nullptr)
	{
		continue;
	}

	if (!Controlled.ActorHasTag(FName("Vehicle")) && !Controlled.ActorHasTag(FName("Mount")))
	{
		continue;
	}

	VehicleDriversAudited += 1;
	TArray<AActor> AllWorldActors;
	GetAllActorsOfClass(AllWorldActors);
	TArray<AActor> Attached;
	for (int32 wi = 0; wi < AllWorldActors.Num(); ++wi)
	{
		if (AllWorldActors[wi] != nullptr && AllWorldActors[wi].GetAttachParentActor() == Controlled)
		{
			Attached.Add(AllWorldActors[wi]);
		}
	}

	int32 AttachedCharacterCount = 0;
	for (int32 a = 0; a < Attached.Num(); ++a)
	{
		ACharacter Rider = Cast<ACharacter>(Attached[a]);
		if (Rider == nullptr)
		{
			continue;
		}
		AttachedCharacterCount += 1;

		bool bRiderStillHasController = (Rider.GetController() != nullptr);
		UCharacterMovementComponent MoveComp = Rider.GetCharacterMovement();
		bool bRiderMovementStillWalking = (MoveComp != nullptr && MoveComp.IsActive() && MoveComp.MovementMode != EMovementMode::MOVE_None);

		if (bRiderStillHasController || bRiderMovementStillWalking)
		{
			FJsonObject Entry;
			Entry.SetStringField("playerController", PC.GetActorNameOrLabel());
			Entry.SetStringField("vehicle", Controlled.GetActorNameOrLabel());
			Entry.SetStringField("riderCharacter", Rider.GetActorNameOrLabel());
			Entry.SetBoolField("riderStillHasController", bRiderStillHasController);
			Entry.SetBoolField("riderMovementStillActive", bRiderMovementStillWalking);
			PossessionAnomalies.AddObject(Entry);
		}
	}

	if (AttachedCharacterCount == 0)
	{
		FJsonObject GhostEntry;
		GhostEntry.SetStringField("playerController", PC.GetActorNameOrLabel());
		GhostEntry.SetStringField("vehicle", Controlled.GetActorNameOrLabel());
		GhostEntry.SetStringField("issue", "PossessedVehicleWithoutAttachedRider");
		PossessionAnomalies.AddObject(GhostEntry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("vehicleDriversAudited", VehicleDriversAudited);
Report.SetNumberField("anomalyCount", PossessionAnomalies.Num());
Report.SetArrayField("anomalies", PossessionAnomalies);

if (PossessionAnomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Vehicle driver possession audit found {} sync issues across {} active drivers.", PossessionAnomalies.Num(), VehicleDriversAudited);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Vehicle driver controller possession sync audit passed across {} driven vehicles.", VehicleDriversAudited);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
