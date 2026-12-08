/**
 * @version v1
 * @summary Audits live UUserWidget text blocks via FTextInspector to verify StringTable references resolve and flag raw unlocalized strings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StringTables
 * @topic Cap:UMGTreeInspect
 *
 * validate-live-widget-string-table-ref-valid
 */
/**
 * @begin validate-live-widget-string-table-ref-valid
 * @summary Traverses active UUserWidget trees in the current world, inspecting UTextBlock text provenance for broken StringTable keys and raw hardcoded text.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for live widget StringTable audit.");
}

TArray<UUserWidget> ActiveWidgets;
UMGAudit::GetActiveUserWidgets(World, ActiveWidgets);

FJsonArray BrokenTableRefs;
FJsonArray RawHardcodedTexts;
int32 InspectedTextBlocks = 0;

for (int32 w = 0; w < ActiveWidgets.Num(); ++w)
{
	UUserWidget UserWidget = ActiveWidgets[w];
	if (UserWidget == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	UserWidget.GetAllWidgets(AllWidgets);

	for (int32 i = 0; i < AllWidgets.Num(); ++i)
	{
		UTextBlock TextBlock = Cast<UTextBlock>(AllWidgets[i]);
		if (TextBlock == nullptr)
		{
			continue;
		}

		InspectedTextBlocks++;
		FText CurrentText = TextBlock.GetText();
		if (CurrentText.IsEmpty())
		{
			continue;
		}

		FName TableId;
		FString Key;
		bool bFromTable = TextInspector::GetTableIdAndKey(CurrentText, TableId, Key);
		if (bFromTable)
		{
			if (!StringTableDebug::DoesEntryExist(TableId, Key))
			{
				FJsonObject Broken;
				Broken.SetStringField("widget", UserWidget.GetName());
				Broken.SetStringField("textBlock", TextBlock.GetName());
				Broken.SetStringField("tableId", TableId.ToString());
				Broken.SetStringField("key", Key);
				BrokenTableRefs.AddObject(Broken);
			}
		}
		else if (TextInspector::IsCultureInvariant(CurrentText) == false && TextInspector::GetKey(CurrentText).IsEmpty())
		{
			FJsonObject RawItem;
			RawItem.SetStringField("widget", UserWidget.GetName());
			RawItem.SetStringField("textBlock", TextBlock.GetName());
			RawItem.SetStringField("text", CurrentText.ToString().Left(64));
			RawHardcodedTexts.AddObject(RawItem);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeUserWidgets", ActiveWidgets.Num());
Report.SetNumberField("inspectedTextBlocks", InspectedTextBlocks);
Report.SetNumberField("brokenTableRefCount", BrokenTableRefs.Num());
Report.SetNumberField("rawHardcodedTextCount", RawHardcodedTexts.Num());
Report.SetArrayField("brokenTableRefs", BrokenTableRefs);
Report.SetArrayField("rawHardcodedTexts", RawHardcodedTexts);

UE_LOGFMT(LogAngelscript, Log, "Live widget StringTable audit: {} text blocks across {} widgets; {} broken table keys, {} raw hardcoded texts.", InspectedTextBlocks, ActiveWidgets.Num(), BrokenTableRefs.Num(), RawHardcodedTexts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
