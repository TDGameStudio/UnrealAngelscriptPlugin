/**
 * @version v1
 * @summary Audits AudioVolume actors for duplicate priorities, disabled states, and reverb or ambient zone overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-audio-volume-priority-and-reverb-setup
 */
/**
 * @begin check-audio-volume-priority-and-reverb-setup
 * @summary Inspects AudioVolume priority, enabled state, and reverb settings via FPropertyBridge to detect competing acoustic zones.
 * @topic CodeMode
 */
TArray<AAudioVolume> AudioVolumes;
GetAllActorsOfClass(AudioVolumes);

int32 EnabledCount = 0;
int32 DisabledCount = 0;
TArray<float> EnabledPriorities;
TArray<FString> EnabledLabels;
FJsonArray VolumeList;

for (int32 Index = 0; Index < AudioVolumes.Num(); ++Index)
{
	AAudioVolume Vol = AudioVolumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}

	FString ReverbSettings = CodeMode::Reflection::GetPropertyText(Vol, "Settings");
	FString AmbientZone = CodeMode::Reflection::GetPropertyText(Vol, "AmbientZoneSettings");
	bool bEnabled = Vol.bEnabled;

	if (bEnabled)
	{
		EnabledCount += 1;
		EnabledPriorities.Add(Vol.Priority);
		EnabledLabels.Add(Vol.GetActorNameOrLabel());
	}
	else
	{
		DisabledCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Vol.GetActorNameOrLabel());
	Entry.SetBoolField("enabled", bEnabled);
	Entry.SetNumberField("priority", Vol.Priority);
	Entry.SetBoolField("appliesReverb", ReverbSettings.Contains("bApplyReverb=True"));
	Entry.SetBoolField("hasAmbientZone", !AmbientZone.IsEmpty());
	VolumeList.AddObject(Entry);
}

FJsonArray DuplicatePriorities;
for (int32 Left = 0; Left < EnabledPriorities.Num(); ++Left)
{
	for (int32 Right = Left + 1; Right < EnabledPriorities.Num(); ++Right)
	{
		if (FMath::Abs(EnabledPriorities[Left] - EnabledPriorities[Right]) < 0.0001)
		{
			FJsonObject Pair;
			Pair.SetStringField("first", EnabledLabels[Left]);
			Pair.SetStringField("second", EnabledLabels[Right]);
			Pair.SetNumberField("priority", EnabledPriorities[Left]);
			DuplicatePriorities.AddObject(Pair);
		}
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} AudioVolumes: enabled={}, disabled={}, priorityConflicts={}.", AudioVolumes.Num(), EnabledCount, DisabledCount, DuplicatePriorities.Num());

FJsonObject Report;
Report.SetNumberField("totalAudioVolumes", AudioVolumes.Num());
Report.SetNumberField("enabledCount", EnabledCount);
Report.SetNumberField("disabledCount", DisabledCount);
Report.SetNumberField("priorityConflictCount", DuplicatePriorities.Num());
Report.SetArrayField("volumes", VolumeList);
Report.SetArrayField("priorityConflicts", DuplicatePriorities);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
