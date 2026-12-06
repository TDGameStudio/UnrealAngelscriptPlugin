/**
 * @version v1
 * @summary Temporarily boosts texture streaming pool CVars for high-resolution capture while caching restore values and guarding against VRAM overcommit.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ConsoleCVar
 *
 * toggle-streaming-pool-size-cvar-for-capture
 */
/**
 * @begin toggle-streaming-pool-size-cvar-for-capture
 * @summary Raises r.Streaming.PoolSize and clears mip bias via FConsoleVariable, storing original values in session state for post-capture restore.
 * @topic CodeMode
 */
FConsoleVariable PoolSizeVar("r.Streaming.PoolSize");
FConsoleVariable LimitVramVar("r.Streaming.LimitPoolSizeToVRAM");
FConsoleVariable MipBiasVar("r.MipMapLODBias");

if (!PoolSizeVar.IsValid())
{
	Throw("r.Streaming.PoolSize is not available in this session.");
}

int32 OriginalPoolMb = PoolSizeVar.GetInt();
int32 OriginalLimitVram = LimitVramVar.IsValid() ? LimitVramVar.GetInt() : -1;
int32 OriginalMipBias = MipBiasVar.IsValid() ? MipBiasVar.GetInt() : 0;

int32 RequestedPoolMb = 4096;
int32 SafeCapMb = 6144;
int32 AppliedPoolMb = Math::Clamp(RequestedPoolMb, OriginalPoolMb, SafeCapMb);

CodeMode::SessionSet("CaptureRestore_PoolSize", f"{OriginalPoolMb}");
CodeMode::SessionSet("CaptureRestore_LimitVram", f"{OriginalLimitVram}");
CodeMode::SessionSet("CaptureRestore_MipBias", f"{OriginalMipBias}");

PoolSizeVar.SetInt(AppliedPoolMb);
if (LimitVramVar.IsValid())
{
	LimitVramVar.SetInt(0);
}
if (MipBiasVar.IsValid())
{
	MipBiasVar.SetInt(0);
}

if (AppliedPoolMb >= 4096)
{
	Warning(f"Texture streaming pool raised to {AppliedPoolMb} MB for capture; restore before resuming normal PIE.");
}

FJsonObject Report;
Report.SetNumberField("originalPoolMb", OriginalPoolMb);
Report.SetNumberField("appliedPoolMb", PoolSizeVar.GetInt());
Report.SetNumberField("originalMipBias", OriginalMipBias);
Report.SetNumberField("appliedMipBias", MipBiasVar.IsValid() ? MipBiasVar.GetInt() : 0);
Report.SetBoolField("restoreSnapshotSaved", CodeMode::SessionHas("CaptureRestore_PoolSize"));

Log(f"Configured streaming pool for capture: {OriginalPoolMb} MB -> {PoolSizeVar.GetInt()} MB.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
