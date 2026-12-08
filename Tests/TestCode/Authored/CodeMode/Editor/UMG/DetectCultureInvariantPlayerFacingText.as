/**
 * @version v1
 * @summary Flags player-facing widget texts mistakenly marked as culture-invariant despite containing alphabetic prose.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * detect-culture-invariant-player-facing-text
 */
/**
 * @begin detect-culture-invariant-player-facing-text
 * @summary Flags player-facing widget texts mistakenly marked as culture-invariant despite containing alphabetic prose.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray SuspiciousInvariant;
int32 CheckedWidgets = 0;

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
		UTextBlock Txt = Cast<UTextBlock>(Widgets[w]);
		if (Txt == nullptr)
		{
			continue;
		}

		CheckedWidgets++;
		const FText& Value = Txt.GetText();
		if (!Value.IsCultureInvariant())
		{
			continue;
		}

		FString Str = Value.ToString().TrimStartAndEnd();
		bool bContainsWordChars = false;
		int32 LetterCount = 0;
		for (int32 ch = 0; ch < Str.Len(); ++ch)
		{
			FString Slice = Str.Mid(ch, 1);
			if (Slice.Compare("a", ESearchCase::IgnoreCase) >= 0 && Slice.Compare("z", ESearchCase::IgnoreCase) <= 0)
			{
				LetterCount++;
			}
		}
		bContainsWordChars = LetterCount >= 3;

		if (bContainsWordChars)
		{
			FJsonObject Item;
			Item.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Item.SetStringField("widget", Txt.GetName());
			Item.SetStringField("invariantText", Str.Left(64));
			Item.SetNumberField("letterCount", LetterCount);
			SuspiciousInvariant.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedTextBlocks", CheckedWidgets);
Report.SetNumberField("suspiciousInvariantCount", SuspiciousInvariant.Num());
Report.SetArrayField("suspiciousInvariant", SuspiciousInvariant);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} TextBlocks; found {} culture-invariant strings containing prose.", CheckedWidgets, SuspiciousInvariant.Num());
/** @end */
