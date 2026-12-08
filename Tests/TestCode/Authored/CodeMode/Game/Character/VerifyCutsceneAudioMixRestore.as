/**
 * @version v1
 * @summary Audits active USoundMix and submix dialogue-ducking overrides to catch permanently muffled audio buses after cutscene abort.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-cutscene-audio-mix-restore
 */
/**
 * @begin verify-cutscene-audio-mix-restore
 * @summary Inspects FAudioDevice active SoundMix modifiers and submix volume overrides when no cutscene or dialogue is active.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for cutscene audio mix and ducking audit.");
}

TArray<APlayerController> Players;
GetAllActorsOfClass(Players);

bool bInNarrativeMode = false;
for (int32 p = 0; p < Players.Num(); ++p)
{
	if (Players[p] != nullptr && (Players[p].ActorHasTag(FName("State:InCutscene")) || Players[p].ActorHasTag(FName("State:InDialogue"))))
	{
		bInNarrativeMode = true;
		break;
	}
}

TArray<FAudioSoundMixStateSnapshot> ActiveMixes;
AudioAudit::GetActiveSoundMixModifiers(World, ActiveMixes);

FJsonArray LeakedDuckingMixes;
for (int32 i = 0; i < ActiveMixes.Num(); ++i)
{
	FAudioSoundMixStateSnapshot Mix = ActiveMixes[i];
	bool bIsDuckingMix = Mix.MixAssetName.Contains("Dialogue") || Mix.MixAssetName.Contains("Cutscene") || Mix.MixAssetName.Contains("Duck");
	bool bSevereAttenuation = (Mix.TargetVolumeMultiplier < 0.35f && Mix.ActiveDurationSec > 10.0f);

	if (!bInNarrativeMode && (bIsDuckingMix || bSevereAttenuation))
	{
		FJsonObject Entry;
		Entry.SetStringField("soundMix", Mix.MixAssetName);
		Entry.SetNumberField("volumeMultiplier", Mix.TargetVolumeMultiplier);
		Entry.SetNumberField("activeDurationSec", Mix.ActiveDurationSec);
		Entry.SetNumberField("pushRefCount", Mix.PushRefCount);
		Entry.SetBoolField("isDuckingMix", bIsDuckingMix);
		LeakedDuckingMixes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("inNarrativeMode", bInNarrativeMode);
Report.SetNumberField("activeSoundMixCount", ActiveMixes.Num());
Report.SetNumberField("leakedDuckingMixCount", LeakedDuckingMixes.Num());
Report.SetArrayField("leakedDuckingMixes", LeakedDuckingMixes);

if (LeakedDuckingMixes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Cutscene audio ducking audit found {} leaked SoundMix overrides muffling gameplay audio.", LeakedDuckingMixes.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Cutscene audio mix and ducking audit clean ({} active mixes).", ActiveMixes.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
