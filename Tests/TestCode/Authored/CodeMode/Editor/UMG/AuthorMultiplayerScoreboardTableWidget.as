/**
 * @version v1
 * @summary Authors a multiplayer match scoreboard WidgetBlueprint with team headers, UGridPanel stat columns, and alternating player row borders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * author-multiplayer-scoreboard-table-widget
 */
/**
 * @begin author-multiplayer-scoreboard-table-widget
 * @summary Creates WBP_HUD_Scoreboard with match timer header, six stat column headers (Player, K, D, A, Ping, Score), and eight pre-formatted player rows.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Multiplayer";
FString AssetName = "WBP_HUD_Scoreboard";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create scoreboard WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UOverlay RootOverlay = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName("ScoreboardOverlay"));
Tree.RootWidget = RootOverlay;

USizeBox BoardSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName("ScoreboardSizeBox"));
BoardSize.SetWidthOverride(980.0f);
UOverlaySlot BoardSlot = RootOverlay.AddChildToOverlay(BoardSize);
BoardSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
BoardSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

UBorder BoardFrame = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("ScoreboardFrame"));
BoardFrame.SetBrushColor(FLinearColor(0.04f, 0.05f, 0.08f, 0.90f));
BoardFrame.SetPadding(FMargin(24.0f, 20.0f, 24.0f, 20.0f));
BoardSize.SetContent(BoardFrame);

UVerticalBox BoardColumn = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("ScoreboardColumn"));
BoardFrame.SetContent(BoardColumn);

UHorizontalBox MatchHeader = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("MatchHeaderRow"));
UVerticalBoxSlot HeaderSlot = BoardColumn.AddChildToVerticalBox(MatchHeader);
HeaderSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));

UTextBlock ModeTitle = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_MatchMode"));
ModeTitle.SetText(FText::FromString("DOMINATION - SECTOR 09"));
ModeTitle.bIsVariable = true;
UHorizontalBoxSlot ModeSlot = MatchHeader.AddChildToHorizontalBox(ModeTitle);
ModeSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

UTextBlock MatchTimer = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_MatchTimer"));
MatchTimer.SetText(FText::FromString("08:42"));
MatchTimer.bIsVariable = true;
MatchHeader.AddChildToHorizontalBox(MatchTimer);

UGridPanel TableGrid = Tree.ConstructWidget<UGridPanel>(UGridPanel::StaticClass(), FName("PlayerStatsGrid"));
TableGrid.bIsVariable = true;
TableGrid.SetColumnFill(0, 3.0f);
TableGrid.SetColumnFill(1, 1.0f);
TableGrid.SetColumnFill(2, 1.0f);
TableGrid.SetColumnFill(3, 1.0f);
TableGrid.SetColumnFill(4, 1.0f);
TableGrid.SetColumnFill(5, 1.5f);
BoardColumn.AddChildToVerticalBox(TableGrid);

TArray<FString> Columns;
Columns.Add("Player");
Columns.Add("K");
Columns.Add("D");
Columns.Add("A");
Columns.Add("Ping");
Columns.Add("Score");

for (int32 Col = 0; Col < Columns.Num(); ++Col)
{
	UTextBlock ColHeader = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Col_{}", Columns[Col])));
	ColHeader.SetText(FText::FromString(Columns[Col]));
	UGridSlot Cell = TableGrid.AddChildToGrid(ColHeader, 0, Col);
	Cell.SetPadding(FMargin(8.0f, 6.0f, 8.0f, 10.0f));
}

int32 PlayerRows = 8;
for (int32 Row = 1; Row <= PlayerRows; ++Row)
{
	FLinearColor RowTint = (Row % 2 == 0)
		? FLinearColor(0.09f, 0.10f, 0.14f, 0.72f)
		: FLinearColor(0.06f, 0.07f, 0.10f, 0.72f);

	for (int32 Col = 0; Col < Columns.Num(); ++Col)
	{
		UBorder CellBg = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName(FString::Format("CellBg_{}_{}", Row, Col)));
		CellBg.SetBrushColor(RowTint);
		CellBg.SetPadding(FMargin(8.0f, 5.0f, 8.0f, 5.0f));

		UTextBlock CellTxt = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_R{}_C{}", Row, Col)));
		CellTxt.SetText(FText::FromString(Col == 0 ? FString::Format("Player_{}", Row) : "0"));
		CellTxt.bIsVariable = true;
		CellBg.SetContent(CellTxt);

		TableGrid.AddChildToGrid(CellBg, Row, Col);
	}
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("columnCount", Columns.Num());
Report.SetNumberField("playerRowCount", PlayerRows);

UE_LOGFMT(LogAngelscript, Log, "Authored multiplayer scoreboard {} with {} columns and {} player rows.", WidgetBP.GetPathName(), Columns.Num(), PlayerRows);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
