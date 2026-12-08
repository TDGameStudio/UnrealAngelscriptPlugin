/**
 * @version v1
 * @summary Audits UFont composite font assets for missing fallback and sub-typeface coverage across CJK and Cyrillic cultures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 *
 * check-missing-composite-font-fallbacks
 */
/**
 * @begin check-missing-composite-font-fallbacks
 * @summary Audits UFont composite font assets for missing fallback and sub-typeface coverage across CJK and Cyrillic cultures.
 * @topic CodeMode
 */
TArray<FString> RequiredCultures;
RequiredCultures.Add("ja");
RequiredCultures.Add("ko");
RequiredCultures.Add("zh-Hans");
RequiredCultures.Add("ru");

TArray<FAssetData> FontAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/Fonts"), FontAssets, true);

FJsonArray IncompleteFonts;
int32 InspectedFonts = 0;

for (int32 i = 0; i < FontAssets.Num(); ++i)
{
	if (FontAssets[i].AssetClassPath.GetAssetName() != FName("Font"))
	{
		continue;
	}

	UFont FontAsset = Cast<UFont>(FontAssets[i].GetAsset());
	if (FontAsset == nullptr)
	{
		continue;
	}

	InspectedFonts++;
	const FCompositeFont& Composite = FontAsset.GetCompositeFont();
	bool bHasFallback = Composite.FallbackTypeface.Typeface.Fonts.Num() > 0;

	FJsonArray MissingCultures;
	for (int32 c = 0; c < RequiredCultures.Num(); ++c)
	{
		bool bCovered = false;
		for (int32 s = 0; s < Composite.SubTypefaces.Num(); ++s)
		{
			if (Composite.SubTypefaces[s].Cultures.Contains(RequiredCultures[c]))
			{
				bCovered = true;
				break;
			}
		}
		if (!bCovered)
		{
			MissingCultures.AddString(RequiredCultures[c]);
		}
	}

	if (!bHasFallback || MissingCultures.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("fontAsset", FontAssets[i].PackageName.ToString());
		Entry.SetBoolField("hasFallbackTypeface", bHasFallback);
		Entry.SetNumberField("subTypefaceCount", Composite.SubTypefaces.Num());
		Entry.SetArrayField("missingCultures", MissingCultures);
		IncompleteFonts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFonts", InspectedFonts);
Report.SetNumberField("incompleteFontCount", IncompleteFonts.Num());
Report.SetArrayField("incompleteFonts", IncompleteFonts);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Inspected {} UFont assets; {} lack fallback or required regional sub-typefaces.", InspectedFonts, IncompleteFonts.Num());
/** @end */
