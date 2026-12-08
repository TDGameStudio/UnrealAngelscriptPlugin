/**
 * @version v1
 * @summary Audits HUD WidgetBlueprints for missing InvalidationBox caching on large trees and nested RetainerBox overuse.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-invalidation-box-and-retainer-box-usage
 */
/**
 * @begin check-invalidation-box-and-retainer-box-usage
 * @summary Audits HUD WidgetBlueprints for missing InvalidationBox caching on large trees and nested RetainerBox overuse.
 * @topic CodeMode
 */
const int32 LargeTreeThreshold = 45;
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray CachingFindings;
int32 BlueprintsAudited = 0;

for (int32 i = 0; i < WidgetAssets.Num(); ++i)
{
	if (WidgetAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	BlueprintsAudited++;
	TArray<UWidget> Widgets;
	UMGAudit::GetWidgetTree(WidgetAssets[i].GetSoftObjectPath().ToString(), Widgets);

	int32 InvalidationBoxes = 0;
	int32 RetainerBoxes = 0;
	int32 NestedRetainers = 0;

	for (int32 w = 0; w < Widgets.Num(); ++w)
	{
		if (Cast<UInvalidationBox>(Widgets[w]) != nullptr)
		{
			InvalidationBoxes++;
		}

		URetainerBox Retainer = Cast<URetainerBox>(Widgets[w]);
		if (Retainer != nullptr)
		{
			RetainerBoxes++;
			UWidget Ancestor = Retainer.GetParent();
			while (Ancestor != nullptr)
			{
				if (Cast<URetainerBox>(Ancestor) != nullptr)
				{
					NestedRetainers++;
					break;
				}
				Ancestor = Ancestor.GetParent();
			}
		}
	}

	bool bNeedsInvalidation = Widgets.Num() >= LargeTreeThreshold && InvalidationBoxes == 0;
	if (bNeedsInvalidation || NestedRetainers > 0 || RetainerBoxes > 3)
	{
		FJsonObject Finding;
		Finding.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
		Finding.SetNumberField("widgetCount", Widgets.Num());
		Finding.SetNumberField("invalidationBoxCount", InvalidationBoxes);
		Finding.SetNumberField("retainerBoxCount", RetainerBoxes);
		Finding.SetNumberField("nestedRetainerCount", NestedRetainers);
		Finding.SetBoolField("missingInvalidationBox", bNeedsInvalidation);
		CachingFindings.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetNumberField("blueprintsAudited", BlueprintsAudited);
Report.SetNumberField("findingCount", CachingFindings.Num());
Report.SetArrayField("findings", CachingFindings);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} WidgetBlueprints for Slate caching; flagged {} invalidation or retainer issues.", BlueprintsAudited, CachingFindings.Num());
/** @end */
