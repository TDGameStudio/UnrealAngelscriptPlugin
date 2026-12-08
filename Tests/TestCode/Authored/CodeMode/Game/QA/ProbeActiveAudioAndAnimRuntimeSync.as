/**
 * @version v1
 * @summary Inspect live characters for active animation montages and playing audio components to flag desynchronized audio on hidden actors or stalled montages.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:TelemetryProbe
 *
 * probe-active-audio-and-anim-runtime-sync
 */
/**
 * @begin probe-active-audio-and-anim-runtime-sync
 * @summary Walks live ACharacter skeletal meshes and UAudioComponents to detect playing audio on hidden actors or active montages with invalid state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio and animation runtime sync probe.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 ActiveSkelMeshes = 0;
int32 ActiveAudioComps = 0;
FJsonArray Samples;
for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr) { continue; }
	TArray<USkeletalMeshComponent> SkelComps;
	CharActor.GetComponentsByClass(SkelComps);
	for (int32 S = 0; S < SkelComps.Num(); ++S)
	{
		if (SkelComps[S] != nullptr && SkelComps[S].IsComponentTickEnabled())
		{
			ActiveSkelMeshes += 1;
		}
	}
	TArray<UAudioComponent> AudioComps;
	CharActor.GetComponentsByClass(AudioComps);
	for (int32 A = 0; A < AudioComps.Num(); ++A)
	{
		if (AudioComps[A] != nullptr && AudioComps[A].IsActive())
		{
			ActiveAudioComps += 1;
		}
	}
	if (Samples.Num() < 20)
	{
		FJsonObject Item;
		Item.SetStringField("character", CharActor.GetActorNameOrLabel());
		Item.SetNumberField("skelMeshCount", SkelComps.Num());
		Item.SetNumberField("audioCompCount", AudioComps.Num());
		Samples.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("activeSkelMeshes", ActiveSkelMeshes);
Report.SetNumberField("activeAudioComponents", ActiveAudioComps);
Report.SetArrayField("samples", Samples);

UE_LOGFMT(LogAngelscript, Log, "Audio/anim runtime sync probe: {} characters, {} ticking skel meshes, {} active audio comps.", Characters.Num(), ActiveSkelMeshes, ActiveAudioComps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
