/**
 * @version v1
 * @summary Audits Chaos Cloth solver iteration and substep counts across active garments to flag assets exceeding per-frame animation-physics budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * check-chaos-cloth-solver-iterations
 */
/**
 * @begin check-chaos-cloth-solver-iterations
 * @summary Inspects NumIterations, MaxNumIterations, and NumSubsteps on Chaos Cloth simulation configs to catch over-iterated cloth solvers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth solver iteration audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCount = 0;
int32 OverIteratedCount = 0;
int32 MaxRecommendedWorkFactor = 12;
FJsonArray OverBudgetList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelMeshes;
	Actor.GetComponentsByClass(SkelMeshes);
	for (int32 CompIdx = 0; CompIdx < SkelMeshes.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelMeshes[CompIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		FChaosClothSolverConfig SolverCfg = ChaosClothDebug::GetSolverIterationConfig(Skel);
		if (!SolverCfg.bHasActiveCloth)
		{
			continue;
		}

		AuditedCount++;
		int32 WorkFactor = SolverCfg.NumIterations * SolverCfg.NumSubsteps;
		if (WorkFactor > MaxRecommendedWorkFactor || SolverCfg.MaxNumIterations > 16)
		{
			OverIteratedCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("numIterations", SolverCfg.NumIterations);
			Item.SetNumberField("maxNumIterations", SolverCfg.MaxNumIterations);
			Item.SetNumberField("numSubsteps", SolverCfg.NumSubsteps);
			Item.SetNumberField("workFactor", WorkFactor);
			OverBudgetList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedClothMeshes", AuditedCount);
Report.SetNumberField("overIteratedCount", OverIteratedCount);
Report.SetArrayField("overBudgetSolvers", OverBudgetList);

if (OverIteratedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Cloth components with solver work factor above {}.", OverIteratedCount, MaxRecommendedWorkFactor);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Chaos Cloth components stay within iteration and substep budgets.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
