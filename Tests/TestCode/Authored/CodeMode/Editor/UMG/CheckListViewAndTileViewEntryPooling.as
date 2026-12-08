/**
 * @version v1
 * @summary Audits ListView and TileView entry pooling configuration and flags oversized ScrollBox lists needing virtualization.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-list-view-and-tile-view-entry-pooling
 */
/**
 * @begin check-list-view-and-tile-view-entry-pooling
 * @summary Audits ListView and TileView entry pooling configuration and flags oversized ScrollBox lists needing virtualization.
 * @topic CodeMode
 */
const int32 MaxUnvirtualizedScrollChildren = 25;
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray ListFindings;
int32 ListViewsAudited = 0;
int32 ScrollBoxesAudited = 0;

for (int32 i = 0; i < WidgetAssets.Num(); ++i)
{
	if (WidgetAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UMGAudit::GetWidgetTree(WidgetAssets[i].GetSoftObjectPath().ToString(), Widgets);

	for (int32 w = 0; w < Widgets.Num(); ++w)
	{
		UListViewBase ListView = Cast<UListViewBase>(Widgets[w]);
		if (ListView != nullptr)
		{
			ListViewsAudited++;
			UClass EntryClass = ListView.GetEntryWidgetClass();
			bool bMissingEntryClass = EntryClass == nullptr;
			bool bMissingInterface = EntryClass != nullptr && !EntryClass.ImplementsInterface(UUserObjectListEntry::StaticClass());

			if (bMissingEntryClass || bMissingInterface)
			{
				FJsonObject Entry;
				Entry.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
				Entry.SetStringField("widget", ListView.GetName());
				Entry.SetStringField("kind", "ListViewBase");
				Entry.SetBoolField("missingEntryWidgetClass", bMissingEntryClass);
				Entry.SetBoolField("missingListEntryInterface", bMissingInterface);
				ListFindings.AddObject(Entry);
			}
			continue;
		}

		UScrollBox ScrollBox = Cast<UScrollBox>(Widgets[w]);
		if (ScrollBox != nullptr)
		{
			ScrollBoxesAudited++;
			int32 ChildCount = ScrollBox.GetChildrenCount();
			if (ChildCount > MaxUnvirtualizedScrollChildren)
			{
				FJsonObject Entry;
				Entry.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
				Entry.SetStringField("widget", ScrollBox.GetName());
				Entry.SetStringField("kind", "OversizedScrollBox");
				Entry.SetNumberField("staticChildCount", ChildCount);
				ListFindings.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("listViewsAudited", ListViewsAudited);
Report.SetNumberField("scrollBoxesAudited", ScrollBoxesAudited);
Report.SetNumberField("findingCount", ListFindings.Num());
Report.SetArrayField("findings", ListFindings);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} ListViews and {} ScrollBoxes; flagged {} pooling issues.", ListViewsAudited, ScrollBoxesAudited, ListFindings.Num());
/** @end */
