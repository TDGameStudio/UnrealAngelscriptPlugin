/**
 * @version v1
 * @summary Inspect active FRootMotionSourceGroup stacks on live characters via Clang auto-bind to detect stuck, expired, or conflicting root motion sources.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CharacterMovement
 *
 * inspect-character-root-motion
 */
/**
 * @begin inspect-character-root-motion
 * @summary Queries UCharacterMovementComponent::CurrentRootMotion internals and flags characters with stacked or stalled root motion sources.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for root motion source audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray ActiveEntries;
FJsonArray StuckSources;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	TArray<FRootMotionSourceSnapshot> Sources;
	MovementDebug::GetActiveRootMotionSources(MoveComp, Sources);
	if (Sources.Num() == 0)
	{
		continue;
	}

	FJsonObject CharInfo;
	CharInfo.SetStringField("actor", Char.GetActorNameOrLabel());
	CharInfo.SetNumberField("activeSourceCount", Sources.Num());
	CharInfo.SetBoolField("hasAnimRootMotion", MoveComp.HasAnimRootMotion());
	ActiveEntries.AddObject(CharInfo);

	for (int32 SrcIdx = 0; SrcIdx < Sources.Num(); ++SrcIdx)
	{
		FRootMotionSourceSnapshot Src = Sources[SrcIdx];
		bool bOverdue = Src.Duration > 0.0 && Src.CurrentTime > Src.Duration + 0.25;
		bool bInfiniteZeroForce = Src.Duration < 0.0 && Src.Priority >= 10;

		if (bOverdue || bInfiniteZeroForce || Sources.Num() >= 4)
		{
			FJsonObject Issue;
			Issue.SetStringField("actor", Char.GetActorNameOrLabel());
			Issue.SetStringField("sourceName", FString::Format("{}", Src.InstanceName));
			Issue.SetNumberField("priority", Src.Priority);
			Issue.SetNumberField("currentTime", Src.CurrentTime);
			Issue.SetNumberField("duration", Src.Duration);
			Issue.SetBoolField("overdue", bOverdue);
			StuckSources.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("charactersWithRootMotion", ActiveEntries.Num());
Report.SetNumberField("anomalyCount", StuckSources.Num());
Report.SetArrayField("activeRootMotionCharacters", ActiveEntries);
Report.SetArrayField("anomalies", StuckSources);

UE_LOGFMT(LogAngelscript, Log, "Root motion audit found {} active characters and {} source anomalies.", ActiveEntries.Num(), StuckSources.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
