/**
 * @version v1
 * @summary Audits UGroomAsset physics solver substeps, constraint iterations, and guide-to-strand ratios on simulated hair groups.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GroomInspect
 *
 * check-groom-physics-solver-substeps-iteration
 */
/**
 * @begin check-groom-physics-solver-substeps-iteration
 * @summary Inspects FHairSimulationSettings across physics-enabled groom groups to catch excessive Niagara solver substeps or high guide strand counts.
 * @topic CodeMode
 */
int32 MaxSolverSubsteps = 5;
int32 MaxSolverIterations = 8;
float32 MaxGuideToRenderRatio = 0.20f;

TArray<FAssetData> GroomAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/HairStrandsCore"), FName("GroomAsset")), GroomAssets);

FJsonArray ExpensivePhysicsGroups;
int32 PhysicsEnabledGroups = 0;
int32 InspectedGrooms = 0;

for (int32 Index = 0; Index < GroomAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", GroomAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UGroomAsset Groom = Cast<UGroomAsset>(GroomAssets[Index].GetAsset());
	if (Groom == nullptr)
	{
		continue;
	}

	InspectedGrooms += 1;
	int32 GroupCount = GroomAudit::GetHairGroupCount(Groom);
	for (int32 GroupIndex = 0; GroupIndex < GroupCount; ++GroupIndex)
	{
		if (!GroomAudit::IsPhysicsSimulationEnabled(Groom, GroupIndex))
		{
			continue;
		}

		PhysicsEnabledGroups += 1;
		int32 Substeps = GroomAudit::GetSolverSubSteps(Groom, GroupIndex);
		int32 Iterations = GroomAudit::GetSolverIterationCount(Groom, GroupIndex);
		int32 RenderStrands = GroomAudit::GetGroupCurveCount(Groom, GroupIndex);
		int32 GuideStrands = GroomAudit::GetGroupGuideCount(Groom, GroupIndex);
		float32 GuideRatio = (RenderStrands > 0) ? (float32(GuideStrands) / float32(RenderStrands)) : 0.0f;

		if (Substeps > MaxSolverSubsteps || Iterations > MaxSolverIterations || GuideRatio > MaxGuideToRenderRatio)
		{
			FJsonObject Entry;
			Entry.SetStringField("groomPath", Groom.GetPathName());
			Entry.SetNumberField("groupIndex", GroupIndex);
			Entry.SetNumberField("substeps", Substeps);
			Entry.SetNumberField("iterations", Iterations);
			Entry.SetNumberField("guideStrands", GuideStrands);
			Entry.SetNumberField("renderStrands", RenderStrands);
			Entry.SetNumberField("guideRatio", GuideRatio);
			ExpensivePhysicsGroups.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedGrooms", InspectedGrooms);
Report.SetNumberField("physicsEnabledGroups", PhysicsEnabledGroups);
Report.SetNumberField("maxSolverSubsteps", MaxSolverSubsteps);
Report.SetNumberField("maxSolverIterations", MaxSolverIterations);
Report.SetNumberField("overBudgetGroupCount", ExpensivePhysicsGroups.Num());
Report.SetArrayField("expensivePhysicsGroups", ExpensivePhysicsGroups);

if (ExpensivePhysicsGroups.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Groom physics audit flagged {} simulated groups exceeding substep, iteration, or guide ratio budgets.", ExpensivePhysicsGroups.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} simulated groom groups across {} assets are within physics solver budgets.", PhysicsEnabledGroups, InspectedGrooms);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
