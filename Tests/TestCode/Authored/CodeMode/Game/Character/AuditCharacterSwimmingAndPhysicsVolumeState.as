/**
 * @version v1
 * @summary Audit swimming characters and water physics volume consistency including buoyancy, swim speed, and braking parameters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-swimming-and-physics-volume-state
 */
/**
 * @begin audit-character-swimming-and-physics-volume-state
 * @summary Inspects characters in MOVE_Swimming or inside water APhysicsVolumes and flags mismatched water-volume flags or zero buoyancy/swim speed.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for swimming and physics volume audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Swimmers;
FJsonArray Issues;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	APhysicsVolume Volume = MoveComp.GetPhysicsVolume();
	bool bInWaterVolume = Volume != nullptr && Volume.bWaterVolume;
	bool bIsSwimming = MoveComp.IsSwimming();

	if (bIsSwimming || bInWaterVolume)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Char.GetActorNameOrLabel());
		Entry.SetBoolField("isSwimming", bIsSwimming);
		Entry.SetBoolField("inWaterVolume", bInWaterVolume);
		Entry.SetNumberField("buoyancy", MoveComp.Buoyancy);
		Entry.SetNumberField("maxSwimSpeed", MoveComp.MaxSwimSpeed);
		Entry.SetNumberField("brakingDecelerationSwimming", MoveComp.BrakingDecelerationSwimming);
		Swimmers.AddObject(Entry);
	}

	if (bIsSwimming && !bInWaterVolume)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "SwimmingModeOutsideWaterPhysicsVolume");
		Issues.AddObject(Issue);
	}
	else if (!bIsSwimming && bInWaterVolume && MoveComp.CanEverSwim())
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "InsideWaterVolumeButNotSwimming");
		Issue.SetStringField("movementMode", f"{MoveComp.MovementMode}");
		Issues.AddObject(Issue);
	}

	if (bIsSwimming && (MoveComp.MaxSwimSpeed <= 0.0 || MoveComp.Buoyancy <= 0.0))
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "InvalidSwimSpeedOrBuoyancy");
		Issue.SetNumberField("maxSwimSpeed", MoveComp.MaxSwimSpeed);
		Issue.SetNumberField("buoyancy", MoveComp.Buoyancy);
		Issues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("swimmerOrWaterCount", Swimmers.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("swimmers", Swimmers);
Report.SetArrayField("issues", Issues);

Log(f"Swimming audit inspected {Characters.Num()} characters ({Swimmers.Num()} in water/swimming, {Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
