/**
 * @version v1
 * @summary Audit character gravity scale, jump velocity, analytical jump apex height, and air control parameters across live characters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-gravity-and-jump-tuning
 */
/**
 * @begin audit-character-gravity-and-jump-tuning
 * @summary Computes analytical jump height from GravityScale and JumpZVelocity and flags zero/inverted gravity or out-of-range air control settings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for gravity and jump tuning audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

float64 BaseGravityZ = 980.0;
FJsonArray Findings;
FJsonArray Telemetry;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	float64 GravityScale = MoveComp.GravityScale;
	float64 JumpZ = MoveComp.JumpZVelocity;
	float64 AirControl = MoveComp.AirControl;
	int32 MaxJumps = Char.JumpMaxCount;

	float64 EffectiveG = BaseGravityZ * GravityScale;
	float64 EstimatedApexCm = EffectiveG > 1.0 ? (JumpZ * JumpZ) / (2.0 * EffectiveG) : -1.0;

	FJsonObject Row;
	Row.SetStringField("actor", Char.GetActorNameOrLabel());
	Row.SetNumberField("gravityScale", GravityScale);
	Row.SetNumberField("jumpZVelocity", JumpZ);
	Row.SetNumberField("estimatedJumpApexCm", EstimatedApexCm);
	Row.SetNumberField("airControl", AirControl);
	Row.SetNumberField("jumpMaxCount", MaxJumps);
	Telemetry.AddObject(Row);

	if (GravityScale <= 0.0)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "ZeroOrInvertedGravityScale");
		Issue.SetNumberField("gravityScale", GravityScale);
		Findings.AddObject(Issue);
	}
	else if (JumpZ > 0.0 && EstimatedApexCm > 1500.0)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "ExcessiveJumpApexHeight");
		Issue.SetNumberField("estimatedJumpApexCm", EstimatedApexCm);
		Findings.AddObject(Issue);
	}

	if (AirControl < 0.0 || AirControl > 1.0)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "AirControlOutOfUnitRange");
		Issue.SetNumberField("airControl", AirControl);
		Findings.AddObject(Issue);
	}

	if (MaxJumps <= 0 && JumpZ > 0.0)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "JumpVelocitySetWithZeroJumpMaxCount");
		Findings.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);
Report.SetArrayField("telemetry", Telemetry);

Log(f"Gravity and jump audit scanned {Characters.Num()} characters and flagged {Findings.Num()} tuning issues.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
