/**
 * @version v1
 * @summary Audits CommonUI buttons, text blocks, and borders for missing or unapproved CommonUI style class assignments.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-common-ui-style-class-compliance
 */
/**
 * @begin check-common-ui-style-class-compliance
 * @summary Audits CommonUI buttons, text blocks, and borders for missing or unapproved CommonUI style class assignments.
 * @topic CodeMode
 */
const FString ApprovedStyleRoot = "/Game/UI/Styles/CommonUI/";
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray Violations;
int32 CommonWidgetsChecked = 0;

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
		UWidget Widget = Widgets[w];
		if (Widget == nullptr)
		{
			continue;
		}

		FString StylePath;
		FString WidgetKind;
		bool bIsCommonWidget = false;

		UCommonButtonBase CommonBtn = Cast<UCommonButtonBase>(Widget);
		if (CommonBtn != nullptr)
		{
			UClass StyleCls = CommonBtn.GetStyleClass();
			StylePath = StyleCls != nullptr ? StyleCls.GetPathName() : "None";
			WidgetKind = "CommonButtonBase";
			bIsCommonWidget = true;
		}
		else
		{
			UCommonTextBlock CommonTxt = Cast<UCommonTextBlock>(Widget);
			if (CommonTxt != nullptr)
			{
				UClass StyleCls = CommonTxt.GetStyleClass();
				StylePath = StyleCls != nullptr ? StyleCls.GetPathName() : "None";
				WidgetKind = "CommonTextBlock";
				bIsCommonWidget = true;
			}
			else
			{
				UCommonBorder CommonBrd = Cast<UCommonBorder>(Widget);
				if (CommonBrd != nullptr)
				{
					UClass StyleCls = CommonBrd.Style;
					StylePath = StyleCls != nullptr ? StyleCls.GetPathName() : "None";
					WidgetKind = "CommonBorder";
					bIsCommonWidget = true;
				}
			}
		}

		if (!bIsCommonWidget)
		{
			continue;
		}

		CommonWidgetsChecked++;
		if (StylePath == "None" || !StylePath.StartsWith(ApprovedStyleRoot))
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Issue.SetStringField("widget", Widget.GetName());
			Issue.SetStringField("kind", WidgetKind);
			Issue.SetStringField("styleClass", StylePath);
			Violations.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("commonWidgetsChecked", CommonWidgetsChecked);
Report.SetNumberField("styleViolationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Checked {} CommonUI widgets; found {} style class compliance violations.", CommonWidgetsChecked, Violations.Num());
/** @end */
