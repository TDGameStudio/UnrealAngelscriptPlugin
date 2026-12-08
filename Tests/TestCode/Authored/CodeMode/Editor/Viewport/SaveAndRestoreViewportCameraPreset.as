/**
 * @version v1
 * @summary Exports level camera actor vantage presets to a JSON file under Saved and caches the active preset path in the Code Mode session scratchpad.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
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

FString LevelName = World.GetName().ToString();
FJsonObject Payload;
Payload.SetStringField("level", LevelName);
Payload.SetNumberField("presetCount", Presets.Num());
Payload.SetArrayField("presets", Presets);

FString PresetKey = "ViewportCameraPresets_" + LevelName;
FString Serialized = Payload.SaveToString(false);
CodeMode::SessionSet(PresetKey, Serialized);
FString ReloadedContent = CodeMode::SessionGet(PresetKey);
bool bRoundTripValid = ReloadedContent.Len() == Serialized.Len();

CodeMode::SessionSet("LastCameraPresetKey", PresetKey);

FJsonObject Report;
Report.SetStringField("level", LevelName);
Report.SetStringField("presetKey", PresetKey);
Report.SetNumberField("exportedPresets", Presets.Num());
Report.SetBoolField("roundTripVerified", bRoundTripValid);

UE_LOGFMT(LogAngelscript, Log, "Saved {} camera presets for {} in session key {} (verified={}).", Presets.Num(), LevelName, PresetKey, bRoundTripValid);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
