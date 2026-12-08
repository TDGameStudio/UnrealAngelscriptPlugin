/**
 * @version v1
 * @summary Validates that every ALevelInstance actor references a valid, existing WorldAsset map package in the Asset Registry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-li-world-asset-missing-or-unloaded
 */
/**
 * @begin check-li-world-asset-missing-or-unloaded
 * @summary Checks WorldAsset soft references on all ALevelInstance actors against the Asset Registry and flags missing, empty, or unloaded sublevels.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for LevelInstance WorldAsset audit.");
}

ULevelInstanceSubsystem Subsystem = ULevelInstanceSubsystem::Get(World);
TArray<ALevelInstance> LevelInstances;
GetAllActorsOfClass(LevelInstances);

int32 MissingAssetCount = 0;
int32 UnloadedCount = 0;
FJsonArray BrokenInstances;

for (int32 Index = 0; Index < LevelInstances.Num(); ++Index)
{
	ALevelInstance Instance = LevelInstances[Index];
	if (Instance == nullptr)
	{
		continue;
	}

	FString WorldAssetPath = Instance.GetWorldAssetPackage();
	bool bEmptyPath = WorldAssetPath.IsEmpty();
	bool bExists = !bEmptyPath && UEditorAssetSubsystem::Get().DoesAssetExist(WorldAssetPath);
	bool bLoaded = Subsystem != nullptr && Subsystem.IsLoaded(Instance);

	if (!bLoaded)
	{
		UnloadedCount += 1;
	}

	if (bEmptyPath || !bExists)
	{
		MissingAssetCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "LevelInstance {} references missing or empty WorldAsset '{}'.", Instance.GetActorNameOrLabel(), WorldAssetPath);

		FJsonObject Entry;
		Entry.SetStringField("actor", Instance.GetActorNameOrLabel());
		Entry.SetStringField("worldAssetPackage", WorldAssetPath);
		Entry.SetBoolField("emptyPath", bEmptyPath);
		Entry.SetBoolField("assetExists", bExists);
		Entry.SetBoolField("isLoaded", bLoaded);
		BrokenInstances.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("levelInstanceCount", LevelInstances.Num());
Report.SetNumberField("missingAssetCount", MissingAssetCount);
Report.SetNumberField("unloadedInstanceCount", UnloadedCount);
Report.SetArrayField("brokenInstances", BrokenInstances);

UE_LOGFMT(LogAngelscript, Log, "Audited {} LevelInstances: {} missing WorldAssets, {} currently unloaded.", LevelInstances.Num(), MissingAssetCount, UnloadedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
