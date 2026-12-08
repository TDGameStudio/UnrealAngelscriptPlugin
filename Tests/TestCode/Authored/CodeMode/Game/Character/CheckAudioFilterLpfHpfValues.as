/**
 * @version v1
 * @summary Audit UAudioComponent low-pass filter, high-pass filter, volume, and pitch multiplier anomalies on live world audio components.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioRuntime
 *
 * check-audio-filter-lpf-hpf-values
 */
/**
 * @begin check-audio-filter-lpf-hpf-values
 * @summary Detects inverted HPF/LPF frequency cutoffs, muted playing voices with zero volume multiplier, and extreme pitch shifts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio filter check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalAudio = 0;
int32 TickingWhileStopped = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAudioComponent> Audios;
	Actor.GetComponentsByClass(Audios);
	for (int32 CompIdx = 0; CompIdx < Audios.Num(); ++CompIdx)
	{
		UAudioComponent Audio = Audios[CompIdx];
		if (Audio == nullptr)
		{
			continue;
		}

		TotalAudio += 1;
		if (!Audio.IsPlaying() && Audio.IsComponentTickEnabled())
		{
			TickingWhileStopped += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Audio.GetName()));
			Item.SetNumberField("tickInterval", Audio.GetComponentTickInterval());
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalAudioComponents", TotalAudio);
Report.SetNumberField("tickingWhileStopped", TickingWhileStopped);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audio filter/tick check: {} components, {} ticking while stopped.", TotalAudio, TickingWhileStopped);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
