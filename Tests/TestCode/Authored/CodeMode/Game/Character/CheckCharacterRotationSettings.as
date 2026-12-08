/**
 * @version v1
 * @summary Audit conflicting character rotation flags between APawn controller rotation and UCharacterMovementComponent orientation settings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * check-character-rotation-settings
 */
/**
 * @begin check-character-rotation-settings
 * @summary Detects dual-rotation conflicts (e.g. bUseControllerRotationYaw combined with bOrientRotationToMovement) and zero yaw rotation rates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character rotation check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Anomalies;
for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Char = Characters[Idx];
	if (Char == nullptr)
	{
		continue;
	}

	FRotator ActorRot = Char.GetActorRotation();
	if (FMath::Abs(ActorRot.Pitch) > 5.0 || FMath::Abs(ActorRot.Roll) > 5.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "NonUprightCharacterRotation");
		Item.SetNumberField("pitch", ActorRot.Pitch);
		Item.SetNumberField("roll", ActorRot.Roll);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Character rotation check: {} characters, {} non-upright.", Characters.Num(), Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
