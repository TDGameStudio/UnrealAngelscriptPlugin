/**
 * @version v1
 * @summary Programmatically scaffolds a HUD vitals WidgetBlueprint containing Health, Stamina, and Mana ProgressBars anchored to the bottom-left corner.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * scaffold-hud-health-stamina-mana-cluster
 */
/**
 * @begin scaffold-hud-health-stamina-mana-cluster
 * @summary Creates WBP_HUD_VitalsCluster with CanvasPanel, VerticalBox, three styled ProgressBars, and numeric overlay TextBlocks, then compiles the blueprint.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/HUD";
FString AssetName = "WBP_HUD_VitalsCluster";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UObject CreatedObj = UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory);
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(CreatedObj);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create WidgetBlueprint {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("RootCanvas"));
Tree.RootWidget = RootCanvas;

UBorder Backdrop = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("VitalsBackdrop"));
Backdrop.SetBrushColor(FLinearColor(0.04f, 0.05f, 0.08f, 0.72f));
Backdrop.SetPadding(FMargin(14.0f, 10.0f, 14.0f, 10.0f));

UCanvasPanelSlot BackdropSlot = RootCanvas.AddChildToCanvas(Backdrop);
BackdropSlot.SetAnchors(FAnchors(0.0f, 1.0f, 0.0f, 1.0f));
BackdropSlot.SetAlignment(FVector2D(0.0f, 1.0f));
BackdropSlot.SetPosition(FVector2D(36.0f, -36.0f));
BackdropSlot.SetSize(FVector2D(340.0f, 118.0f));

UVerticalBox BarStack = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("VitalsBarStack"));
Backdrop.SetContent(BarStack);

TArray<FString> BarIds;
BarIds.Add("Health");
BarIds.Add("Stamina");
BarIds.Add("Mana");

TArray<FLinearColor> BarColors;
BarColors.Add(FLinearColor(0.82f, 0.14f, 0.16f, 1.0f));
BarColors.Add(FLinearColor(0.18f, 0.74f, 0.34f, 1.0f));
BarColors.Add(FLinearColor(0.16f, 0.44f, 0.92f, 1.0f));

TArray<float> BarHeights;
BarHeights.Add(28.0f);
BarHeights.Add(20.0f);
BarHeights.Add(20.0f);

FJsonArray CreatedBars;
for (int32 Index = 0; Index < BarIds.Num(); ++Index)
{
	FString BarId = BarIds[Index];
	USizeBox RowSize = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(FString::Format("Size_{}", BarId)));
	RowSize.SetHeightOverride(BarHeights[Index]);

	UOverlay RowOverlay = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName(FString::Format("Overlay_{}", BarId)));
	RowSize.SetContent(RowOverlay);

	UProgressBar Progress = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), FName(FString::Format("PB_{}", BarId)));
	Progress.SetFillColorAndOpacity(BarColors[Index]);
	Progress.SetPercent(1.0f);
	Progress.bIsVariable = true;

	UOverlaySlot BarSlot = RowOverlay.AddChildToOverlay(Progress);
	BarSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
	BarSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

	UTextBlock Label = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_{}Value", BarId)));
	Label.SetText(FText::FromString(FString::Format("{}: 100 / 100", BarId)));
	Label.bIsVariable = true;

	UOverlaySlot TextSlot = RowOverlay.AddChildToOverlay(Label);
	TextSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	TextSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

	UVerticalBoxSlot StackSlot = BarStack.AddChildToVerticalBox(RowSize);
	StackSlot.SetPadding(FMargin(0.0f, 3.0f, 0.0f, 3.0f));

	FJsonObject BarJson;
	BarJson.SetStringField("barName", Progress.GetName());
	BarJson.SetStringField("labelName", Label.GetName());
	BarJson.SetNumberField("height", BarHeights[Index]);
	CreatedBars.AddObject(BarJson);
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("barCount", CreatedBars.Num());
Report.SetArrayField("bars", CreatedBars);

UE_LOGFMT(LogAngelscript, Log, "Scaffolded HUD vitals cluster {} with {} ProgressBars.", WidgetBP.GetPathName(), CreatedBars.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
