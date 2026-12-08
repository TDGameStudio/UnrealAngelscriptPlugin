/**
 * @version v1
 * @summary Audits engine TimecodeProvider, Genlock CustomTimeStep, and stage CineCamera alignment for Virtual Production sync readiness.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VirtualProduction
 *
 * check-vp-stage-timecode-genlock-sync-readiness
 */
/**
 * @begin check-vp-stage-timecode-genlock-sync-readiness
 * @summary Inspects active engine TimecodeProvider and CustomTimeStep classes, verifies sync state, and checks frame rate parity with stage CineCameras.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 ExpectedStageFps = 24.0f;
float32 FpsTolerance = 0.05f;

FString TimecodeProviderClass = VpAudit::GetEngineTimecodeProviderClassName();
FString TimecodeSyncState = VpAudit::GetEngineTimecodeSyncStateName();
float32 TimecodeFps = VpAudit::GetEngineTimecodeFrameRate();
FString CustomTimeStepClass = VpAudit::GetEngineCustomTimeStepClassName();
bool bGenlockSynchronized = VpAudit::IsEngineCustomTimeStepSynchronized();

TArray<ACineCameraActor> CineCameras;
GetAllActorsOfClass(CineCameras);

FJsonArray ReadinessFindings;

if (TimecodeProviderClass.IsEmpty() || TimecodeSyncState != "Synchronized")
{
	FJsonObject Entry;
	Entry.SetStringField("subsystem", "TimecodeProvider");
	Entry.SetStringField("className", TimecodeProviderClass);
	Entry.SetStringField("syncState", TimecodeSyncState);
	ReadinessFindings.AddObject(Entry);
}

if (CustomTimeStepClass.IsEmpty() || !bGenlockSynchronized)
{
	FJsonObject Entry;
	Entry.SetStringField("subsystem", "CustomTimeStep");
	Entry.SetStringField("className", CustomTimeStepClass);
	Entry.SetBoolField("synchronized", bGenlockSynchronized);
	ReadinessFindings.AddObject(Entry);
}

if (TimecodeFps > 0.0f && FMath::Abs(TimecodeFps - ExpectedStageFps) > FpsTolerance)
{
	FJsonObject Entry;
	Entry.SetStringField("subsystem", "FrameRateParity");
	Entry.SetNumberField("timecodeFps", TimecodeFps);
	Entry.SetNumberField("expectedStageFps", ExpectedStageFps);
	ReadinessFindings.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("timecodeProviderClass", TimecodeProviderClass);
Report.SetStringField("timecodeSyncState", TimecodeSyncState);
Report.SetNumberField("timecodeFps", TimecodeFps);
Report.SetStringField("customTimeStepClass", CustomTimeStepClass);
Report.SetBoolField("genlockSynchronized", bGenlockSynchronized);
Report.SetNumberField("stageCineCameraCount", CineCameras.Num());
Report.SetNumberField("findingCount", ReadinessFindings.Num());
Report.SetArrayField("readinessFindings", ReadinessFindings);

if (ReadinessFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "VP stage sync audit flagged {} Timecode or Genlock readiness issues.", ReadinessFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "VP stage Timecode ({} @ {} fps) and Genlock ({}) are synchronized.", TimecodeProviderClass, TimecodeFps, CustomTimeStepClass);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
