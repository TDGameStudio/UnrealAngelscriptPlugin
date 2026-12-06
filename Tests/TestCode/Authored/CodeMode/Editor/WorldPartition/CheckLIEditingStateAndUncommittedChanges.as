/**
 * @version v1
 * @summary Detects ALevelInstance actors left in active Edit mode or carrying uncommitted dirty sublevel packages prior to save or submission.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-li-editing-state-and-uncommitted-changes
 */
/**
 * @begin check-li-editing-state-and-uncommitted-changes
 * @summary Queries ULevelInstanceSubsystem editing and dirty state across all ALevelInstance actors to gate pre-submit level hygiene.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for LevelInstance editing state audit.");
}

ULevelInstanceSubsystem Subsystem = ULevelInstanceSubsystem::Get(World);
if (Subsystem == nullptr)
{
	Throw("ULevelInstanceSubsystem is unavailable in the active world.");
}

TArray<ALevelInstance> LevelInstances;
GetAllActorsOfClass(LevelInstances);

int32 ActiveEditCount = 0;
int32 DirtySublevelCount = 0;
FJsonArray OpenEdits;

for (int32 Index = 0; Index < LevelInstances.Num(); ++Index)
{
	ALevelInstance Instance = LevelInstances[Index];
	if (Instance == nullptr)
	{
		continue;
	}

	bool bIsEditing = Subsystem.IsEditingLevelInstance(Instance);
	bool bHasDirty = Subsystem.IsEditingLevelInstanceDirty(Instance);

	if (bIsEditing)
	{
		ActiveEditCount += 1;
	}
	if (bHasDirty)
	{
		DirtySublevelCount += 1;
	}

	if (bIsEditing || bHasDirty)
	{
		Warning(f"LevelInstance {Instance.GetActorNameOrLabel()} is still in Edit mode (dirty={bHasDirty}); commit or discard before saving.");

		FJsonObject Entry;
		Entry.SetStringField("actor", Instance.GetActorNameOrLabel());
		Entry.SetStringField("worldAssetPackage", Instance.GetWorldAssetPackage());
		Entry.SetBoolField("isEditing", bIsEditing);
		Entry.SetBoolField("hasUncommittedDirtyChanges", bHasDirty);
		OpenEdits.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("levelInstanceCount", LevelInstances.Num());
Report.SetNumberField("activeEditCount", ActiveEditCount);
Report.SetNumberField("dirtySublevelCount", DirtySublevelCount);
Report.SetArrayField("openEdits", OpenEdits);

if (OpenEdits.Num() > 0)
{
	Warning(f"Pre-submit block: {ActiveEditCount} LevelInstances remain in Edit mode ({DirtySublevelCount} with uncommitted changes).");
}
else
{
	Log(f"Verified all {LevelInstances.Num()} LevelInstances are committed and closed for editing.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
