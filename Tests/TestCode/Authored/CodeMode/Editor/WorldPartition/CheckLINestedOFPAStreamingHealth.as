/**
 * @version v1
 * @summary Audits ALevelInstance and APackedLevelActor placement in World Partition for broken WorldAsset paths and excessive nesting depth.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-li-nested-ofpa-streaming-health
 */
/**
 * @begin check-li-nested-ofpa-streaming-health
 * @summary Inspects ALevelInstance actors in the active world for null WorldAsset links, non-packed dense instances, and nesting depth above three.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for LevelInstance OFPA streaming audit.");
}

const int32 MaxNestingDepth = 3;

TArray<ALevelInstance> LevelInstances;
GetAllActorsOfClass(LevelInstances);

int32 PackedCount = 0;
int32 UnpackedCount = 0;
FJsonArray InstanceIssues;

for (int32 Index = 0; Index < LevelInstances.Num(); ++Index)
{
	ALevelInstance Instance = LevelInstances[Index];
	if (Instance == nullptr)
	{
		continue;
	}

	bool bIsPacked = Cast<APackedLevelActor>(Instance) != nullptr;
	if (bIsPacked)
	{
		PackedCount += 1;
	}
	else
	{
		UnpackedCount += 1;
	}

	FString WorldAssetPath = Instance.GetWorldAssetPackage();
	bool bBrokenAsset = WorldAssetPath.IsEmpty();
	int32 NestDepth = Instance.GetLevelInstanceSubsystem() != nullptr ? Instance.GetLevelInstanceSubsystem().GetLevelInstanceDepth(Instance) : 0;
	bool bTooDeep = NestDepth > MaxNestingDepth;
	bool bInvalidRuntimeBehavior = Instance.GetDesiredRuntimeBehavior() == ELevelInstanceRuntimeBehavior::LevelStreaming;

	if (bBrokenAsset || bTooDeep || bInvalidRuntimeBehavior)
	{
		FJsonObject Issue;
		Issue.SetStringField("actorLabel", Instance.GetActorNameOrLabel());
		Issue.SetStringField("worldAssetPackage", WorldAssetPath);
		Issue.SetBoolField("isPackedLevelActor", bIsPacked);
		Issue.SetNumberField("nestingDepth", NestDepth);
		Issue.SetBoolField("brokenWorldAsset", bBrokenAsset);
		Issue.SetBoolField("exceedsMaxNestingDepth", bTooDeep);
		Issue.SetBoolField("usesLegacyLevelStreamingBehavior", bInvalidRuntimeBehavior);
		InstanceIssues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalLevelInstances", LevelInstances.Num());
Report.SetNumberField("packedLevelActors", PackedCount);
Report.SetNumberField("unpackedLevelInstances", UnpackedCount);
Report.SetNumberField("issueCount", InstanceIssues.Num());
Report.SetArrayField("instanceIssues", InstanceIssues);

if (InstanceIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} LevelInstance streaming health issues across {} instances.", InstanceIssues.Num(), LevelInstances.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} LevelInstance actors ({} packed, {} unpacked) with healthy nesting and assets.", LevelInstances.Num(), PackedCount, UnpackedCount);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
