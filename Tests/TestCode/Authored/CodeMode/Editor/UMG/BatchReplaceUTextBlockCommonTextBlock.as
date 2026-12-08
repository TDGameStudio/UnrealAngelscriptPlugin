/**
 * @version v1
 * @summary Batch replaces legacy UTextBlock widgets with UCommonTextBlock and assigns matching CommonTextStyle classes by font size.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * batch-replace-utextblock-with-common-text-block
 */
/**
 * @begin batch-replace-utextblock-with-common-text-block
 * @summary Converts UTextBlock instances in WidgetBlueprints into UCommonTextBlock, preserving localized FText and assigning design-system text styles.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

UClass CommonTextClass = FindObject<UClass>(nullptr, "/Script/CommonUI.CommonTextBlock");
UClass HeadingStyleClass = FindObject<UClass>(nullptr, "/Game/UI/Styles/TextStyle_Heading.TextStyle_Heading_C");
UClass BodyStyleClass = FindObject<UClass>(nullptr, "/Game/UI/Styles/TextStyle_Body.TextStyle_Body_C");
UClass CaptionStyleClass = FindObject<UClass>(nullptr, "/Game/UI/Styles/TextStyle_Caption.TextStyle_Caption_C");

int32 ConvertedTextBlocks = 0;
int32 ModifiedWidgetBPs = 0;
FJsonArray StyleAssignments;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Asset.GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr || CommonTextClass == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	WidgetBP.WidgetTree.GetAllWidgets(AllWidgets);
	int32 ConvertedInAsset = 0;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UTextBlock LegacyText = Cast<UTextBlock>(AllWidgets[WIdx]);
		if (LegacyText == nullptr || LegacyText.IsA(CommonTextClass))
		{
			continue;
		}

		UPanelWidget ParentPanel = LegacyText.GetParent();
		if (ParentPanel == nullptr)
		{
			continue;
		}

		WidgetBP.Modify();
		WidgetBP.WidgetTree.Modify();
		ParentPanel.Modify();

		FName OrigName = LegacyText.GetFName();
		FText PreservedText = LegacyText.GetText();
		float32 LegacyFontSize = LegacyText.GetFont().Size;
		bool bWasVar = LegacyText.bIsVariable;
		int32 SlotIndex = ParentPanel.GetChildIndex(LegacyText);

		LegacyText.Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors);
		UCommonTextBlock NewCommonText = Cast<UCommonTextBlock>(WidgetBP.WidgetTree.ConstructWidget(CommonTextClass, OrigName));
		NewCommonText.bIsVariable = bWasVar;
		NewCommonText.SetText(PreservedText);

		UClass ChosenStyle = BodyStyleClass;
		FString StyleTier = "Body";
		if (LegacyFontSize >= 24.0f)
		{
			ChosenStyle = HeadingStyleClass;
			StyleTier = "Heading";
		}
		else if (LegacyFontSize <= 13.0f)
		{
			ChosenStyle = CaptionStyleClass;
			StyleTier = "Caption";
		}

		if (ChosenStyle != nullptr)
		{
			NewCommonText.SetStyle(ChosenStyle);
		}

		ParentPanel.ReplaceChildAt(SlotIndex, NewCommonText);
		WidgetBP.WidgetTree.RemoveWidget(LegacyText);
		ConvertedInAsset += 1;
		ConvertedTextBlocks += 1;

		FJsonObject Item;
		Item.SetStringField("widgetBlueprint", Asset.PackageName.ToString());
		Item.SetStringField("widgetName", OrigName.ToString());
		Item.SetNumberField("legacyFontSize", LegacyFontSize);
		Item.SetStringField("assignedStyleTier", StyleTier);
		StyleAssignments.AddObject(Item);
	}

	if (ConvertedInAsset > 0)
	{
		ModifiedWidgetBPs += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);
	}
}

FJsonObject Report;
Report.SetNumberField("convertedTextBlocks", ConvertedTextBlocks);
Report.SetNumberField("modifiedWidgetBPs", ModifiedWidgetBPs);
Report.SetArrayField("styleAssignments", StyleAssignments);

UE_LOGFMT(LogAngelscript, Log, "Converted {} UTextBlock widgets to UCommonTextBlock across {} WidgetBlueprints.", ConvertedTextBlocks, ModifiedWidgetBPs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
