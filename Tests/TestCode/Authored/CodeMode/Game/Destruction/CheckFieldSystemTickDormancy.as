/**
 * @version v1
 * @summary Audits FieldSystem actors for unnecessary per-frame ticking after one-shot impulses or anchor initialization have completed.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-field-system-tick-dormancy
 */
/**
 * @begin check-field-system-tick-dormancy
 * @summary Inspects tick enablement and tick intervals on actors owning UFieldSystemComponent instances to catch idle ticking field volumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FieldSystem tick hygiene audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 FieldActorCount = 0;
int32 TickingFieldActors = 0;
FJsonArray TickingActors;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UFieldSystemComponent> FieldComps;
	Actor.GetComponentsByClass(FieldComps);
	if (FieldComps.Num() == 0)
	{
		continue;
	}

	FieldActorCount++;
	bool bActorTicks = Actor.IsActorTickEnabled();
	float32 TickInterval = FieldComps[0].GetComponentTickInterval();

	if (bActorTicks && TickInterval <= 0.0f)
	{
		TickingFieldActors++;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("fieldComponentCount", FieldComps.Num());
		Item.SetNumberField("tickInterval", TickInterval);
		Item.SetBoolField("hidden", Actor.IsHidden());
		TickingActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("fieldActorCount", FieldActorCount);
Report.SetNumberField("unthrottledTickingActors", TickingFieldActors);
Report.SetArrayField("tickingActors", TickingActors);

if (TickingFieldActors > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} FieldSystem actors ticking every frame with zero tick interval.", TickingFieldActors);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} FieldSystem actors with clean tick dormancy hygiene.", FieldActorCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
