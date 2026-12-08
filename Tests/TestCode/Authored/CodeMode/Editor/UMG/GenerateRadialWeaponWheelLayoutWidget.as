/**
 * @version v1
 * @summary Generates an 8-sector radial weapon wheel WidgetBlueprint by placing icon and ammo slots at polar coordinates around a center reticle.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * generate-radial-weapon-wheel-layout-widget
 */
/**
 * @begin generate-radial-weapon-wheel-layout-widget
 * @summary Scaffolds WBP_HUD_WeaponWheel on a centered UCanvasPanel using trigonometric polar offsets for eight weapon sectors and a central selection readout.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/HUD";
FString AssetName = "WBP_HUD_WeaponWheel";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create radial weapon wheel WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("WheelRootCanvas"));
Tree.RootWidget = RootCanvas;

// Center selection summary
UVerticalBox CenterReadout = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("CenterSelectionReadout"));
UCanvasPanelSlot CenterSlot = RootCanvas.AddChildToCanvas(CenterReadout);
CenterSlot.SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
CenterSlot.SetAlignment(FVector2D(0.5f, 0.5f));
CenterSlot.SetPosition(FVector2D(0.0f, 0.0f));
CenterSlot.SetAutoSize(true);

UTextBlock SelectedWeaponText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_SelectedWeapon"));
SelectedWeaponText.SetText(FText::FromString("Pulse Rifle"));
SelectedWeaponText.bIsVariable = true;
CenterReadout.AddChildToVerticalBox(SelectedWeaponText);

UTextBlock SelectedAmmoText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName("Txt_SelectedAmmo"));
SelectedAmmoText.SetText(FText::FromString("32 / 160"));
SelectedAmmoText.bIsVariable = true;
CenterReadout.AddChildToVerticalBox(SelectedAmmoText);

int32 SectorCount = 8;
float WheelRadius = 210.0f;
float Pi = 3.14159265f;
FJsonArray SectorPositions;

for (int32 Sector = 0; Sector < SectorCount; ++Sector)
{
	float AngleRad = (2.0f * Pi * float(Sector) / float(SectorCount)) - (Pi * 0.5f);
	float PosX = FMath::Cos(AngleRad) * WheelRadius;
	float PosY = FMath::Sin(AngleRad) * WheelRadius;

	UBorder SectorBadge = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName(FString::Format("Border_Sector_{}", Sector)));
	SectorBadge.SetBrushColor(FLinearColor(0.07f, 0.09f, 0.13f, 0.86f));
	SectorBadge.SetPadding(FMargin(10.0f, 8.0f, 10.0f, 8.0f));
	SectorBadge.bIsVariable = true;

	UCanvasPanelSlot BadgeSlot = RootCanvas.AddChildToCanvas(SectorBadge);
	BadgeSlot.SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	BadgeSlot.SetAlignment(FVector2D(0.5f, 0.5f));
	BadgeSlot.SetPosition(FVector2D(PosX, PosY));
	BadgeSlot.SetSize(FVector2D(104.0f, 88.0f));

	UVerticalBox CellStack = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName(FString::Format("Stack_Sector_{}", Sector)));
	SectorBadge.SetContent(CellStack);

	UImage WeaponIcon = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName(FString::Format("Img_Weapon_{}", Sector)));
	WeaponIcon.bIsVariable = true;
	UVerticalBoxSlot IconSlot = CellStack.AddChildToVerticalBox(WeaponIcon);
	IconSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UTextBlock AmmoLabel = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Ammo_{}", Sector)));
	AmmoLabel.SetText(FText::FromString(FString::Format("S{}", Sector + 1)));
	AmmoLabel.bIsVariable = true;
	UVerticalBoxSlot AmmoSlot = CellStack.AddChildToVerticalBox(AmmoLabel);
	AmmoSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);

	FJsonObject Entry;
	Entry.SetNumberField("sector", Sector);
	Entry.SetNumberField("x", PosX);
	Entry.SetNumberField("y", PosY);
	SectorPositions.AddObject(Entry);
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("sectorCount", SectorCount);
Report.SetNumberField("wheelRadius", WheelRadius);
Report.SetArrayField("sectors", SectorPositions);

UE_LOGFMT(LogAngelscript, Log, "Generated {}-sector radial weapon wheel at {} with radius {}.", SectorCount, WidgetBP.GetPathName(), WheelRadius);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
