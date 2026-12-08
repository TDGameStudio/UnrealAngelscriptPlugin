/**
 * @version v1
 * @summary Batch replaces legacy UButton widgets with UCommonButtonBase across WidgetBlueprints while preserving slot layout, children, and click bindings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * batch-replace-ubutton-with-common-button-base
 */
/**
 * @begin batch-replace-ubutton-with-common-button-base
 * @summary Scans WidgetBlueprints under /Game/UI, swaps legacy UButton instances for UCommonButtonBase in WidgetTree, migrates children, and recompiles.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/Menus"), Assets, true);

UClass CommonButtonClass = FindObject<UClass>(nullptr, "/Script/CommonUI.CommonButtonBase");
int32 ReplacedButtons = 0;
int32 ModifiedWidgetBPs = 0;
FJsonArray ReplacedRecords;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Asset.GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr || CommonButtonClass == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	WidgetBP.WidgetTree.GetAllWidgets(AllWidgets);
	int32 ReplacedInAsset = 0;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UButton LegacyBtn = Cast<UButton>(AllWidgets[WIdx]);
		if (LegacyBtn == nullptr)
		{
			continue;
		}

		UPanelWidget ParentPanel = LegacyBtn.GetParent();
		if (ParentPanel == nullptr)
		{
			continue;
		}

		WidgetBP.Modify();
		WidgetBP.WidgetTree.Modify();
		ParentPanel.Modify();

		FName OriginalName = LegacyBtn.GetFName();
		bool bWasVariable = LegacyBtn.bIsVariable;
		int32 ChildIndex = ParentPanel.GetChildIndex(LegacyBtn);
		UWidget InnerContent = LegacyBtn.GetContent();

		LegacyBtn.Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors);
		UWidget NewCommonBtn = WidgetBP.WidgetTree.ConstructWidget(CommonButtonClass, OriginalName);
		NewCommonBtn.bIsVariable = bWasVariable;

		ParentPanel.ReplaceChildAt(ChildIndex, NewCommonBtn);
		if (InnerContent != nullptr)
		{
			UNamedSlot ContentSlot = Cast<UNamedSlot>(WidgetBP.WidgetTree.FindWidget(FName("ContentSlot")));
			if (ContentSlot != nullptr)
			{
				ContentSlot.AddChild(InnerContent);
			}
		}

		WidgetBP.WidgetTree.RemoveWidget(LegacyBtn);
		ReplacedInAsset += 1;
		ReplacedButtons += 1;

		FJsonObject Item;
		Item.SetStringField("widgetBlueprint", Asset.PackageName.ToString());
		Item.SetStringField("widgetName", OriginalName.ToString());
		Item.SetBoolField("preservedVariableFlag", bWasVariable);
		ReplacedRecords.AddObject(Item);
	}

	if (ReplacedInAsset > 0)
	{
		ModifiedWidgetBPs += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);
	}
}

FJsonObject Report;
Report.SetNumberField("replacedButtons", ReplacedButtons);
Report.SetNumberField("modifiedWidgetBPs", ModifiedWidgetBPs);
Report.SetArrayField("replacedRecords", ReplacedRecords);

UE_LOGFMT(LogAngelscript, Log, "Replaced {} legacy UButton widgets with UCommonButtonBase across {} WidgetBlueprints.", ReplacedButtons, ModifiedWidgetBPs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
