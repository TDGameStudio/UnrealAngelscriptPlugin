/**
 * @version v1
 * @summary Temporarily boosts texture streaming pool CVars for high-resolution capture while caching restore values and guarding against VRAM overcommit.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ConsoleCVar
 *
 * toggle-streaming-pool-size-cvar-for-capture
 */
/**
 * @begin toggle-streaming-pool-size-cvar-for-capture
 * @summary Raises r.Streaming.PoolSize and clears mip bias via FConsoleVariable, storing original values in session state for post-capture restore.
 * @topic CodeMode
 */
FConsoleVariable PoolSizeVar("r.Streaming.PoolSize", 1000);
FConsoleVariable LimitVramVar("r.Streaming.LimitPoolSizeToVRAM", 1);
FConsoleVariable MipBiasVar("r.MipMapLODBias", 0);

int32 OriginalPoolMb = PoolSizeVar.GetInt();
int32 OriginalLimitVram = LimitVramVar.GetInt();
int32 OriginalMipBias = MipBiasVar.GetInt();

int32 RequestedPoolMb = 4096;
int32 SafeCapMb = 6144;
int32 AppliedPoolMb = FMath::Clamp(RequestedPoolMb, OriginalPoolMb, SafeCapMb);

CodeMode::SessionSet("CaptureRestore_PoolSize", FString::Format("{}", OriginalPoolMb));
CodeMode::SessionSet("CaptureRestore_LimitVram", FString::Format("{}", OriginalLimitVram));
CodeMode::SessionSet("CaptureRestore_MipBias", FString::Format("{}", OriginalMipBias));

PoolSizeVar.SetInt(AppliedPoolMb);
LimitVramVar.SetInt(0);
MipBiasVar.SetInt(0);

if (AppliedPoolMb >= 4096)
{
	UE_LOGFMT(LogAngelscript, Warning, "Texture streaming pool raised to {} MB for capture; restore before resuming normal PIE.", AppliedPoolMb);
}

FJsonObject Report;
Report.SetNumberField("originalPoolMb", OriginalPoolMb);
Report.SetNumberField("appliedPoolMb", PoolSizeVar.GetInt());
Report.SetNumberField("originalMipBias", OriginalMipBias);
Report.SetNumberField("appliedMipBias", MipBiasVar.GetInt());
Report.SetBoolField("restoreSnapshotSaved", CodeMode::SessionHas("CaptureRestore_PoolSize"));

UE_LOGFMT(LogAngelscript, Log, "Configured streaming pool for capture: {} MB -> {} MB.", OriginalPoolMb, PoolSizeVar.GetInt());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
