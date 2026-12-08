/**
 * @version v1
 * @summary Detects UMassRepresentationSubsystem ISM-to-Actor switching spikes that cause game-thread spawn/despawn hitches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassCrowd
 *
 * detect-mass-representation-switching-spikes
 */
/**
 * @begin detect-mass-representation-switching-spikes
 * @summary Reads UMassRepresentationSubsystem per-frame representation transition counters and flags thrashing between Actor and ISM modes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass representation switching audit.");
}

UMassRepresentationSubsystem RepSubsystem = MassCrowdDebug::GetRepresentationSubsystem(World);
if (RepSubsystem == nullptr)
{
	Throw("UMassRepresentationSubsystem is not active in the current world.");
}

TArray<FMassRepresentationSwitchStats> SwitchStats;
MassCrowdDebug::GetRepresentationSwitchStats(RepSubsystem, SwitchStats);

const int32 MaxSwitchesPerSecond = 60;
int32 TotalActorSpawns = 0;
int32 TotalISMTransitions = 0;
FJsonArray ThrashingTemplates;

for (int32 Index = 0; Index < SwitchStats.Num(); ++Index)
{
	FMassRepresentationSwitchStats Entry = SwitchStats[Index];
	TotalActorSpawns += Entry.HighResActorSpawnsLastSec + Entry.LowResActorSpawnsLastSec;
	TotalISMTransitions += Entry.TransitionsToISMLastSec;

	int32 CombinedSwitches = Entry.HighResActorSpawnsLastSec + Entry.LowResActorSpawnsLastSec + Entry.TransitionsToISMLastSec;
	if (CombinedSwitches > MaxSwitchesPerSecond)
	{
		FJsonObject Item;
		Item.SetStringField("templateName", Entry.TemplateName);
		Item.SetNumberField("highResSpawnsLastSec", Entry.HighResActorSpawnsLastSec);
		Item.SetNumberField("lowResSpawnsLastSec", Entry.LowResActorSpawnsLastSec);
		Item.SetNumberField("toISMTransitionsLastSec", Entry.TransitionsToISMLastSec);
		Item.SetNumberField("combinedSwitches", CombinedSwitches);
		ThrashingTemplates.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Mass representation template {} switched {} times/sec.", Entry.TemplateName, CombinedSwitches);
	}
}

FJsonObject Report;
Report.SetNumberField("templateCount", SwitchStats.Num());
Report.SetNumberField("totalActorSpawnsLastSec", TotalActorSpawns);
Report.SetNumberField("totalISMTransitionsLastSec", TotalISMTransitions);
Report.SetNumberField("thrashingTemplateCount", ThrashingTemplates.Num());
Report.SetArrayField("thrashingTemplates", ThrashingTemplates);

UE_LOGFMT(LogAngelscript, Log, "Mass representation switch audit: {} actor spawns, {} ISM transitions, {} thrashing.", TotalActorSpawns, TotalISMTransitions, ThrashingTemplates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
