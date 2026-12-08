/**
 * @version v1
 * @summary Combine LogDebug capture with rapid wave actor spawning and destruction to assert zero Ensure, Error, or LogScript warnings during lifecycle churn.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LogCapture
 *
 * assert-zero-ensure-logs-during-wave-spawning
 */
/**
 * @begin assert-zero-ensure-logs-during-wave-spawning
 * @summary Captures engine log output across a 20-actor spawn and destroy burst and fails if any Error, Ensure, or LogScript warning is emitted.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for wave-spawn log assertion.");
}

const int32 BurstCount = 20;
LogDebug::BeginCapture();

TArray<AActor> TempActors;
for (int32 Idx = 0; Idx < BurstCount; ++Idx)
{
	FVector Loc(double(Idx) * 40.0, 0.0, 220.0);
	AActor Spawned = Actor::SpawnActor(ATargetPoint::StaticClass(), Loc, FRotator::ZeroRotator);
	if (Spawned != nullptr)
	{
		TempActors.Add(Spawned);
	}
}

for (int32 Idx = 0; Idx < TempActors.Num(); ++Idx)
{
	TempActors[Idx].DestroyActor();
}

TArray<FLogCaptureEntry> Captured;
LogDebug::EndCapture(Captured);

int32 ErrorCount = 0;
int32 EnsureCount = 0;
int32 ScriptWarningCount = 0;
FJsonArray Violations;

for (int32 Idx = 0; Idx < Captured.Num(); ++Idx)
{
	FLogCaptureEntry Item = Captured[Idx];
	bool bIsViolation = false;

	if (Item.Verbosity == "Error" || Item.Verbosity == "Fatal")
	{
		ErrorCount += 1;
		bIsViolation = true;
	}
	else if (Item.bIsEnsure)
	{
		EnsureCount += 1;
		bIsViolation = true;
	}
	else if (Item.Category == "LogScript" && Item.Verbosity == "Warning")
	{
		ScriptWarningCount += 1;
		bIsViolation = true;
	}

	if (bIsViolation)
	{
		FJsonObject V;
		V.SetStringField("category", Item.Category);
		V.SetStringField("verbosity", Item.Verbosity);
		V.SetStringField("message", Item.Message);
		Violations.AddObject(V);
	}
}

bool bPassed = (ErrorCount == 0 && EnsureCount == 0 && ScriptWarningCount == 0);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("burstSpawned", TempActors.Num());
Report.SetNumberField("capturedLogs", Captured.Num());
Report.SetNumberField("errorCount", ErrorCount);
Report.SetNumberField("ensureCount", EnsureCount);
Report.SetNumberField("scriptWarningCount", ScriptWarningCount);
Report.SetBoolField("passed", bPassed);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Wave spawn log gate checked {} actors (errors={}, ensures={}, scriptWarnings={}).", TempActors.Num(), ErrorCount, EnsureCount, ScriptWarningCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
