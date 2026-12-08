/**
 * @version v1
 * @summary Audit active Niagara and Cascade particle emitters for translucent overdraw spikes, live particle counts, and dynamic bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:AnimAudioNiagara
 *
 * check-particle-overdraw-and-bounds
 */
/**
 * @begin check-particle-overdraw-and-bounds
 * @summary Queries live particle emitter telemetry to identify high-overdraw translucent VFX and systems recalculating dynamic bounds every frame.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Niagara and Cascade particle overdraw audit.");
}

auto FxStats = NiagaraAudit::GetRuntimeParticleTelemetry(World);
int32 TotalLiveParticles = 0;
int32 DynamicBoundsCount = 0;
int32 HighOverdrawCount = 0;
FJsonArray HotspotEmitters;

for (int32 Idx = 0; Idx < FxStats.ActiveSystems.Num(); ++Idx)
{
	auto Sys = FxStats.ActiveSystems[Idx];
	TotalLiveParticles += Sys.ActiveParticleCount;

	if (!Sys.bUsesFixedBounds)
	{
		DynamicBoundsCount += 1;
	}
	if (Sys.EstimatedScreenOverdrawRatio > 3.0f || Sys.ActiveParticleCount > 2000)
	{
		HighOverdrawCount += 1;
	}

	if ((!Sys.bUsesFixedBounds || Sys.EstimatedScreenOverdrawRatio > 3.0f || Sys.ActiveParticleCount > 2000) && HotspotEmitters.Num() < 25)
	{
		FJsonObject Item;
		Item.SetStringField("actorName", Sys.ActorName);
		Item.SetStringField("systemAsset", Sys.SystemAssetPath);
		Item.SetBoolField("isGpuSim", Sys.bIsGpuSimulation);
		Item.SetBoolField("usesFixedBounds", Sys.bUsesFixedBounds);
		Item.SetNumberField("activeParticleCount", Sys.ActiveParticleCount);
		Item.SetNumberField("estimatedOverdrawRatio", Sys.EstimatedScreenOverdrawRatio);
		Item.SetNumberField("tickTimeUs", Sys.GameThreadTickTimeUs);
		HotspotEmitters.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeVfxSystems", FxStats.ActiveSystems.Num());
Report.SetNumberField("totalLiveParticles", TotalLiveParticles);
Report.SetNumberField("missingFixedBoundsCount", DynamicBoundsCount);
Report.SetNumberField("highOverdrawSystemCount", HighOverdrawCount);
Report.SetNumberField("totalTranslucencyGpuMs", FxStats.TranslucencyPassGpuMs);
Report.SetArrayField("hotspotEmitters", HotspotEmitters);

UE_LOGFMT(LogAngelscript, Log, "Runtime VFX audit: {} systems, {} live particles, {} overdraw hotspots, {} dynamic bounds.", FxStats.ActiveSystems.Num(), TotalLiveParticles, HighOverdrawCount, DynamicBoundsCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
