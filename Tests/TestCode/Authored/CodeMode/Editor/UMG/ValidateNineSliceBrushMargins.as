/**
 * @version v1
 * @summary Validates 9-slice FSlateBrush margin bounds on Box and Border draw modes to prevent stretched corner distortion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * validate-nine-slice-brush-margins
 */
/**
 * @begin validate-nine-slice-brush-margins
 * @summary Validates 9-slice FSlateBrush margin bounds on Box and Border draw modes to prevent stretched corner distortion.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray InvalidMargins;
int32 NineSliceBrushesChecked = 0;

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
		FSlateBrush Brush;
		bool bHasBrush = false;

		UImage Img = Cast<UImage>(Widgets[w]);
		if (Img != nullptr)
		{
			Brush = Img.GetBrush();
			bHasBrush = true;
		}
		else
		{
			UBorder Border = Cast<UBorder>(Widgets[w]);
			if (Border != nullptr)
			{
				Brush = Border.Background;
				bHasBrush = true;
			}
		}

		if (!bHasBrush)
		{
			continue;
		}

		if (Brush.DrawAs != ESlateBrushDrawType::Box && Brush.DrawAs != ESlateBrushDrawType::Border)
		{
			continue;
		}

		NineSliceBrushesChecked++;
		const FMargin& M = Brush.Margin;
		bool bHasNegative = M.Left < 0.0f || M.Right < 0.0f || M.Top < 0.0f || M.Bottom < 0.0f;
		bool bAllZero = M.Left == 0.0f && M.Right == 0.0f && M.Top == 0.0f && M.Bottom == 0.0f;
		bool bOverlapAxis = (M.Left + M.Right) >= 1.0f || (M.Top + M.Bottom) >= 1.0f;

		if (bHasNegative || bAllZero || bOverlapAxis)
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Issue.SetStringField("widget", Widgets[w].GetName());
			Issue.SetNumberField("left", M.Left);
			Issue.SetNumberField("right", M.Right);
			Issue.SetNumberField("top", M.Top);
			Issue.SetNumberField("bottom", M.Bottom);
			Issue.SetBoolField("allZeroMargin", bAllZero);
			Issue.SetBoolField("overlappingAxisSum", bOverlapAxis);
			InvalidMargins.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("nineSliceBrushesChecked", NineSliceBrushesChecked);
Report.SetNumberField("invalidMarginCount", InvalidMargins.Num());
Report.SetArrayField("invalidMargins", InvalidMargins);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Validated {} 9-slice brushes; detected {} invalid margin configurations.", NineSliceBrushesChecked, InvalidMargins.Num());
/** @end */
