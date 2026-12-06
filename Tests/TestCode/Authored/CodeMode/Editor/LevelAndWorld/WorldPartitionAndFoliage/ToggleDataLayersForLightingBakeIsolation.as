/**
 * @version v1
 * @summary Toggles editor visibility across DataLayers to isolate lighting and architecture layers while hiding debug, audio, and VFX layers before a build.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * toggle-data-layers-for-lighting-bake-isolation
 */
/**
 * @begin toggle-data-layers-for-lighting-bake-isolation
 * @summary Iterates all UDataLayerInstance entries via UDataLayerEditorSubsystem and enables lighting or architecture layers while hiding VFX, audio, and debug layers.
 * @topic CodeMode
 */
UDataLayerEditorSubsystem DataLayerSub = UDataLayerEditorSubsystem::Get();
if (DataLayerSub == nullptr)
{
	Throw("UDataLayerEditorSubsystem is unavailable.");
}

TArray<UDataLayerInstance> AllLayers = DataLayerSub.GetAllDataLayers();
FJsonArray ShownLayers;
FJsonArray HiddenLayers;
FJsonArray UntouchedLayers;

for (int32 Index = 0; Index < AllLayers.Num(); ++Index)
{
	UDataLayerInstance Layer = AllLayers[Index];
	if (Layer == nullptr)
	{
		continue;
	}

	FString ShortName = Layer.GetDataLayerShortName();
	if (ShortName.Contains("Light") || ShortName.Contains("Architecture") || ShortName.Contains("Terrain"))
	{
		DataLayerSub.SetDataLayerVisibility(Layer, true);
		ShownLayers.AddString(ShortName);
	}
	else if (ShortName.Contains("VFX") || ShortName.Contains("Audio") || ShortName.Contains("Debug") || ShortName.Contains("Nav"))
	{
		DataLayerSub.SetDataLayerVisibility(Layer, false);
		HiddenLayers.AddString(ShortName);
	}
	else
	{
		UntouchedLayers.AddString(ShortName);
	}
}

FJsonObject Report;
Report.SetNumberField("totalLayers", AllLayers.Num());
Report.SetNumberField("shownCount", ShownLayers.Num());
Report.SetNumberField("hiddenCount", HiddenLayers.Num());
Report.SetArrayField("shownLayers", ShownLayers);
Report.SetArrayField("hiddenLayers", HiddenLayers);
Report.SetArrayField("untouchedLayers", UntouchedLayers);

Log(f"Configured lighting bake isolation: {ShownLayers.Num()} layers shown, {HiddenLayers.Num()} hidden, {UntouchedLayers.Num()} untouched.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
