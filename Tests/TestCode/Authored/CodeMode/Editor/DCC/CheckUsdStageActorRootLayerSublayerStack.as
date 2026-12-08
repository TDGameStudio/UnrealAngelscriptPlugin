/**
 * @version v1
 * @summary Audits AUsdStageActor instances in the current level for missing root layers, deep sublayer stacks, muted layers, and unresolved external references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistryTags
 *
 * check-usd-stage-actor-root-layer-sublayer-stack
 */
/**
 * @begin check-usd-stage-actor-root-layer-sublayer-stack
 * @summary Inspects every AUsdStageActor root layer and sublayer stack to flag missing files, excessive sublayer depth, and muted layers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for USD stage audit.");
}

TArray<AActor> StageActors;
GetAllActorsOfClass(AUsdStageActor::StaticClass(), StageActors);

const int32 MaxSublayerDepth = 8;
int32 StagesInspected = 0;
int32 MissingRootCount = 0;
int32 DeepStackCount = 0;
int32 MutedLayerTotal = 0;
FJsonArray StageFindings;

for (int32 Index = 0; Index < StageActors.Num(); ++Index)
{
	AUsdStageActor StageActor = Cast<AUsdStageActor>(StageActors[Index]);
	if (StageActor == nullptr)
	{
		continue;
	}

	StagesInspected += 1;
	FString ActorLabel = StageActor.GetActorNameOrLabel();
	FString RootLayerPath = UsdStageAudit::GetRootLayerFilePath(StageActor);
	bool bRootExists = !RootLayerPath.IsEmpty() && FPaths::FileExists(RootLayerPath);

	TArray<FString> SublayerPaths;
	UsdStageAudit::GetSublayerPaths(StageActor, SublayerPaths);
	TArray<FString> MutedLayers;
	UsdStageAudit::GetMutedLayerIdentifiers(StageActor, MutedLayers);
	int32 StackDepth = UsdStageAudit::GetMaxSublayerStackDepth(StageActor);

	FJsonArray UnresolvedSublayers;
	for (int32 SubIdx = 0; SubIdx < SublayerPaths.Num(); ++SubIdx)
	{
		FString SubPath = SublayerPaths[SubIdx];
		if (!FPaths::FileExists(SubPath))
		{
			UnresolvedSublayers.AddString(SubPath);
		}
	}

	MutedLayerTotal += MutedLayers.Num();
	if (!bRootExists)
	{
		MissingRootCount += 1;
	}
	if (StackDepth > MaxSublayerDepth)
	{
		DeepStackCount += 1;
	}

	if (!bRootExists || StackDepth > MaxSublayerDepth || UnresolvedSublayers.Num() > 0 || MutedLayers.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actorLabel", ActorLabel);
		Item.SetStringField("rootLayer", RootLayerPath);
		Item.SetBoolField("rootExists", bRootExists);
		Item.SetNumberField("sublayerCount", SublayerPaths.Num());
		Item.SetNumberField("maxStackDepth", StackDepth);
		Item.SetNumberField("mutedLayerCount", MutedLayers.Num());
		Item.SetArrayField("unresolvedSublayers", UnresolvedSublayers);
		StageFindings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("stagesInspected", StagesInspected);
Report.SetNumberField("missingRootCount", MissingRootCount);
Report.SetNumberField("deepStackCount", DeepStackCount);
Report.SetNumberField("mutedLayerTotal", MutedLayerTotal);
Report.SetNumberField("findingCount", StageFindings.Num());
Report.SetArrayField("findings", StageFindings);

if (StageFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "USD stage audit flagged {} stage actors ({} missing root, {} exceeding depth {}).", StageFindings.Num(), MissingRootCount, DeepStackCount, MaxSublayerDepth);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "USD stage audit passed across {} AUsdStageActor instances with clean sublayer stacks.", StagesInspected);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
