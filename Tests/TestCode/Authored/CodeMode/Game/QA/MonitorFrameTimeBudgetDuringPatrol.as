/**
 * @version v1
 * @summary Sample PerfDebug::GetFrameTimings across PlaytestPOI patrol checkpoints and flag locations exceeding the 16.67ms 60fps frame budget.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * monitor-frame-time-budget-during-patrol
 */
/**
 * @begin monitor-frame-time-budget-during-patrol
 * @summary Teleports the local pawn across PlaytestPOI checkpoints, records GameThread, RenderThread, and GPU frame timings, and flags budget overruns.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for patrol frame-time budget monitoring.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
APawn LocalPawn = (Controllers.Num() > 0 && Controllers[0] != nullptr) ? Controllers[0].GetPawn() : nullptr;
FVector SavedLoc = LocalPawn != nullptr ? LocalPawn.GetActorLocation() : FVector::ZeroVector;

TArray<AActor> Pois;
GetAllActorsOfClassWithTag(FName("PlaytestPOI"), Pois);

const double BudgetMs = 16.67;
FJsonArray Samples;
int32 OverBudgetCount = 0;

for (int32 Idx = 0; Idx < Pois.Num(); ++Idx)
{
	AActor Poi = Pois[Idx];
	if (Poi == nullptr)
	{
		continue;
	}

	if (LocalPawn != nullptr)
	{
		LocalPawn.SetActorLocation(Poi.GetActorLocation(), false, true);
	}

	FFrameTimingStats Timings = PerfDebug::GetFrameTimings();
	bool bOverBudget = (Timings.GameThreadMs > BudgetMs) || (Timings.RenderThreadMs > BudgetMs) || (Timings.GpuMs > BudgetMs);
	if (bOverBudget)
	{
		OverBudgetCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("poi", Poi.GetActorNameOrLabel());
	Entry.SetNumberField("gameThreadMs", Timings.GameThreadMs);
	Entry.SetNumberField("renderThreadMs", Timings.RenderThreadMs);
	Entry.SetNumberField("rhiThreadMs", Timings.RhiThreadMs);
	Entry.SetNumberField("gpuMs", Timings.GpuMs);
	Entry.SetBoolField("overBudget", bOverBudget);
	Samples.AddObject(Entry);
}

if (LocalPawn != nullptr)
{
	LocalPawn.SetActorLocation(SavedLoc, false, true);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("budgetMs", BudgetMs);
Report.SetNumberField("poiCount", Pois.Num());
Report.SetNumberField("overBudgetCount", OverBudgetCount);
Report.SetBoolField("passed", OverBudgetCount == 0);
Report.SetArrayField("samples", Samples);

FString OutPath = FPaths::ProjectSavedDir() + "QAReports/PatrolFrameTimeBudget.json";
FFileHelper::SaveStringToFile(Report.SaveToString(false), OutPath);
Report.SetStringField("reportPath", OutPath);

UE_LOGFMT(LogAngelscript, Log, "Patrol frame-time monitor checked {} POIs ({} over {}ms budget).", Pois.Num(), OverBudgetCount, BudgetMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
