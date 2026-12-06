/**
 * @version v1
 * @summary Exports level camera actor vantage presets to a JSON file under Saved and caches the active preset path in the Code Mode session scratchpad.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 * @topic Cap:ActorScene
 *
 * save-and-restore-viewport-camera-preset
 */
/**
 * @begin save-and-restore-viewport-camera-preset
 * @summary Serializes level ACameraActor transforms into a reusable camera preset JSON file and verifies round-trip file persistence.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for camera preset export.");
}

TArray<ACameraActor> Cameras;
GetAllActorsOfClass(Cameras);

FJsonArray Presets;
for (int32 Index = 0; Index < Cameras.Num(); ++Index)
{
	ACameraActor Cam = Cameras[Index];
	if (Cam == nullptr)
	{
		continue;
	}

	FVector Loc = Cam.GetActorLocation();
	FRotator Rot = Cam.GetActorRotation();

	FJsonObject Preset;
	Preset.SetStringField("name", Cam.GetActorNameOrLabel());
	Preset.SetNumberField("x", Loc.X);
	Preset.SetNumberField("y", Loc.Y);
	Preset.SetNumberField("z", Loc.Z);
	Preset.SetNumberField("pitch", Rot.Pitch);
	Preset.SetNumberField("yaw", Rot.Yaw);
	Preset.SetNumberField("roll", Rot.Roll);
	Presets.AddObject(Preset);
}

FJsonObject Payload;
Payload.SetStringField("level", World.GetName());
Payload.SetNumberField("presetCount", Presets.Num());
Payload.SetArrayField("presets", Presets);

FString PresetPath = FPaths::ProjectSavedDir() + "AgentTemp/ViewportCameraPresets_" + World.GetName() + ".json";
FString Serialized = Payload.SaveToString(false);
bool bSaved = FFileHelper::SaveStringToFile(Serialized, PresetPath);

FString ReloadedContent;
bool bLoaded = bSaved && FFileHelper::LoadFileToString(ReloadedContent, PresetPath);
bool bRoundTripValid = bLoaded && ReloadedContent.Len() == Serialized.Len();

CodeMode::SessionSet("LastCameraPresetFile", PresetPath);

FJsonObject Report;
Report.SetStringField("level", World.GetName());
Report.SetStringField("presetPath", PresetPath);
Report.SetNumberField("exportedPresets", Presets.Num());
Report.SetBoolField("savedToDisk", bSaved);
Report.SetBoolField("roundTripVerified", bRoundTripValid);

Log(f"Saved {Presets.Num()} camera presets for {World.GetName()} to {PresetPath} (verified={bRoundTripValid}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
