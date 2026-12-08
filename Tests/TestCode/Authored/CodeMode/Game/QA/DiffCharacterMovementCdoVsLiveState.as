/**
 * @version v1
 * @summary Diff live UCharacterMovementComponent runtime properties against their class CDO archetype via Reflection::DiffAgainstArchetype to detect unintended tuning drift.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * diff-character-movement-cdo-vs-live-state
 */
/**
 * @begin diff-character-movement-cdo-vs-live-state
 * @summary Inspects every ACharacter's UCharacterMovementComponent against its archetype defaults via Reflection::DiffAgainstArchetype and reports drifted properties.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for CharacterMovement CDO diff audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray DriftReports;
int32 DriftedCharacters = 0;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr || CharActor.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = CharActor.CharacterMovement;
	TArray<FString> DiffLines;
	Reflection::DiffAgainstArchetype(MoveComp, DiffLines);

	if (DiffLines.Num() > 0)
	{
		DriftedCharacters += 1;
		FJsonArray DiffJson;
		for (int32 DiffIdx = 0; DiffIdx < DiffLines.Num(); ++DiffIdx)
		{
			DiffJson.AddString(DiffLines[DiffIdx]);
		}

		FJsonObject Entry;
		Entry.SetStringField("character", CharActor.GetActorNameOrLabel());
		Entry.SetNumberField("maxWalkSpeed", MoveComp.MaxWalkSpeed);
		Entry.SetNumberField("gravityScale", MoveComp.GravityScale);
		Entry.SetNumberField("diffCount", DiffLines.Num());
		Entry.SetArrayField("diffs", DiffJson);
		DriftReports.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("driftedCharacterCount", DriftedCharacters);
Report.SetArrayField("drifts", DriftReports);

UE_LOGFMT(LogAngelscript, Log, "CharacterMovement CDO diff audited {} characters ({} with runtime property drift).", Characters.Num(), DriftedCharacters);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
