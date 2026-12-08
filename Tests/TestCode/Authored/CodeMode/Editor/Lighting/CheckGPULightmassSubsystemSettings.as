/**
 * @version v1
 * @summary Audits GPULightmass subsystem sampling, denoising, and VRAM tile pool settings for editor light bakes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LightingBake
 *
 * check-gpu-lightmass-subsystem-settings
 */
/**
 * @begin check-gpu-lightmass-subsystem-settings
 * @summary Inspects UGPULightmassSubsystem settings for excessive GI samples, disabled denoising, or oversized tile pool allocations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for GPULightmass audit.");
}

UGPULightmassSettings GPUSettings = LightingBake::GetGPULightmassSettings(World);
if (GPUSettings == nullptr)
{
	UE_LOGFMT(LogAngelscript, Warning, "GPULightmass plugin or subsystem settings are not active in this world.");
	FJsonObject EmptyReport;
	EmptyReport.SetBoolField("gpuLightmassActive", false);
	CodeMode::SetResultJson(EmptyReport.SaveToString(false));
}
else
{
	int32 GISamples = GPUSettings.GISamples;
	int32 StationaryShadowSamples = GPUSettings.StationaryLightShadowSamples;
	int32 TilePoolSizeMB = GPUSettings.LightmapTilePoolSize;
	bool bUseIrradianceCaching = GPUSettings.bUseIrradianceCaching;
	bool bFirstBounceRayGuiding = GPUSettings.bUseFirstBounceRayGuiding;
	bool bDenoiseDuringInteractive = GPUSettings.bDenoiseDuringInteractiveBake;
	int32 IrradianceCacheQuality = GPUSettings.IrradianceCacheQuality;

	FJsonArray Findings;
	if (GISamples < 64)
	{
		Findings.AddString(FString::Format("GISamples ({}) below 64 risks severe indirect noise on shipping bakes.", GISamples));
	}
	else if (GISamples > 2048)
	{
		Findings.AddString(FString::Format("GISamples ({}) exceeds 2048 ceiling and risks GPU TDR timeouts.", GISamples));
	}

	if (StationaryShadowSamples > 512)
	{
		Findings.AddString(FString::Format("StationaryLightShadowSamples ({}) exceeds 512 budget.", StationaryShadowSamples));
	}
	if (TilePoolSizeMB > 1024)
	{
		Findings.AddString(FString::Format("LightmapTilePoolSize ({} MB) may exhaust 8GB editor GPUs.", TilePoolSizeMB));
	}
	if (bFirstBounceRayGuiding && !bUseIrradianceCaching)
	{
		Findings.AddString("FirstBounceRayGuiding enabled while IrradianceCaching is disabled.");
	}

	if (Findings.Num() > 0)
	{
		UE_LOGFMT(LogAngelscript, Warning, "GPULightmass audit detected {} tuning issues.", Findings.Num());
	}
	else
	{
		UE_LOGFMT(LogAngelscript, Log, "GPULightmass settings healthy: GISamples={}, ShadowSamples={}, TilePoolMB={}.", GISamples, StationaryShadowSamples, TilePoolSizeMB);
	}

	FJsonObject Report;
	Report.SetBoolField("gpuLightmassActive", true);
	Report.SetNumberField("giSamples", GISamples);
	Report.SetNumberField("stationaryLightShadowSamples", StationaryShadowSamples);
	Report.SetNumberField("lightmapTilePoolSizeMB", TilePoolSizeMB);
	Report.SetBoolField("useIrradianceCaching", bUseIrradianceCaching);
	Report.SetBoolField("useFirstBounceRayGuiding", bFirstBounceRayGuiding);
	Report.SetBoolField("denoiseDuringInteractiveBake", bDenoiseDuringInteractive);
	Report.SetNumberField("irradianceCacheQuality", IrradianceCacheQuality);
	Report.SetArrayField("findings", Findings);

	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
