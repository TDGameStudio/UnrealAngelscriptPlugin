/**
 * @version v1
 * @summary Audits active AGameplayCueNotify_Actor instances for desynchronized Niagara VFX and AudioComponent playback states.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GAS
 * @topic Cap:AnimAudioNiagara
 *
 * check-gameplay-cue-vfx-sfx-desync
 */
/**
 * @begin check-gameplay-cue-vfx-sfx-desync
 * @summary Inspects instanced GameplayCue actors to catch silent active VFX, orphaned looping audio after VFX completion, or detached cue actors left at world origin.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameplayCue VFX/SFX sync audit.");
}

TArray<FGASCueActorSyncSnapshot> CueActors;
GASDebug::GetInstancedGameplayCueActors(World, CueActors);

FJsonArray DesyncedCues;
int32 ActiveCueActors = 0;

for (int32 i = 0; i < CueActors.Num(); ++i)
{
	FGASCueActorSyncSnapshot Cue = CueActors[i];
	if (!Cue.bIsCueActive)
	{
		continue;
	}

	ActiveCueActors += 1;
	bool bVfxActive = (Cue.ActiveNiagaraComponents > 0 || Cue.ActiveParticleComponents > 0);
	bool bSfxActive = (Cue.PlayingAudioComponents > 0);
	bool bExpectsBoth = (Cue.TotalVfxComponents > 0 && Cue.TotalAudioComponents > 0);
	bool bVfxSfxMismatch = (bExpectsBoth && (bVfxActive != bSfxActive));
	bool bDetachedAtOrigin = (!Cue.bHasValidTargetActor || Cue.Location.SizeSquared() < 1.0f);
	bool bAudioPlayingAfterFade = (bSfxActive && Cue.bHasCompletedRemoveEvent);

	if (bVfxSfxMismatch || bDetachedAtOrigin || bAudioPlayingAfterFade)
	{
		FJsonObject Entry;
		Entry.SetStringField("cueActor", Cue.CueActorName);
		Entry.SetStringField("cueTag", Cue.GameplayCueTagName);
		Entry.SetStringField("targetActor", Cue.TargetActorLabel);
		Entry.SetBoolField("vfxActive", bVfxActive);
		Entry.SetBoolField("sfxActive", bSfxActive);
		Entry.SetBoolField("vfxSfxMismatch", bVfxSfxMismatch);
		Entry.SetBoolField("detachedAtOrigin", bDetachedAtOrigin);
		Entry.SetBoolField("audioPlayingAfterRemove", bAudioPlayingAfterFade);
		DesyncedCues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeCueActorCount", ActiveCueActors);
Report.SetNumberField("desyncedCueCount", DesyncedCues.Num());
Report.SetArrayField("desyncedCues", DesyncedCues);

if (DesyncedCues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GameplayCue VFX/SFX sync audit detected {} desynchronized cues out of {} active cue actors.", DesyncedCues.Num(), ActiveCueActors);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GameplayCue VFX/SFX sync audit passed across {} active cue actors.", ActiveCueActors);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
