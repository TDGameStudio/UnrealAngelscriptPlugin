/**
 * @version v1
 * @summary Cross-checks RichTextBlock markup tags against their assigned FRichTextStyleRow DataTable for broken styles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-rich-text-style-table-consistency
 */
/**
 * @begin check-rich-text-style-table-consistency
 * @summary Cross-checks RichTextBlock markup tags against their assigned FRichTextStyleRow DataTable for broken styles.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray BrokenRichText;
int32 RichTextChecked = 0;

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
		URichTextBlock RichText = Cast<URichTextBlock>(Widgets[w]);
		if (RichText == nullptr)
		{
			continue;
		}

		RichTextChecked++;
		UDataTable StyleSet = RichText.GetTextStyleSet();
		if (StyleSet == nullptr)
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Issue.SetStringField("widget", RichText.GetName());
			Issue.SetStringField("reason", "MissingTextStyleSet");
			BrokenRichText.AddObject(Issue);
			continue;
		}

		TArray<FName> ValidRows = StyleSet.GetRowNames();
		bool bHasDefaultRow = ValidRows.Contains(FName("Default"));
		FString SampleText = RichText.GetText().ToString();

		FJsonArray MissingTags;
		int32 SearchPos = 0;
		while (SearchPos < SampleText.Len())
		{
			int32 OpenIdx = SampleText.Find("<", ESearchCase::IgnoreCase, ESearchDir::FromStart, SearchPos);
			if (OpenIdx < 0)
			{
				break;
			}
			int32 CloseIdx = SampleText.Find(">", ESearchCase::IgnoreCase, ESearchDir::FromStart, OpenIdx + 1);
			if (CloseIdx < 0)
			{
				break;
			}

			FString TagToken = SampleText.Mid(OpenIdx + 1, CloseIdx - OpenIdx - 1);
			if (!TagToken.StartsWith("/") && !TagToken.Contains("=") && TagToken.Len() > 0)
			{
				if (!ValidRows.Contains(FName(TagToken)))
				{
					MissingTags.AddString(TagToken);
				}
			}
			SearchPos = CloseIdx + 1;
		}

		if (!bHasDefaultRow || MissingTags.Num() > 0)
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Issue.SetStringField("widget", RichText.GetName());
			Issue.SetStringField("styleTable", StyleSet.GetPathName());
			Issue.SetBoolField("hasDefaultRow", bHasDefaultRow);
			Issue.SetArrayField("missingStyleTags", MissingTags);
			BrokenRichText.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("richTextBlocksChecked", RichTextChecked);
Report.SetNumberField("issueCount", BrokenRichText.Num());
Report.SetArrayField("issues", BrokenRichText);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Checked {} RichTextBlocks; found {} style table or markup mismatches.", RichTextChecked, BrokenRichText.Num());
/** @end */
