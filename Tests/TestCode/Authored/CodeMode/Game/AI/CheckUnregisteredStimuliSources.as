/**
 * @version v1
 * @summary Audits player and combat pawns for missing AIPerceptionStimuliSourceComponents that prevent AI senses from detecting them.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIPerception
 *
 * check-unregistered-stimuli-sources
 */
/**
 * @begin check-unregistered-stimuli-sources
 * @summary Checks all runtime APawn actors for an attached UAIPerceptionStimuliSourceComponent and reports invisible combat targets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stimuli source audit.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

FJsonArray MissingSources;
int32 RegisteredCount = 0;

for (int32 Index = 0; Index < Pawns.Num(); ++Index)
{
	APawn Pawn = Pawns[Index];
	if (Pawn == nullptr || Pawn.IsHidden())
	{
		continue;
	}

	TArray<UAIPerceptionStimuliSourceComponent> Sources;
	Pawn.GetComponentsByClass(Sources);

	if (Sources.Num() == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetStringField("class", Pawn.GetClass().GetName().ToString());
		Entry.SetBoolField("isPlayerControlled", Pawn.IsPlayerControlled());
		MissingSources.AddObject(Entry);
		if (Pawn.IsPlayerControlled())
		{
			UE_LOGFMT(LogAngelscript, Warning, "Player pawn {} has no UAIPerceptionStimuliSourceComponent.", Pawn.GetActorNameOrLabel());
		}
	}
	else
	{
		RegisteredCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalPawns", Pawns.Num());
Report.SetNumberField("withStimuliSource", RegisteredCount);
Report.SetNumberField("missingStimuliSourceCount", MissingSources.Num());
Report.SetArrayField("missingSources", MissingSources);

UE_LOGFMT(LogAngelscript, Log, "AIPerception stimuli source audit: {}/{} pawns have stimuli source components.", RegisteredCount, Pawns.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
