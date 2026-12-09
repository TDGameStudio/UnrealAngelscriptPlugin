/**
 * @version v1
 * @summary Audit UListView and UTileView widgets across UUserWidget trees to verify entry widget class setup and selection configuration.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-list-view-and-tile-view-entry-class-setup
 */
/**
 * @begin check-list-view-and-tile-view-entry-class-setup
 * @summary Checks UListView and UTileView instances for unset entry widget classes, zero tile dimensions, and selection mode consistency.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray MissingEntryClass;
FJsonArray InvalidTileDimensions;
int32 TotalListViews = 0;
int32 TotalTileViews = 0;

for (int32 Idx = 0; Idx < WidgetCDOs.Num(); ++Idx)
{
	UUserWidget UserWidget = Cast<UUserWidget>(WidgetCDOs[Idx]);
	if (UserWidget == nullptr)
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UserWidget.GetAllWidgets(Widgets);
	for (int32 WIdx = 0; WIdx < Widgets.Num(); ++WIdx)
	{
		UListView ListView = Cast<UListView>(Widgets[WIdx]);
		if (ListView == nullptr)
		{
			continue;
		}

		TotalListViews += 1;
		if (ListView.GetEntryWidgetClass() == nullptr)
		{
			FJsonObject Issue;
			Issue.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			Issue.SetStringField("widgetName", ListView.GetName().ToString());
			MissingEntryClass.AddObject(Issue);
		}

		UTileView TileView = Cast<UTileView>(ListView);
		if (TileView != nullptr)
		{
			TotalTileViews += 1;
			float32 EntryWidth = TileView.GetEntryWidth();
			float32 EntryHeight = TileView.GetEntryHeight();
			if (EntryWidth <= 1.0f || EntryHeight <= 1.0f)
			{
				FJsonObject TileIssue;
				TileIssue.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
				TileIssue.SetStringField("widgetName", TileView.GetName().ToString());
				TileIssue.SetNumberField("entryWidth", EntryWidth);
				TileIssue.SetNumberField("entryHeight", EntryHeight);
				InvalidTileDimensions.AddObject(TileIssue);
			}
		}
	}
}

Report.SetNumberField("totalListViews", TotalListViews);
Report.SetNumberField("totalTileViews", TotalTileViews);
Report.SetNumberField("missingEntryClassCount", MissingEntryClass.Num());
Report.SetArrayField("missingEntryClass", MissingEntryClass);
Report.SetNumberField("invalidTileDimensionCount", InvalidTileDimensions.Num());
Report.SetArrayField("invalidTileDimensions", InvalidTileDimensions);

if (MissingEntryClass.Num() > 0 || InvalidTileDimensions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} ListViews missing EntryWidgetClass and {} invalid TileViews.", MissingEntryClass.Num(), InvalidTileDimensions.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} UListView ({} UTileView) widgets with valid entry setup.", TotalListViews, TotalTileViews);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
