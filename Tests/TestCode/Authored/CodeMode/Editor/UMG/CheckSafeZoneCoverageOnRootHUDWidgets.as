/**
 * @version v1
 * @summary Verifies that top-level HUD WidgetBlueprints wrap edge-anchored layout panels inside a USafeZone container.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-safe-zone-coverage-on-root-hud-widgets
 */
/**
 * @begin check-safe-zone-coverage-on-root-hud-widgets
 * @summary Verifies that top-level HUD WidgetBlueprints wrap edge-anchored layout panels inside a USafeZone container.
 * @topic CodeMode
 */
TArray<FAssetData> HudAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/HUD"), HudAssets, true);

FJsonArray MissingSafeZones;
int32 HudBlueprintsAudited = 0;

for (int32 i = 0; i < HudAssets.Num(); ++i)
{
	if (HudAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	HudBlueprintsAudited++;
	TArray<UWidget> Widgets;
	UMGAudit::GetWidgetTree(HudAssets[i].GetSoftObjectPath().ToString(), Widgets);

	bool bHasSafeZone = false;
	bool bPadsAllEdges = false;
	for (int32 w = 0; w < Widgets.Num(); ++w)
	{
		USafeZone SafeZone = Cast<USafeZone>(Widgets[w]);
		if (SafeZone != nullptr)
		{
			bHasSafeZone = true;
			if (SafeZone.PadLeft && SafeZone.PadRight && SafeZone.PadTop && SafeZone.PadBottom)
			{
				bPadsAllEdges = true;
			}
			break;
		}
	}

	if (!bHasSafeZone || !bPadsAllEdges)
	{
		FJsonObject Entry;
		Entry.SetStringField("hudAsset", HudAssets[i].PackageName.ToString());
		Entry.SetBoolField("hasSafeZone", bHasSafeZone);
		Entry.SetBoolField("padsAllFourEdges", bPadsAllEdges);
		Entry.SetNumberField("widgetCount", Widgets.Num());
		MissingSafeZones.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("hudBlueprintsAudited", HudBlueprintsAudited);
Report.SetNumberField("nonCompliantHudCount", MissingSafeZones.Num());
Report.SetArrayField("nonCompliantHuds", MissingSafeZones);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} HUD WidgetBlueprints for USafeZone coverage; found {} gaps.", HudBlueprintsAudited, MissingSafeZones.Num());
/** @end */
