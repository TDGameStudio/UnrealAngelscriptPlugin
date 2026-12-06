/**
 * @version v1
 * @summary Audit conflicting character rotation flags between APawn controller rotation and UCharacterMovementComponent orientation settings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-rotation-and-orient-settings
 */
/**
 * @begin audit-character-rotation-and-orient-settings
 * @summary Detects dual-rotation conflicts (e.g. bUseControllerRotationYaw combined with bOrientRotationToMovement) and zero yaw rotation rates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character rotation flag audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Conflicts;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	bool bCtrlYaw = Char.bUseControllerRotationYaw;
	bool bOrientToMove = MoveComp.bOrientRotationToMovement;
	bool bUseCtrlDesired = MoveComp.bUseControllerDesiredRotation;
	FRotator RotRate = MoveComp.RotationRate;

	if (bCtrlYaw && bOrientToMove)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Char.GetActorNameOrLabel());
		Entry.SetStringField("conflict", "ControllerYawAndOrientToMovementBothEnabled");
		Conflicts.AddObject(Entry);
	}

	if (bOrientToMove && bUseCtrlDesired)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Char.GetActorNameOrLabel());
		Entry.SetStringField("conflict", "OrientToMovementAndControllerDesiredBothEnabled");
		Conflicts.AddObject(Entry);
	}

	if ((bOrientToMove || bUseCtrlDesired) && RotRate.Yaw <= 0.0)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Char.GetActorNameOrLabel());
		Entry.SetStringField("conflict", "OrientationEnabledWithNonPositiveYawRate");
		Entry.SetNumberField("rotationRateYaw", RotRate.Yaw);
		Conflicts.AddObject(Entry);
	}

	if (Char.bUseControllerRotationRoll)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Char.GetActorNameOrLabel());
		Entry.SetStringField("conflict", "UnexpectedControllerRollRotationEnabled");
		Conflicts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("conflictCount", Conflicts.Num());
Report.SetArrayField("conflicts", Conflicts);

Log(f"Character rotation audit inspected {Characters.Num()} characters ({Conflicts.Num()} conflicts).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
