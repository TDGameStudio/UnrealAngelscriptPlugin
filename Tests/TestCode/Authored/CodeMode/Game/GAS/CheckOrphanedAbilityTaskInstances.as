/**
 * @version v1
 * @summary Audits live UAbilityTask instances whose owning UGameplayAbility has ended or become pending-kill.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GAS
 * @topic Cap:RuntimeDeepDebug
 *
 * check-orphaned-ability-task-instances
 */
/**
 * @begin check-orphaned-ability-task-instances
 * @summary Scans UGameplayTasksComponent and GUObjectArray for active UAbilityTask subclasses (WaitGameplayEvent, WaitDelay, PlayMontageAndWait) leaked past ability end.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for orphaned UAbilityTask audit.");
}

TArray<FGASAbilityTaskSnapshot> Tasks;
GASDebug::EnumerateActiveAbilityTasks(World, Tasks);

const float32 StaleTaskAgeSec = 60.0f;
int32 OrphanedCount = 0;
int32 StaleActiveCount = 0;
TMap<FString, int32> OrphanByClass;
FJsonArray FlaggedTasks;

for (int32 i = 0; i < Tasks.Num(); ++i)
{
	FGASAbilityTaskSnapshot Task = Tasks[i];
	bool bOwnerMissing = (!Task.bHasValidOwningAbility);
	bool bOwnerEnded = (Task.bHasValidOwningAbility && !Task.bOwningAbilityIsActive);
	bool bTaskTickingAfterFinish = (Task.TaskStateName == "Finished" && Task.bIsTickingTask);
	bool bLongLivedSuspect = (Task.ActiveDurationSec > StaleTaskAgeSec && !Task.bIsPassiveAbility);

	if (bOwnerMissing || bOwnerEnded || bTaskTickingAfterFinish || bLongLivedSuspect)
	{
		if (bOwnerMissing || bOwnerEnded)
		{
			OrphanedCount += 1;
			int32 Prev = 0;
			if (OrphanByClass.Contains(Task.TaskClassName))
			{
				Prev = OrphanByClass[Task.TaskClassName];
			}
			OrphanByClass.Add(Task.TaskClassName, Prev + 1);
		}
		if (bLongLivedSuspect)
		{
			StaleActiveCount += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("taskName", Task.TaskObjectName);
		Entry.SetStringField("taskClass", Task.TaskClassName);
		Entry.SetStringField("ownerActor", Task.OwnerActorLabel);
		Entry.SetStringField("abilityClass", Task.OwningAbilityClassName);
		Entry.SetStringField("taskState", Task.TaskStateName);
		Entry.SetNumberField("activeDurationSec", Task.ActiveDurationSec);
		Entry.SetBoolField("ownerMissing", bOwnerMissing);
		Entry.SetBoolField("ownerEnded", bOwnerEnded);
		Entry.SetBoolField("tickingAfterFinish", bTaskTickingAfterFinish);
		FlaggedTasks.AddObject(Entry);
	}
}

FJsonObject ClassHistogram;
for (auto& __Pair : OrphanByClass)
{
	auto ClassName = __Pair.Key;
	auto Count = __Pair.Value;
	ClassHistogram.SetNumberField(ClassName, Count);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalActiveAbilityTasks", Tasks.Num());
Report.SetNumberField("orphanedTaskCount", OrphanedCount);
Report.SetNumberField("staleActiveTaskCount", StaleActiveCount);
Report.SetObjectField("orphanByClass", ClassHistogram);
Report.SetArrayField("flaggedTasks", FlaggedTasks);

if (FlaggedTasks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AbilityTask audit detected {} orphaned and {} stale tasks out of {} live UAbilityTasks.", OrphanedCount, StaleActiveCount, Tasks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AbilityTask audit passed with zero orphans across {} live UAbilityTasks.", Tasks.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
