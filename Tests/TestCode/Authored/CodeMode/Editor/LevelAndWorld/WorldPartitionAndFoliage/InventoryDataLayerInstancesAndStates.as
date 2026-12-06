/**
 * @version v1
 * @summary Inventories all DataLayer instances in the current world including visibility, loaded state, and runtime classification.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * inventory-data-layer-instances-and-states
 */
/**
 * @begin inventory-data-layer-instances-and-states
 * @summary Queries UDataLayerEditorSubsystem::Get() to enumerate every UDataLayerInstance and export its editor visibility, loaded status, and runtime flags to JSON.
 * @topic CodeMode
 */
UDataLayerEditorSubsystem DataLayerSub = UDataLayerEditorSubsystem::Get();
if (DataLayerSub == nullptr)
{
	Throw("UDataLayerEditorSubsystem is unavailable in the current editor context.");
}

TArray<UDataLayerInstance> AllLayers = DataLayerSub.GetAllDataLayers();
FJsonArray LayerEntries;
int32 RuntimeLayerCount = 0;
int32 EditorOnlyLayerCount = 0;
int32 LoadedInEditorCount = 0;

for (int32 Index = 0; Index < AllLayers.Num(); ++Index)
{
	UDataLayerInstance Layer = AllLayers[Index];
	if (Layer == nullptr)
	{
		continue;
	}

	bool bIsRuntime = Layer.IsRuntime();
	bool bIsLoaded = Layer.IsLoadedInEditor();
	bool bIsVisible = Layer.IsVisible();

	if (bIsRuntime)
	{
		RuntimeLayerCount += 1;
	}
	else
	{
		EditorOnlyLayerCount += 1;
	}

	if (bIsLoaded)
	{
		LoadedInEditorCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("shortName", Layer.GetDataLayerShortName());
	Entry.SetStringField("fullName", Layer.GetDataLayerFullName());
	Entry.SetBoolField("isRuntime", bIsRuntime);
	Entry.SetBoolField("isLoadedInEditor", bIsLoaded);
	Entry.SetBoolField("isVisible", bIsVisible);
	Entry.SetBoolField("isLocked", Layer.IsLocked());
	LayerEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalDataLayers", AllLayers.Num());
Report.SetNumberField("runtimeLayerCount", RuntimeLayerCount);
Report.SetNumberField("editorOnlyLayerCount", EditorOnlyLayerCount);
Report.SetNumberField("loadedInEditorCount", LoadedInEditorCount);
Report.SetArrayField("dataLayers", LayerEntries);

Log(f"Inventoried {AllLayers.Num()} DataLayers ({RuntimeLayerCount} runtime, {EditorOnlyLayerCount} editor-only, {LoadedInEditorCount} loaded in editor).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
