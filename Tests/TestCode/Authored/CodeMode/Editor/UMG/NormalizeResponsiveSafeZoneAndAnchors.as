/**
 * @version v1
 * @summary Normalizes AI-generated HUD WidgetBlueprints by snapping drifted fractional CanvasPanel anchors to canonical 9-point anchors and wrapping roots in USafeZone.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * normalize-responsive-safe-zone-and-anchors
 */
/**
 * @begin normalize-responsive-safe-zone-and-anchors
 * @summary Scans /Game/UI/Generated/HUD WidgetBlueprints, wraps unprotected UCanvasPanel roots in USafeZone, and snaps near-edge FAnchors to exact 0.0, 0.5, or 1.0.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/Generated/HUD"), Assets, true);

int32 ScannedBPs = 0;
int32 SafeZonesAdded = 0;
int32 AnchorsSnapped = 0;
FJsonArray NormalizedAssets;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Index].GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr || WidgetBP.WidgetTree.RootWidget == nullptr)
	{
		continue;
	}

	ScannedBPs += 1;
	bool bModified = false;
	int32 SnappedInAsset = 0;
	bool bWrappedSafeZone = false;

	UWidgetTree Tree = WidgetBP.WidgetTree;
	UWidget OldRoot = Tree.RootWidget;

	// Ensure edge HUD layouts are protected by a top-level USafeZone
	if (Cast<USafeZone>(OldRoot) == nullptr)
	{
		WidgetBP.Modify();
		USafeZone SafeZoneRoot = Tree.ConstructWidget<USafeZone>(USafeZone::StaticClass(), FName("RootResponsiveSafeZone"));
		SafeZoneRoot.PadLeft = true;
		SafeZoneRoot.PadRight = true;
		SafeZoneRoot.PadTop = true;
		SafeZoneRoot.PadBottom = true;
		SafeZoneRoot.SetContent(OldRoot);
		Tree.RootWidget = SafeZoneRoot;
		SafeZonesAdded += 1;
		bWrappedSafeZone = true;
		bModified = true;
	}

	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);
	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UCanvasPanelSlot CanvasSlot = Cast<UCanvasPanelSlot>(AllWidgets[WIdx].Slot);
		if (CanvasSlot == nullptr)
		{
			continue;
		}

		FAnchors Anchors = CanvasSlot.GetAnchors();
		FAnchors Snapped = Anchors;

		if (FMath::Abs(Snapped.Minimum.X - 0.0f) < 0.03f) { Snapped.Minimum.X = 0.0f; }
		else if (FMath::Abs(Snapped.Minimum.X - 0.5f) < 0.03f) { Snapped.Minimum.X = 0.5f; }
		else if (FMath::Abs(Snapped.Minimum.X - 1.0f) < 0.03f) { Snapped.Minimum.X = 1.0f; }

		if (FMath::Abs(Snapped.Minimum.Y - 0.0f) < 0.03f) { Snapped.Minimum.Y = 0.0f; }
		else if (FMath::Abs(Snapped.Minimum.Y - 0.5f) < 0.03f) { Snapped.Minimum.Y = 0.5f; }
		else if (FMath::Abs(Snapped.Minimum.Y - 1.0f) < 0.03f) { Snapped.Minimum.Y = 1.0f; }

		if (FMath::Abs(Snapped.Maximum.X - 0.0f) < 0.03f) { Snapped.Maximum.X = 0.0f; }
		else if (FMath::Abs(Snapped.Maximum.X - 0.5f) < 0.03f) { Snapped.Maximum.X = 0.5f; }
		else if (FMath::Abs(Snapped.Maximum.X - 1.0f) < 0.03f) { Snapped.Maximum.X = 1.0f; }

		if (FMath::Abs(Snapped.Maximum.Y - 0.0f) < 0.03f) { Snapped.Maximum.Y = 0.0f; }
		else if (FMath::Abs(Snapped.Maximum.Y - 0.5f) < 0.03f) { Snapped.Maximum.Y = 0.5f; }
		else if (FMath::Abs(Snapped.Maximum.Y - 1.0f) < 0.03f) { Snapped.Maximum.Y = 1.0f; }

		if (Snapped.Minimum != Anchors.Minimum || Snapped.Maximum != Anchors.Maximum)
		{
			if (!bModified)
			{
				WidgetBP.Modify();
			}
			CanvasSlot.SetAnchors(Snapped);
			SnappedInAsset += 1;
			AnchorsSnapped += 1;
			bModified = true;
		}
	}

	if (bModified)
	{
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);

		FJsonObject Item;
		Item.SetStringField("assetPath", WidgetBP.GetPathName());
		Item.SetBoolField("wrappedSafeZone", bWrappedSafeZone);
		Item.SetNumberField("anchorsSnapped", SnappedInAsset);
		NormalizedAssets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedWidgetBPs", ScannedBPs);
Report.SetNumberField("safeZonesAdded", SafeZonesAdded);
Report.SetNumberField("anchorsSnapped", AnchorsSnapped);
Report.SetArrayField("normalizedAssets", NormalizedAssets);

UE_LOGFMT(LogAngelscript, Log, "Normalized {} of {} HUD WidgetBlueprints ({} SafeZones added, {} anchors snapped).", NormalizedAssets.Num(), ScannedBPs, SafeZonesAdded, AnchorsSnapped);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
