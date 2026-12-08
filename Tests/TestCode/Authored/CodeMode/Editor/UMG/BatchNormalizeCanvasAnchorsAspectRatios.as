/**
 * @version v1
 * @summary Normalizes legacy top-left HUD CanvasPanelSlot anchors into responsive edge or center anchors while recomputing pixel offsets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * batch-normalize-canvas-anchors-for-aspect-ratios
 */
/**
 * @begin batch-normalize-canvas-anchors-for-aspect-ratios
 * @summary Recomputes FAnchors and FMargin offsets for HUD CanvasPanelSlots placed near screen edges on a 1920x1080 reference layout for ultrawide support.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/HUD"), Assets, true);

float32 RefWidth = 1920.0f;
float32 RefHeight = 1080.0f;
int32 NormalizedSlots = 0;
int32 ModifiedWidgetBPs = 0;
FJsonArray AnchorMigrations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Asset.GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	WidgetBP.WidgetTree.GetAllWidgets(AllWidgets);
	bool bMutated = false;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UCanvasPanelSlot CanvasSlot = Cast<UCanvasPanelSlot>(AllWidgets[WIdx].Slot);
		if (CanvasSlot == nullptr)
		{
			continue;
		}

		FAnchors CurrentAnchors = CanvasSlot.GetAnchors();
		if (CurrentAnchors.Minimum.X > 0.01f || CurrentAnchors.Minimum.Y > 0.01f || CurrentAnchors.Maximum.X > 0.01f || CurrentAnchors.Maximum.Y > 0.01f)
		{
			continue;
		}

		FVector2D Pos = CanvasSlot.GetPosition();
		FVector2D Size = CanvasSlot.GetSize();
		float32 CenterX = Pos.X + Size.X * 0.5f;
		float32 CenterY = Pos.Y + Size.Y * 0.5f;

		float32 TargetAnchorX = 0.0f;
		if (CenterX > RefWidth * 0.66f)
		{
			TargetAnchorX = 1.0f;
		}
		else if (CenterX > RefWidth * 0.33f)
		{
			TargetAnchorX = 0.5f;
		}

		float32 TargetAnchorY = 0.0f;
		if (CenterY > RefHeight * 0.66f)
		{
			TargetAnchorY = 1.0f;
		}
		else if (CenterY > RefHeight * 0.33f)
		{
			TargetAnchorY = 0.5f;
		}

		if (TargetAnchorX == 0.0f && TargetAnchorY == 0.0f)
		{
			continue;
		}

		FVector2D NewPos(Pos.X - TargetAnchorX * RefWidth, Pos.Y - TargetAnchorY * RefHeight);
		FAnchors NewAnchors(TargetAnchorX, TargetAnchorY, TargetAnchorX, TargetAnchorY);

		WidgetBP.Modify();
		CanvasSlot.Modify();
		CanvasSlot.SetAnchors(NewAnchors);
		CanvasSlot.SetPosition(NewPos);
		bMutated = true;
		NormalizedSlots += 1;

		FJsonObject Item;
		Item.SetStringField("widgetBlueprint", Asset.PackageName.ToString());
		Item.SetStringField("widget", AllWidgets[WIdx].GetName());
		Item.SetNumberField("newAnchorX", TargetAnchorX);
		Item.SetNumberField("newAnchorY", TargetAnchorY);
		AnchorMigrations.AddObject(Item);
	}

	if (bMutated)
	{
		ModifiedWidgetBPs += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);
	}
}

FJsonObject Report;
Report.SetNumberField("normalizedSlots", NormalizedSlots);
Report.SetNumberField("modifiedWidgetBPs", ModifiedWidgetBPs);
Report.SetArrayField("anchorMigrations", AnchorMigrations);

UE_LOGFMT(LogAngelscript, Log, "Normalized {} top-left HUD CanvasPanelSlots to responsive anchors across {} WidgetBlueprints.", NormalizedSlots, ModifiedWidgetBPs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
