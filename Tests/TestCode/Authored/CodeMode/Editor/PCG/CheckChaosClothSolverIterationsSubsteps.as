/**
 * @version v1
 * @summary Audits ChaosClothAsset Dataflow solver config nodes for excessive substeps or constraint iterations exceeding character CPU budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataflowCloth
 *
 * check-chaos-cloth-solver-iterations-substeps
 */
/**
 * @begin check-chaos-cloth-solver-iterations-substeps
 * @summary Checks FChaosClothAssetSimulationSolverConfigNode parameters across cloth assets and flags NumSubsteps above 2 or NumIterations above 4.
 * @topic CodeMode
 */
int32 MaxSolverSubsteps = 2;
int32 MaxSolverIterations = 4;

TArray<FAssetData> ClothAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), ClothAssets, true);

FJsonArray OverBudgetSolvers;
int32 AuditedAssets = 0;

for (int32 Index = 0; Index < ClothAssets.Num(); ++Index)
{
	UChaosClothAsset ClothAsset = Cast<UChaosClothAsset>(ClothAssets[Index].GetAsset());
	if (ClothAsset == nullptr)
	{
		continue;
	}

	AuditedAssets += 1;
	FChaosClothSolverConfig Solver = DataflowAudit::GetClothSolverConfig(ClothAsset);
	int32 TotalConstraintPasses = Solver.NumSubsteps * Solver.NumIterations;

	if (Solver.NumSubsteps > MaxSolverSubsteps || Solver.NumIterations > MaxSolverIterations)
	{
		FJsonObject Entry;
		Entry.SetStringField("clothAssetPath", ClothAsset.GetPathName());
		Entry.SetNumberField("numSubsteps", Solver.NumSubsteps);
		Entry.SetNumberField("numIterations", Solver.NumIterations);
		Entry.SetNumberField("totalConstraintPasses", TotalConstraintPasses);
		Entry.SetBoolField("useDynamicSubstepping", Solver.bUseDynamicSubstepping);
		OverBudgetSolvers.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedClothAssets", AuditedAssets);
Report.SetNumberField("overBudgetCount", OverBudgetSolvers.Num());
Report.SetArrayField("overBudgetSolvers", OverBudgetSolvers);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ChaosCloth solver configs; {} exceed substep or iteration budgets.", AuditedAssets, OverBudgetSolvers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
