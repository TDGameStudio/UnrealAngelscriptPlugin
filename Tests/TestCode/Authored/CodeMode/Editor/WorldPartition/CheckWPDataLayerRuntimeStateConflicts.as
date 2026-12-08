/**
 * @version v1
 * @summary Audits World Partition Data Layer assignments across actor descriptors to catch editor-only leaks and conflicting runtime layers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-wp-data-layer-runtime-state-conflicts
 */
/**
 * @begin check-wp-data-layer-runtime-state-conflicts
 * @summary Inspects FWorldPartitionActorDesc DataLayerAsset assignments to flag actors mixing Editor-only and Runtime layers or exceeding layer count limits.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition Data Layer conflict audit.");
}

const int32 MaxLayersPerActor = 3;

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

int32 ActorsWithLayers = 0;
FJsonArray LayerConflicts;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	int32 LayerCount = Desc.DataLayerAssets.Num();
	if (LayerCount == 0)
	{
		continue;
	}

	ActorsWithLayers += 1;
	int32 RuntimeLayerCount = 0;
	int32 EditorLayerCount = 0;
	int32 BrokenLayerCount = 0;

	for (int32 LayerIdx = 0; LayerIdx < LayerCount; ++LayerIdx)
	{
		UDataLayerAsset LayerAsset = Cast<UDataLayerAsset>(Desc.DataLayerAssets[LayerIdx].TryLoad());
		if (LayerAsset == nullptr)
		{
			BrokenLayerCount += 1;
			continue;
		}

		if (LayerAsset.IsRuntime())
		{
			RuntimeLayerCount += 1;
		}
		else
		{
			EditorLayerCount += 1;
		}
	}

	bool bMixedEditorRuntime = (RuntimeLayerCount > 0) && (EditorLayerCount > 0);
	bool bTooManyLayers = LayerCount > MaxLayersPerActor;

	if (bMixedEditorRuntime || bTooManyLayers || BrokenLayerCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", FString::Format("{}", Desc.ActorLabel));
		Entry.SetNumberField("totalLayers", LayerCount);
		Entry.SetNumberField("runtimeLayers", RuntimeLayerCount);
		Entry.SetNumberField("editorLayers", EditorLayerCount);
		Entry.SetNumberField("brokenLayerRefs", BrokenLayerCount);
		Entry.SetBoolField("mixedEditorAndRuntime", bMixedEditorRuntime);
		LayerConflicts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("actorsWithDataLayers", ActorsWithLayers);
Report.SetNumberField("conflictCount", LayerConflicts.Num());
Report.SetArrayField("layerConflicts", LayerConflicts);

if (LayerConflicts.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} World Partition actors with mixed, broken, or excessive Data Layer assignments.", LayerConflicts.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited Data Layer assignments on {} World Partition actors with zero conflicts.", ActorsWithLayers);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
