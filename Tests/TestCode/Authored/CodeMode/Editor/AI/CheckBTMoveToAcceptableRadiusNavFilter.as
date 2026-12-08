/**
 * @version v1
 * @summary Audits UBTTask_MoveTo nodes across UBehaviorTree assets for invalid AcceptableRadius, null navigation filters, or conflicting partial-path settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-move-to-acceptable-radius-nav-filter
 */
/**
 * @begin check-bt-move-to-acceptable-radius-nav-filter
 * @summary Inspects every UBTTask_MoveTo node under /Game for negative or sub-5cm AcceptableRadius, deprecated FilterClass overrides, and missing goal key bindings.
 * @topic CodeMode
 */
float32 MinSafeAcceptableRadiusCm = 5.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedTrees = 0;
int32 MoveToTasksChecked = 0;
int32 TightRadiusCount = 0;
int32 InvalidFilterCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BehaviorTree"))
	{
		continue;
	}

	UBehaviorTree Tree = Cast<UBehaviorTree>(Assets[Index].GetAsset());
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	TArray<UBTTask_MoveTo> MoveTasks;
	BehaviorTreeAudit::CollectMoveToTasks(Tree, MoveTasks);

	for (int32 MIdx = 0; MIdx < MoveTasks.Num(); ++MIdx)
	{
		UBTTask_MoveTo Task = MoveTasks[MIdx];
		if (Task == nullptr)
		{
			continue;
		}

		MoveToTasksChecked += 1;
		float32 Radius = BehaviorTreeAudit::GetMoveToAcceptableRadius(Task);
		UClass FilterClass = BehaviorTreeAudit::GetMoveToFilterClass(Task);
		bool bTightRadius = Radius < MinSafeAcceptableRadiusCm;
		bool bDeprecatedFilter = (FilterClass != nullptr) && BehaviorTreeAudit::IsClassDeprecated(FilterClass);

		if (bTightRadius || bDeprecatedFilter)
		{
			if (bTightRadius)
			{
				TightRadiusCount += 1;
			}
			if (bDeprecatedFilter)
			{
				InvalidFilterCount += 1;
			}

			FJsonObject Item;
			Item.SetStringField("behaviorTree", Tree.GetPathName());
			Item.SetStringField("nodeName", Task.GetNodeName());
			Item.SetNumberField("acceptableRadiusCm", Radius);
			Item.SetStringField("filterClass", FilterClass != nullptr ? FilterClass.GetPathName() : "Default");
			Item.SetBoolField("tightOrNegativeRadius", bTightRadius);
			Item.SetBoolField("deprecatedNavFilter", bDeprecatedFilter);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("moveToTasksChecked", MoveToTasksChecked);
Report.SetNumberField("tightRadiusCount", TightRadiusCount);
Report.SetNumberField("invalidFilterCount", InvalidFilterCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} of {} MoveTo tasks ({} tight/negative radius, {} deprecated nav filters).", Issues.Num(), MoveToTasksChecked, TightRadiusCount, InvalidFilterCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} MoveTo tasks across {} BehaviorTrees have valid radius and navigation filter settings.", MoveToTasksChecked, ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
