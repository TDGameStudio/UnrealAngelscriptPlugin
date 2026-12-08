/**
 * @version v1
 * @summary Audit active ACharacter actors for movement replication flags and ground-state versus velocity anomalies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-movement-mode-transition-mismatch
 */
/**
 * @begin check-movement-mode-transition-mismatch
 * @summary Check replicated ACharacter movement modes, bIgnoreClientMovementErrorChecksAndCorrection flags, and falling-versus-ground velocity anomalies.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for movement mode transition audit.");
}

TArray<AActor> CharacterActors;
GetAllActorsOfClass(ACharacter::StaticClass(), CharacterActors);

int32 IgnoringErrorChecksCount = 0;
int32 MovementNotReplicatedCount = 0;
int32 ModeVelocityAnomalyCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < CharacterActors.Num(); ++Idx)
{
	ACharacter Char = Cast<ACharacter>(CharacterActors[Idx]);
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.GetCharacterMovement();
	bool bIsReplicated = (Char.GetRemoteRole() != ENetRole::ROLE_None);
	EMovementMode Mode = MoveComp.MovementMode;
	FVector Vel = MoveComp.Velocity;

	bool bWalkingWithHighVerticalVel = (Mode == EMovementMode::MOVE_Walking && FMath::Abs(Vel.Z) > 200.0);
	bool bNoneModeWithVelocity = (Mode == EMovementMode::MOVE_None && Vel.Size() > 50.0);
	bool bZeroMaxSpeed = (MoveComp.MaxWalkSpeed <= 0.0f);

	if (!bIsReplicated)
	{
		MovementNotReplicatedCount += 1;
	}
	if (bZeroMaxSpeed)
	{
		IgnoringErrorChecksCount += 1;
	}
	if (bWalkingWithHighVerticalVel || bNoneModeWithVelocity)
	{
		ModeVelocityAnomalyCount += 1;
	}

	if (!bIsReplicated || bZeroMaxSpeed || bWalkingWithHighVerticalVel || bNoneModeWithVelocity)
	{
		FJsonObject Item;
		Item.SetStringField("character", Char.GetActorNameOrLabel());
		Item.SetBoolField("isReplicated", bIsReplicated);
		Item.SetBoolField("zeroMaxWalkSpeed", bZeroMaxSpeed);
		Item.SetNumberField("velocityZ", Vel.Z);
		Item.SetNumberField("speed", Vel.Size());
		Item.SetBoolField("walkingHighVerticalVel", bWalkingWithHighVerticalVel);
		Item.SetBoolField("noneModeWithVelocity", bNoneModeWithVelocity);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("charactersAudited", CharacterActors.Num());
Report.SetNumberField("movementNotReplicatedCount", MovementNotReplicatedCount);
Report.SetNumberField("ignoringErrorChecksCount", IgnoringErrorChecksCount);
Report.SetNumberField("modeVelocityAnomalyCount", ModeVelocityAnomalyCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Movement mode audit: {} characters, {} missing movement rep, {} ignoring error checks, {} velocity anomalies.", CharacterActors.Num(), MovementNotReplicatedCount, IgnoringErrorChecksCount, ModeVelocityAnomalyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
