/**
 * @version v1
 * @summary Compares resettable interactive environment actors against their archetype defaults after checkpoint resets to catch stale runtime state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * validate-inter-actor-reset-baseline-consist
 */
/**
 * @begin validate-inter-actor-reset-baseline-consist
 * @summary Calls Reflection::DiffAgainstArchetype on ResettableInteractive actors to detect lingering modified properties that failed to reset.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for interactive actor reset consistency audit.");
}

TArray<AActor> Resettables;
GetAllActorsOfClassWithTag(FName("ResettableInteractive"), Resettables);

int32 CleanCount = 0;
int32 DirtyCount = 0;
FJsonArray DirtyActors;

for (int32 Idx = 0; Idx < Resettables.Num(); ++Idx)
{
	AActor Actor = Resettables[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<FString> DiffProps;
	Reflection::DiffAgainstArchetype(Actor, DiffProps);

	if (DiffProps.Num() == 0)
	{
		CleanCount += 1;
	}
	else
	{
		DirtyCount += 1;
		FJsonArray PropsJson;
		for (int32 PropIdx = 0; PropIdx < DiffProps.Num(); ++PropIdx)
		{
			PropsJson.AddString(DiffProps[PropIdx]);
		}

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
		Item.SetNumberField("dirtyPropertyCount", DiffProps.Num());
		Item.SetArrayField("dirtyProperties", PropsJson);
		DirtyActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalResettableActors", Resettables.Num());
Report.SetNumberField("cleanResetCount", CleanCount);
Report.SetNumberField("dirtyActorCount", DirtyCount);
Report.SetArrayField("dirtyActors", DirtyActors);

UE_LOGFMT(LogAngelscript, Log, "Interactive reset consistency audit: {} of {} resettable actors retain non-default state.", DirtyCount, Resettables.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
