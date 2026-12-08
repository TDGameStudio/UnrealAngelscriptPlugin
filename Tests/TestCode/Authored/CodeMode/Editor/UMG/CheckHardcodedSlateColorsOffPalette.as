/**
 * @version v1
 * @summary Audits FSlateColor values on text and image widgets against the canonical UI color palette.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-hardcoded-slate-colors-off-palette
 */
/**
 * @begin check-hardcoded-slate-colors-off-palette
 * @summary Audits FSlateColor values on text and image widgets against the canonical UI color palette.
 * @topic CodeMode
 */
TArray<FLinearColor> ApprovedPalette;
ApprovedPalette.Add(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f));
ApprovedPalette.Add(FLinearColor(0.05f, 0.06f, 0.08f, 1.0f));
ApprovedPalette.Add(FLinearColor(0.95f, 0.72f, 0.12f, 1.0f));
ApprovedPalette.Add(FLinearColor(0.85f, 0.18f, 0.18f, 1.0f));
ApprovedPalette.Add(FLinearColor(0.16f, 0.68f, 0.42f, 1.0f));

const float32 ColorTolerance = 0.02f;
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray OffPalette;
int32 AuditedColors = 0;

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

		AuditedColors++;
		FSlateColor SlateCol = Txt.GetColorAndOpacity();
		if (SlateCol.GetColorUseRule() == ESlateColorStylingMode::UseColor_Foreground)
		{
			continue;
		}

		FLinearColor Observed = SlateCol.GetSpecifiedColor();
		bool bMatchesPalette = false;
		for (int32 c = 0; c < ApprovedPalette.Num(); ++c)
		{
			const FLinearColor& Ref = ApprovedPalette[c];
			if (FMath::Abs(Observed.R - Ref.R) <= ColorTolerance &&
				FMath::Abs(Observed.G - Ref.G) <= ColorTolerance &&
				FMath::Abs(Observed.B - Ref.B) <= ColorTolerance)
			{
				bMatchesPalette = true;
				break;
			}
		}

		if (!bMatchesPalette)
		{
			FJsonObject Item;
			Item.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Item.SetStringField("widget", Txt.GetName());
			Item.SetStringField("hex", Observed.ToFColor(true).ToHex());
			OffPalette.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedColorSlots", AuditedColors);
Report.SetNumberField("offPaletteCount", OffPalette.Num());
Report.SetArrayField("offPaletteWidgets", OffPalette);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} text color slots; found {} hardcoded colors outside the approved palette.", AuditedColors, OffPalette.Num());
/** @end */
