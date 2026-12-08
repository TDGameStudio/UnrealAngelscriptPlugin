/**
 * @version v1
 * @summary Validates UBTTask_RunBehaviorDynamic injection GameplayTags for empty, unregistered, or duplicated tags within the same UBehaviorTree.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-run-behavior-dynamic-injection-tags
 */
/**
 * @begin check-bt-run-behavior-dynamic-injection-tags
 * @summary Audits all UBTTask_RunBehaviorDynamic nodes across UBehaviorTree assets to catch empty InjectionTag values, invalid GameplayTags, and duplicate tags in one tree.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Violations;
int32 ScannedTrees = 0;
int32 DynamicTasksChecked = 0;
int32 EmptyTagCount = 0;
int32 DuplicateTagCount = 0;
int32 UnregisteredTagCount = 0;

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
	TArray<FString> TaskNodeNames;
	TArray<FGameplayTag> InjectionTags;
	BehaviorTreeAudit::CollectDynamicSubtreeTags(Tree, TaskNodeNames, InjectionTags);

	TMap<FString, int32> TagSeenCounts;
	for (int32 TIdx = 0; TIdx < InjectionTags.Num(); ++TIdx)
	{
		DynamicTasksChecked += 1;
		FGameplayTag Tag = InjectionTags[TIdx];
		FString NodeName = TIdx < TaskNodeNames.Num() ? TaskNodeNames[TIdx] : "RunBehaviorDynamic";

		if (!Tag.IsValid())
		{
			EmptyTagCount += 1;
			FJsonObject Item;
			Item.SetStringField("behaviorTree", Tree.GetPathName());
			Item.SetStringField("nodeName", NodeName);
			Item.SetStringField("issue", "EmptyInjectionTag");
			Violations.AddObject(Item);
			continue;
		}

		FString TagStr = Tag.ToString();
		if (!BehaviorTreeAudit::IsGameplayTagRegistered(Tag))
		{
			UnregisteredTagCount += 1;
			FJsonObject Item;
			Item.SetStringField("behaviorTree", Tree.GetPathName());
			Item.SetStringField("nodeName", NodeName);
			Item.SetStringField("injectionTag", TagStr);
			Item.SetStringField("issue", "UnregisteredGameplayTag");
			Violations.AddObject(Item);
		}

		int32 SeenCount = 0;
		TagSeenCounts.Find(TagStr, SeenCount);
		if (SeenCount >= 1)
		{
			DuplicateTagCount += 1;
			FJsonObject Item;
			Item.SetStringField("behaviorTree", Tree.GetPathName());
			Item.SetStringField("nodeName", NodeName);
			Item.SetStringField("injectionTag", TagStr);
			Item.SetStringField("issue", "DuplicateInjectionTagInTree");
			Violations.AddObject(Item);
		}
		TagSeenCounts.Add(TagStr, SeenCount + 1);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("dynamicTasksChecked", DynamicTasksChecked);
Report.SetNumberField("emptyTagCount", EmptyTagCount);
Report.SetNumberField("unregisteredTagCount", UnregisteredTagCount);
Report.SetNumberField("duplicateTagCount", DuplicateTagCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} RunBehaviorDynamic injection tag issues across {} dynamic tasks.", Violations.Num(), DynamicTasksChecked);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} RunBehaviorDynamic injection tags across {} BehaviorTrees are valid and unique.", DynamicTasksChecked, ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
