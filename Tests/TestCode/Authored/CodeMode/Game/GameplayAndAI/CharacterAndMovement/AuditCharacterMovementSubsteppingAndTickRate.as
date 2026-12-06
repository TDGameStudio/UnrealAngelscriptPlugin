/**
 * @version v1
 * @summary Audit character movement substepping budgets, tick enablement, and tick intervals to catch disabled ticks or excessive simulation iterations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-movement-substepping-and-tick-rate
 */
/**
 * @begin audit-character-movement-substepping-and-tick-rate
 * @summary Inspects MaxSimulationTimeStep, MaxSimulationIterations, IsComponentTickEnabled, and PrimaryComponentTick.TickInterval across all characters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for movement substepping audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Findings;
int32 DisabledTickCount = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	bool bTickEnabled = MoveComp.IsComponentTickEnabled();
	float64 TickInterval = MoveComp.GetComponentTickInterval();
	float64 MaxTimeStep = MoveComp.MaxSimulationTimeStep;
	int32 MaxIterations = MoveComp.MaxSimulationIterations;

	if (!bTickEnabled)
	{
		DisabledTickCount += 1;
		if (!Char.IsHidden())
		{
			FJsonObject Issue;
			Issue.SetStringField("actor", Char.GetActorNameOrLabel());
			Issue.SetStringField("issue", "VisibleCharacterWithDisabledMovementTick");
			Findings.AddObject(Issue);
		}
	}

	if (MaxTimeStep < 0.01 || MaxTimeStep > 0.1)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "ExtremeMaxSimulationTimeStep");
		Issue.SetNumberField("maxSimulationTimeStep", MaxTimeStep);
		Findings.AddObject(Issue);
	}

	if (MaxIterations > 12 || MaxIterations < 1)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "OutOfBoundsMaxSimulationIterations");
		Issue.SetNumberField("maxSimulationIterations", MaxIterations);
		Findings.AddObject(Issue);
	}

	if (TickInterval > 0.05 && Char.IsPlayerControlled())
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("issue", "PlayerCharacterMovementTickThrottled");
		Issue.SetNumberField("tickInterval", TickInterval);
		Findings.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("disabledTickCount", DisabledTickCount);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

Log(f"Movement substepping audit scanned {Characters.Num()} characters ({DisabledTickCount} disabled ticks, {Findings.Num()} findings).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
