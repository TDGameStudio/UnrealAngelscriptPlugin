/**
 * @version v1
 * @summary Inspect the FTickTaskManager registry to histogram all registered FTickFunction entries across ETickingGroup phases.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-tick-task-manager-group-distribution
 */
/**
 * @begin inspect-tick-task-manager-group-distribution
 * @summary Queries FTickTaskManager registered tick functions, buckets enabled and disabled counts by ETickingGroup, and flags overloaded groups.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for FTickTaskManager group distribution inspection.");
}

auto TickFunctions = TickGraph::GetRegisteredTickFunctions(World);
TMap<FString, int32> EnabledByGroup;
TMap<FString, int32> DisabledByGroup;
int32 TotalEnabled = 0;
int32 TotalDisabled = 0;

for (int32 Idx = 0; Idx < TickFunctions.Num(); ++Idx)
{
	auto Fn = TickFunctions[Idx];
	FString GroupName = FString::Format("{}", Fn.TickGroup);
	if (Fn.bTickEnabled)
	{
		TotalEnabled += 1;
		if (EnabledByGroup.Contains(GroupName))
		{
			EnabledByGroup[GroupName] = EnabledByGroup[GroupName] + 1;
		}
		else
		{
			EnabledByGroup.Add(GroupName, 1);
		}
	}
	else
	{
		TotalDisabled += 1;
		if (DisabledByGroup.Contains(GroupName))
		{
			DisabledByGroup[GroupName] = DisabledByGroup[GroupName] + 1;
		}
		else
		{
			DisabledByGroup.Add(GroupName, 1);
		}
	}
}

FJsonArray GroupHistogram;
for (auto& __Pair : EnabledByGroup)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	FJsonObject Bucket;
	Bucket.SetStringField("tickGroup", Key);
	Bucket.SetNumberField("enabledCount", Value);
	int32 DisCount = DisabledByGroup.Contains(Key) ? DisabledByGroup[Key] : 0;
	Bucket.SetNumberField("disabledCount", DisCount);
	Bucket.SetBoolField("overBudget", Value > 500);
	GroupHistogram.AddObject(Bucket);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalRegistered", TickFunctions.Num());
Report.SetNumberField("totalEnabled", TotalEnabled);
Report.SetNumberField("totalDisabled", TotalDisabled);
Report.SetArrayField("groupHistogram", GroupHistogram);

UE_LOGFMT(LogAngelscript, Log, "FTickTaskManager distribution: {} enabled, {} disabled across {} tick groups.", TotalEnabled, TotalDisabled, EnabledByGroup.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
