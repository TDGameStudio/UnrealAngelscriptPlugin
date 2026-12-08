/**
 * @version v1
 * @summary Capture live engine logs via LogDebug::BeginCapture and EndCapture during a gameplay sweep and assert zero Error or Ensure log entries occur.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LogCapture
 *
 * assert-zero-errors-during-playtest-action
 */
/**
 * @begin assert-zero-errors-during-playtest-action
 * @summary Wraps a live pawn visibility and teleport action with LogDebug capture, counting Error, Ensure, and Warning entries to enforce zero-error QA gates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for zero-error log capture assertion.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
APawn LocalPawn = (Controllers.Num() > 0 && Controllers[0] != nullptr) ? Controllers[0].GetPawn() : nullptr;

LogDebug::BeginCapture();

if (LocalPawn != nullptr)
{
	FVector OrigLoc = LocalPawn.GetActorLocation();
	LocalPawn.SetActorLocation(OrigLoc + FVector(0.0, 0.0, 10.0), false, true);
	LocalPawn.SetActorLocation(OrigLoc, false, true);
}

TArray<FLogCaptureEntry> CapturedEntries;
LogDebug::EndCapture(CapturedEntries);

int32 ErrorCount = 0;
int32 EnsureCount = 0;
int32 WarningCount = 0;
FJsonArray SevereEntries;

for (int32 Idx = 0; Idx < CapturedEntries.Num(); ++Idx)
{
	FLogCaptureEntry Entry = CapturedEntries[Idx];
	if (Entry.Verbosity == "Error" || Entry.Verbosity == "Fatal")
	{
		ErrorCount += 1;
	}
	else if (Entry.bIsEnsure)
	{
		EnsureCount += 1;
	}
	else if (Entry.Verbosity == "Warning")
	{
		WarningCount += 1;
	}

	if (Entry.Verbosity == "Error" || Entry.Verbosity == "Fatal" || Entry.bIsEnsure)
	{
		FJsonObject LogObj;
		LogObj.SetStringField("category", Entry.Category);
		LogObj.SetStringField("verbosity", Entry.Verbosity);
		LogObj.SetBoolField("isEnsure", Entry.bIsEnsure);
		LogObj.SetStringField("message", Entry.Message);
		SevereEntries.AddObject(LogObj);
	}
}

bool bPassed = (ErrorCount == 0 && EnsureCount == 0);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("capturedTotal", CapturedEntries.Num());
Report.SetNumberField("errorCount", ErrorCount);
Report.SetNumberField("ensureCount", EnsureCount);
Report.SetNumberField("warningCount", WarningCount);
Report.SetBoolField("passed", bPassed);
Report.SetArrayField("severeEntries", SevereEntries);

UE_LOGFMT(LogAngelscript, Log, "Zero-error playtest log capture inspected {} entries (errors={}, ensures={}, warnings={}).", CapturedEntries.Num(), ErrorCount, EnsureCount, WarningCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
