/**
 * @version v1
 * @summary Traverses ALevelInstance and APackedLevelActor parent hierarchies to flag deeply nested level assemblies exceeding depth budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-level-instance-nesting-depth-limits
 */
/**
 * @begin check-level-instance-nesting-depth-limits
 * @summary Queries ULevelInstanceSubsystem parent chains for every ALevelInstance in the current world and flags nesting depths above 3.
 * @topic CodeMode
 */
const int32 MaxAllowedNestingDepth = 3;

UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for level instance nesting depth audit.");
}

ULevelInstanceSubsystem Subsystem = ULevelInstanceSubsystem::Get(World);
if (Subsystem == nullptr)
{
	Throw("ULevelInstanceSubsystem is unavailable in the active world.");
}

TArray<ALevelInstance> LevelInstances;
GetAllActorsOfClass(LevelInstances);

int32 MaxObservedDepth = 0;
int32 ExceedingCount = 0;
FJsonArray DeepNestings;

for (int32 Index = 0; Index < LevelInstances.Num(); ++Index)
{
	ALevelInstance Instance = LevelInstances[Index];
	if (Instance == nullptr)
	{
		continue;
	}

	int32 Depth = 0;
	ALevelInstance Cursor = Subsystem.GetParentLevelInstance(Instance);
	while (Cursor != nullptr && Depth < 32)
	{
		Depth += 1;
		Cursor = Subsystem.GetParentLevelInstance(Cursor);
	}

	if (Depth > MaxObservedDepth)
	{
		MaxObservedDepth = Depth;
	}

	if (Depth > MaxAllowedNestingDepth)
	{
		ExceedingCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "{} is nested at depth {}, exceeding max budget {}.", Instance.GetActorNameOrLabel(), Depth, MaxAllowedNestingDepth);

		FJsonObject Entry;
		Entry.SetStringField("actor", Instance.GetActorNameOrLabel());
		Entry.SetStringField("className", FString::Format("{}", Instance.GetClass().GetName()));
		Entry.SetNumberField("nestingDepth", Depth);
		Entry.SetBoolField("isPackedLevelActor", Cast<APackedLevelActor>(Instance) != nullptr);
		DeepNestings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("levelInstanceCount", LevelInstances.Num());
Report.SetNumberField("maxAllowedNestingDepth", MaxAllowedNestingDepth);
Report.SetNumberField("maxObservedDepth", MaxObservedDepth);
Report.SetNumberField("exceedingDepthCount", ExceedingCount);
Report.SetArrayField("deepNestings", DeepNestings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} LevelInstances (max depth {}; {} exceed depth {}).", LevelInstances.Num(), MaxObservedDepth, ExceedingCount, MaxAllowedNestingDepth);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
