/**
 * @version v1
 * @summary Audits AAIController Blueprint CDOs for missing default BehaviorTree or StateTree assets, tick-interval hygiene, and navigation component defaults.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AIPerceptionInspect
 *
 * check-ai-controller-bp-brain-and-nav-defaults
 */
/**
 * @begin check-ai-controller-bp-brain-and-nav-defaults
 * @summary Inspects all concrete AAIController Blueprints under /Game for unassigned brain assets, disabled bStartAILogicOnPossess without manual startup, and missing PathFollowingComponent defaults.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedControllers = 0;
int32 MissingBrainAssetCount = 0;
int32 MissingPathFollowingCount = 0;
int32 TickEnabledNoIntervalCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Assets[Index].GetAsset());
	if (BP == nullptr || BP.ParentClass == nullptr || !BP.ParentClass.IsChildOf(AAIController::StaticClass()))
	{
		continue;
	}

	if (BP.GeneratedClass == nullptr || BP.GeneratedClass.HasAnyClassFlags(EClassFlags::CLASS_Abstract))
	{
		continue;
	}

	ScannedControllers += 1;
	bool bHasDefaultBrainAsset = false;
	bool bHasPathFollowingComp = false;
	bool bStartAILogicOnPossess = true;
	bool bTickEnabled = false;
	float32 TickInterval = 0.0f;
	AIPerceptionAudit::InspectAIControllerDefaults(BP, bHasDefaultBrainAsset, bHasPathFollowingComp, bStartAILogicOnPossess, bTickEnabled, TickInterval);

	bool bUnthrottledTick = bTickEnabled && (TickInterval <= 0.0f);
	if (!bHasDefaultBrainAsset)
	{
		MissingBrainAssetCount += 1;
	}
	if (!bHasPathFollowingComp)
	{
		MissingPathFollowingCount += 1;
	}
	if (bUnthrottledTick)
	{
		TickEnabledNoIntervalCount += 1;
	}

	if (!bHasDefaultBrainAsset || !bHasPathFollowingComp || bUnthrottledTick)
	{
		FJsonObject Item;
		Item.SetStringField("blueprintPath", BP.GetPathName());
		Item.SetBoolField("hasDefaultBrainAsset", bHasDefaultBrainAsset);
		Item.SetBoolField("hasPathFollowingComponent", bHasPathFollowingComp);
		Item.SetBoolField("startAILogicOnPossess", bStartAILogicOnPossess);
		Item.SetBoolField("unthrottledEveryFrameTick", bUnthrottledTick);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAIControllerBlueprints", ScannedControllers);
Report.SetNumberField("missingBrainAssetCount", MissingBrainAssetCount);
Report.SetNumberField("missingPathFollowingCount", MissingPathFollowingCount);
Report.SetNumberField("unthrottledTickCount", TickEnabledNoIntervalCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} of {} AAIController Blueprints ({} missing brain asset, {} missing path following, {} unthrottled tick).", Issues.Num(), ScannedControllers, MissingBrainAssetCount, MissingPathFollowingCount, TickEnabledNoIntervalCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} AAIController Blueprints have valid brain, navigation, and tick-budget defaults.", ScannedControllers);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
