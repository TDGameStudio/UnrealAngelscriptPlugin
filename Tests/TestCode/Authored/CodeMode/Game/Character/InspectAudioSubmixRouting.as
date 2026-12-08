/**
 * @version v1
 * @summary Inspect runtime audio mixer submix envelope levels, clipping peaks, and send routing via Clang-bound FMixerSubmix diagnostics.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * inspect-audio-submix-routing
 */
/**
 * @begin inspect-audio-submix-routing
 * @summary Queries active audio submix peak envelopes and effect chain counts to flag clipping submixes or excessive DSP effect chains.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio submix runtime audit.");
}

TArray<FAudioSubmixRuntimeSnapshot> Submixes;
AudioDebug::GetActiveSubmixStats(World, Submixes);

FJsonArray ClippingSubmixes;
FJsonArray HeavyDspSubmixes;

for (int32 Index = 0; Index < Submixes.Num(); ++Index)
{
	FAudioSubmixRuntimeSnapshot Sub = Submixes[Index];
	if (Sub.PeakDb >= -0.5)
	{
		FJsonObject Clip;
		Clip.SetStringField("submix", FString::Format("{}", Sub.SubmixName));
		Clip.SetNumberField("peakDb", Sub.PeakDb);
		Clip.SetNumberField("rmsDb", Sub.RmsDb);
		ClippingSubmixes.AddObject(Clip);
		UE_LOGFMT(LogAngelscript, Warning, "Audio submix '{}' near/above clipping: {} dBFS.", Sub.SubmixName, Sub.PeakDb);
	}

	if (Sub.ActiveEffectCount >= 6)
	{
		FJsonObject Heavy;
		Heavy.SetStringField("submix", FString::Format("{}", Sub.SubmixName));
		Heavy.SetNumberField("activeEffectCount", Sub.ActiveEffectCount);
		Heavy.SetNumberField("sendCount", Sub.SendCount);
		HeavyDspSubmixes.AddObject(Heavy);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("submixCount", Submixes.Num());
Report.SetNumberField("clippingCount", ClippingSubmixes.Num());
Report.SetNumberField("heavyDspCount", HeavyDspSubmixes.Num());
Report.SetArrayField("clippingSubmixes", ClippingSubmixes);
Report.SetArrayField("heavyDspSubmixes", HeavyDspSubmixes);

UE_LOGFMT(LogAngelscript, Log, "Audio submix audit inspected {} submixes ({} clipping, {} heavy DSP).", Submixes.Num(), ClippingSubmixes.Num(), HeavyDspSubmixes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
