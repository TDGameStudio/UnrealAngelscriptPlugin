/**
 * @version v1
 * @summary Constructs a top-right HUD minimap and top-center cardinal compass overlay WidgetBlueprint with retainer masking and directional labels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * construct-compass-and-minimap-corner-overlay
 */
/**
 * @begin construct-compass-and-minimap-corner-overlay
 * @summary Scaffolds WBP_HUD_CompassMinimap using UCanvasPanel, URetainerBox for circular minimap rendering, and a horizontal compass strip with N/E/S/W markers.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/HUD";
FString AssetName = "WBP_HUD_CompassMinimap";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Unable to create minimap WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("RootCanvas"));
Tree.RootWidget = RootCanvas;

// Top-center horizontal compass ribbon
UBorder CompassFrame = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("CompassRibbonFrame"));
CompassFrame.SetBrushColor(FLinearColor(0.03f, 0.04f, 0.06f, 0.65f));
CompassFrame.SetPadding(FMargin(16.0f, 4.0f, 16.0f, 4.0f));

UCanvasPanelSlot CompassSlot = RootCanvas.AddChildToCanvas(CompassFrame);
CompassSlot.SetAnchors(FAnchors(0.5f, 0.0f, 0.5f, 0.0f));
CompassSlot.SetAlignment(FVector2D(0.5f, 0.0f));
CompassSlot.SetPosition(FVector2D(0.0f, 24.0f));
CompassSlot.SetSize(FVector2D(460.0f, 42.0f));

UHorizontalBox CardinalStrip = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("CompassCardinalStrip"));
CardinalStrip.bIsVariable = true;
CompassFrame.SetContent(CardinalStrip);

TArray<FString> Cardinals;
Cardinals.Add("W");
Cardinals.Add("NW");
Cardinals.Add("N");
Cardinals.Add("NE");
Cardinals.Add("E");

FJsonArray CardinalNames;
for (int32 Index = 0; Index < Cardinals.Num(); ++Index)
{
	UTextBlock Marker = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Dir_{}", Cardinals[Index])));
	Marker.SetText(FText::FromString(Cardinals[Index]));
	UHorizontalBoxSlot DirSlot = CardinalStrip.AddChildToHorizontalBox(Marker);
	DirSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	DirSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	DirSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);
	CardinalNames.AddString(Marker.GetName());
}

// Top-right circular minimap cluster
URetainerBox MinimapMask = Tree.ConstructWidget<URetainerBox>(URetainerBox::StaticClass(), FName("MinimapCircularRetainer"));
MinimapMask.bIsVariable = true;
MinimapMask.SetTextureParameter(FName("RenderTargetTex"));

UCanvasPanelSlot MinimapSlot = RootCanvas.AddChildToCanvas(MinimapMask);
MinimapSlot.SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
MinimapSlot.SetAlignment(FVector2D(1.0f, 0.0f));
MinimapSlot.SetPosition(FVector2D(-32.0f, 32.0f));
MinimapSlot.SetSize(FVector2D(220.0f, 220.0f));

UOverlay MinimapOverlay = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName("MinimapOverlay"));
MinimapMask.SetContent(MinimapOverlay);

UImage MapRenderImage = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName("Img_MinimapCapture"));
MapRenderImage.bIsVariable = true;
UOverlaySlot MapSlot = MinimapOverlay.AddChildToOverlay(MapRenderImage);
MapSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
MapSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);

UImage PlayerArrow = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName("Img_PlayerArrow"));
PlayerArrow.bIsVariable = true;
UOverlaySlot ArrowSlot = MinimapOverlay.AddChildToOverlay(PlayerArrow);
ArrowSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
ArrowSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);

UTextBlock ZoneNameText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_CurrentZoneName"));
ZoneNameText.SetText(FText::FromString("Citadel Courtyard"));
ZoneNameText.bIsVariable = true;

UCanvasPanelSlot ZoneSlot = RootCanvas.AddChildToCanvas(ZoneNameText);
ZoneSlot.SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
ZoneSlot.SetAlignment(FVector2D(1.0f, 0.0f));
ZoneSlot.SetPosition(FVector2D(-32.0f, 260.0f));
ZoneSlot.SetAutoSize(true);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("minimapSize", 220);
Report.SetArrayField("compassMarkers", CardinalNames);
Report.SetBoolField("usesRetainerMask", true);

UE_LOGFMT(LogAngelscript, Log, "Constructed compass and minimap overlay {} with {} cardinal markers.", WidgetBP.GetPathName(), CardinalNames.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
