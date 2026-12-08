/**
 * @version v1
 * @summary Audits active Chaos FieldSystem components to enforce per-frame transient, construction, and persistent buffer field command budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosFieldSystem
 *
 * check-field-system-command-budgets
 */
/**
 * @begin check-field-system-command-budgets
 * @summary Counts UFieldSystemComponent instances and sums queued Chaos transient and persistent field commands against solver limits.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos FieldSystem budget audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 FieldComponents = 0;
int32 TotalTransientCommands = 0;
int32 TotalPersistentCommands = 0;
int32 TotalConstructionCommands = 0;
int32 OverBudgetComponents = 0;
int32 MaxCommandsPerComponent = 16;
FJsonArray HeavyFields;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UFieldSystemComponent> FieldComps;
	Actor.GetComponentsByClass(FieldComps);
	for (int32 CompIdx = 0; CompIdx < FieldComps.Num(); ++CompIdx)
	{
		UFieldSystemComponent FieldComp = FieldComps[CompIdx];
		if (FieldComp == nullptr)
		{
			continue;
		}

		FieldComponents++;
		FChaosFieldComponentStats Stats = ChaosFieldDebug::GetComponentFieldStats(FieldComp);
		TotalTransientCommands += Stats.TransientCommandCount;
		TotalPersistentCommands += Stats.PersistentCommandCount;
		TotalConstructionCommands += Stats.ConstructionCommandCount;

		int32 Combined = Stats.TransientCommandCount + Stats.PersistentCommandCount + Stats.ConstructionCommandCount;
		if (Combined > MaxCommandsPerComponent)
		{
			OverBudgetComponents++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", FieldComp.GetName()));
			Item.SetNumberField("transientCommands", Stats.TransientCommandCount);
			Item.SetNumberField("persistentCommands", Stats.PersistentCommandCount);
			Item.SetNumberField("constructionCommands", Stats.ConstructionCommandCount);
			HeavyFields.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("fieldComponentCount", FieldComponents);
Report.SetNumberField("totalTransientCommands", TotalTransientCommands);
Report.SetNumberField("totalPersistentCommands", TotalPersistentCommands);
Report.SetNumberField("totalConstructionCommands", TotalConstructionCommands);
Report.SetNumberField("overBudgetComponents", OverBudgetComponents);
Report.SetArrayField("heavyFields", HeavyFields);

if (OverBudgetComponents > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} FieldSystem components exceeding {} queued Chaos field commands.", OverBudgetComponents, MaxCommandsPerComponent);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} FieldSystem components (transient={}, persistent={}).", FieldComponents, TotalTransientCommands, TotalPersistentCommands);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
