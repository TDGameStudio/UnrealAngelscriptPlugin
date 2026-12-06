/**
 * @version v1
 * @summary Audit all live ACharacter instances for anomalous EMovementMode states and summarize per-mode distributions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-movement-mode-anomalies
 */
/**
 * @begin audit-character-movement-mode-anomalies
 * @summary Inspects UCharacterMovementComponent::MovementMode across all characters and flags disabled, stalled-falling, or unexpected flying/swimming states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for movement mode audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

TMap<FString, int32> ModeHistogram;
FJsonArray Anomalies;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	if (MoveComp == nullptr)
	{
		FJsonObject Missing;
		Missing.SetStringField("actor", Char.GetActorNameOrLabel());
		Missing.SetStringField("issue", "MissingCharacterMovementComponent");
		Anomalies.AddObject(Missing);
		continue;
	}

	EMovementMode Mode = MoveComp.MovementMode;
	FString ModeName = f"{Mode}";
	if (ModeHistogram.Contains(ModeName))
	{
		ModeHistogram[ModeName] = ModeHistogram[ModeName] + 1;
	}
	else
	{
		ModeHistogram.Add(ModeName, 1);
	}

	FVector Vel = MoveComp.Velocity;
	if (Mode == EMovementMode::MOVE_None && !Char.IsHidden())
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("mode", ModeName);
		Item.SetStringField("issue", "VisibleCharacterInMoveNone");
		Anomalies.AddObject(Item);
	}
	else if (Mode == EMovementMode::MOVE_Falling && Math::Abs(Vel.Z) < 1.0 && MoveComp.GravityScale > 0.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("mode", ModeName);
		Item.SetNumberField("velocityZ", Vel.Z);
		Item.SetStringField("issue", "FallingWithNearZeroVerticalVelocity");
		Anomalies.AddObject(Item);
	}
	else if (Mode == EMovementMode::MOVE_Flying && !MoveComp.IsFlying())
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("mode", ModeName);
		Item.SetStringField("issue", "InconsistentFlyingState");
		Anomalies.AddObject(Item);
	}
	else if (Mode == EMovementMode::MOVE_Custom && MoveComp.CustomMovementMode == 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("mode", ModeName);
		Item.SetStringField("issue", "CustomModeWithZeroSubMode");
		Anomalies.AddObject(Item);
	}
}

FJsonObject HistogramJson;
for (auto Key, auto Value : ModeHistogram)
{
	HistogramJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetObjectField("modeHistogram", HistogramJson);
Report.SetArrayField("anomalies", Anomalies);

Log(f"Audited {Characters.Num()} characters; found {Anomalies.Num()} movement mode anomalies.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
