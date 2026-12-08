/**
 * @version v1
 * @summary Audits runtime AAudioVolume reverb fade times and ambient zone interior transition durations to catch jarring audio pops or sluggish fades.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AudioRuntime
 *
 * check-audio-volume-trans-fade-time-anomalies
 */
/**
 * @begin check-audio-volume-trans-fade-time-anomalies
 * @summary Reads FReverbSettings and FInteriorSettings transition fade durations via AudioVolumeDebug to flag zero-second or excessive fades.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for audio volume fade time audit.");
}

const float32 MinSmoothFadeSec = 0.1f;
const float32 MaxSmoothFadeSec = 10.0f;

TArray<AAudioVolume> AudioVolumes;
GetAllActorsOfClass(AudioVolumes);

int32 AuditedVolumes = 0;
int32 AnomalyCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < AudioVolumes.Num(); ++Idx)
{
	AAudioVolume Vol = AudioVolumes[Idx];
	if (Vol == nullptr || !Vol.bEnabled)
	{
		continue;
	}

	AuditedVolumes += 1;
	float32 ReverbFadeTimeSec = 0.0f;
	float32 InteriorTimeSec = 0.0f;
	float32 ExteriorTimeSec = 0.0f;
	bool bApplyReverb = false;
	AudioVolumeDebug::GetVolumeTransitionTimings(Vol, bApplyReverb, ReverbFadeTimeSec, InteriorTimeSec, ExteriorTimeSec);

	FJsonArray Issues;
	if (bApplyReverb && (ReverbFadeTimeSec < MinSmoothFadeSec || ReverbFadeTimeSec > MaxSmoothFadeSec))
	{
		Issues.AddString("reverb-fade-time-out-of-range");
	}
	if (InteriorTimeSec < 0.0f || InteriorTimeSec > MaxSmoothFadeSec)
	{
		Issues.AddString("interior-ambient-transition-out-of-range");
	}
	if (ExteriorTimeSec < 0.0f || ExteriorTimeSec > MaxSmoothFadeSec)
	{
		Issues.AddString("exterior-ambient-transition-out-of-range");
	}

	if (Issues.Num() > 0)
	{
		AnomalyCount += 1;
		FJsonObject Item;
		Item.SetStringField("audioVolume", Vol.GetActorNameOrLabel());
		Item.SetBoolField("applyReverb", bApplyReverb);
		Item.SetNumberField("reverbFadeTimeSec", ReverbFadeTimeSec);
		Item.SetNumberField("interiorTimeSec", InteriorTimeSec);
		Item.SetNumberField("exteriorTimeSec", ExteriorTimeSec);
		Item.SetArrayField("issues", Issues);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedAudioVolumes", AuditedVolumes);
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "AudioVolume transition fade audit: {} of {} enabled volumes have fade time anomalies.", AnomalyCount, AuditedVolumes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
