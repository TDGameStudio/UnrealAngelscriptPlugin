/**
 * @version v1
 * @summary Audits WidgetBlueprint text widgets for unapproved or engine-default font assets in FSlateFontInfo.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-unapproved-font-assets-in-widgets
 */
/**
 * @begin check-unapproved-font-assets-in-widgets
 * @summary Audits WidgetBlueprint text widgets for unapproved or engine-default font assets in FSlateFontInfo.
 * @topic CodeMode
 */
TArray<FString> ApprovedFontPrefixes;
ApprovedFontPrefixes.Add("/Game/UI/Fonts/PrimarySans");
ApprovedFontPrefixes.Add("/Game/UI/Fonts/DisplaySerif");
ApprovedFontPrefixes.Add("/Game/UI/Fonts/MonoNumeric");

TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray Violations;
int32 AuditedWidgets = 0;
int32 AuditedTextNodes = 0;

for (int32 i = 0; i < WidgetAssets.Num(); ++i)
{
	const FAssetData& Asset = WidgetAssets[i];
	if (Asset.AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	AuditedWidgets++;
	TArray<UWidget> TreeWidgets;
	UMGAudit::GetWidgetTree(Asset.GetSoftObjectPath().ToString(), TreeWidgets);

	for (int32 w = 0; w < TreeWidgets.Num(); ++w)
	{
		UWidget Widget = TreeWidgets[w];
		if (Widget == nullptr)
		{
			continue;
		}

		FSlateFontInfo FontInfo;
		bool bHasFont = false;
		UTextBlock TextBlock = Cast<UTextBlock>(Widget);
		if (TextBlock != nullptr)
		{
			FontInfo = TextBlock.GetFont();
			bHasFont = true;
		}
		else
		{
			UEditableText Editable = Cast<UEditableText>(Widget);
			if (Editable != nullptr)
			{
				FontInfo = Editable.GetFont();
				bHasFont = true;
			}
		}

		if (!bHasFont)
		{
			continue;
		}

		AuditedTextNodes++;
		FString FontPath = FontInfo.FontObject != nullptr ? FontInfo.FontObject.GetPathName() : "None";
		bool bApproved = false;
		for (int32 p = 0; p < ApprovedFontPrefixes.Num(); ++p)
		{
			if (FontPath.StartsWith(ApprovedFontPrefixes[p]))
			{
				bApproved = true;
				break;
			}
		}

		if (!bApproved)
		{
			FJsonObject Entry;
			Entry.SetStringField("asset", Asset.PackageName.ToString());
			Entry.SetStringField("widget", Widget.GetName());
			Entry.SetStringField("fontPath", FontPath);
			Entry.SetStringField("typeface", FontInfo.TypefaceFontName.ToString());
			Entry.SetBoolField("isEngineDefault", FontPath.StartsWith("/Engine/"));
			Violations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedWidgetBlueprints", AuditedWidgets);
Report.SetNumberField("auditedTextNodes", AuditedTextNodes);
Report.SetNumberField("unapprovedFontCount", Violations.Num());
Report.SetArrayField("violations", Violations);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} text nodes across {} WidgetBlueprints; found {} unapproved font references.", AuditedTextNodes, AuditedWidgets, Violations.Num());
/** @end */
