/**
 * @version v1
 * @summary Validates every FBlackboardKeySelector on UBehaviorTree nodes against the assigned UBlackboardData for missing keys or type mismatches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-blackboard-key-selector-mismatches
 */
/**
 * @begin check-bt-blackboard-key-selector-mismatches
 * @summary Inspects FBlackboardKeySelector properties on all tasks, decorators, and services in UBehaviorTree assets and checks key existence and UBlackboardKeyType compatibility.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Mismatches;
int32 ScannedTrees = 0;
int32 CheckedSelectors = 0;
int32 MissingKeyCount = 0;
int32 TypeMismatchCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BehaviorTree"))
	{
		continue;
	}

	UBehaviorTree Tree = Cast<UBehaviorTree>(Assets[Index].GetAsset());
	if (Tree == nullptr || Tree.BlackboardAsset == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	TArray<FString> NodeNames;
	TArray<FString> PropertyNames;
	TArray<FName> SelectedKeys;
	TArray<FString> ExpectedKeyTypes;
	TArray<FString> ActualKeyTypes;
	TArray<FString> IssueKinds;
	BehaviorTreeAudit::ValidateKeySelectors(Tree, NodeNames, PropertyNames, SelectedKeys, ExpectedKeyTypes, ActualKeyTypes, IssueKinds);

	CheckedSelectors += NodeNames.Num();
	for (int32 SIdx = 0; SIdx < IssueKinds.Num(); ++SIdx)
	{
		if (IssueKinds[SIdx].IsEmpty())
		{
			continue;
		}

		if (IssueKinds[SIdx] == "MissingKey")
		{
			MissingKeyCount += 1;
		}
		else
		{
			TypeMismatchCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("behaviorTree", Tree.GetPathName());
		Item.SetStringField("blackboard", Tree.BlackboardAsset.GetPathName());
		Item.SetStringField("nodeName", NodeNames[SIdx]);
		Item.SetStringField("selectorProperty", PropertyNames[SIdx]);
		Item.SetStringField("selectedKey", SelectedKeys[SIdx].ToString());
		Item.SetStringField("expectedType", ExpectedKeyTypes[SIdx]);
		Item.SetStringField("actualType", ActualKeyTypes[SIdx]);
		Item.SetStringField("issue", IssueKinds[SIdx]);
		Mismatches.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("checkedSelectors", CheckedSelectors);
Report.SetNumberField("missingKeyCount", MissingKeyCount);
Report.SetNumberField("typeMismatchCount", TypeMismatchCount);
Report.SetArrayField("mismatches", Mismatches);

if (Mismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} BlackboardKeySelector issues ({} missing, {} type mismatches) across {} BehaviorTrees.", Mismatches.Num(), MissingKeyCount, TypeMismatchCount, ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} BlackboardKeySelector bindings across {} BehaviorTrees with zero mismatches.", CheckedSelectors, ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
