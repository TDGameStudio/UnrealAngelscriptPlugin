/**
 * @version v1
 * @summary Constructs a title-screen main menu WidgetBlueprint with game logo, vertical navigation button stack, build version footer, and focus wrap rules.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * construct-main-menu-vertical-button-stack
 */
/**
 * @begin construct-main-menu-vertical-button-stack
 * @summary Builds WBP_Screen_MainMenu with a left-aligned vertical menu stack (Continue, New Game, Load, Settings, Credits, Quit) and explicit gamepad wrap navigation.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Screens";
FString AssetName = "WBP_Screen_MainMenu";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(f"Failed to create main menu WidgetBlueprint at {TargetFolder}/{AssetName}.");
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel RootCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), n"MainMenuCanvas");
Tree.RootWidget = RootCanvas;

UVerticalBox MenuColumn = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), n"MainMenuColumn");
UCanvasPanelSlot ColumnSlot = RootCanvas.AddChildToCanvas(MenuColumn);
ColumnSlot.SetAnchors(FAnchors(0.0f, 0.5f, 0.0f, 0.5f));
ColumnSlot.SetAlignment(FVector2D(0.0f, 0.5f));
ColumnSlot.SetPosition(FVector2D(96.0f, 0.0f));
ColumnSlot.SetSize(FVector2D(320.0f, 520.0f));

USizeBox LogoBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), n"GameLogoSizeBox");
LogoBox.SetHeightOverride(110.0f);
UImage LogoImage = Tree.ConstructWidget<UImage>(UImage::StaticClass(), n"Img_GameTitleLogo");
LogoImage.bIsVariable = true;
LogoBox.SetContent(LogoImage);
UVerticalBoxSlot LogoSlot = MenuColumn.AddChildToVerticalBox(LogoBox);
LogoSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 28.0f));

TArray<FString> ButtonLabels;
ButtonLabels.Add("Continue");
ButtonLabels.Add("New Game");
ButtonLabels.Add("Load Game");
ButtonLabels.Add("Settings");
ButtonLabels.Add("Credits");
ButtonLabels.Add("Quit");

TArray<UButton> CreatedButtons;
FJsonArray ButtonNames;
for (int32 Index = 0; Index < ButtonLabels.Num(); ++Index)
{
	FString CleanName = ButtonLabels[Index].Replace(" ", "");
	UButton NavBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(f"Btn_Menu_{CleanName}"));
	NavBtn.bIsVariable = true;

	UTextBlock BtnText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(f"Txt_Menu_{CleanName}"));
	BtnText.SetText(FText::FromString(ButtonLabels[Index]));
	NavBtn.SetContent(BtnText);

	UVerticalBoxSlot BtnSlot = MenuColumn.AddChildToVerticalBox(NavBtn);
	BtnSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	CreatedButtons.Add(NavBtn);
	ButtonNames.AddString(NavBtn.GetName());
}

// Configure explicit gamepad wrap-around between top and bottom menu items
if (CreatedButtons.Num() >= 2)
{
	UButton FirstBtn = CreatedButtons[0];
	UButton LastBtn = CreatedButtons[CreatedButtons.Num() - 1];
	FirstBtn.SetNavigationRuleExplicit(EUINavigation::Up, LastBtn.GetFName());
	LastBtn.SetNavigationRuleExplicit(EUINavigation::Down, FirstBtn.GetFName());
}

UTextBlock BuildVersionText = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), n"Txt_BuildVersion");
BuildVersionText.SetText(FText::FromString("v1.0.0-UE5.8"));
BuildVersionText.bIsVariable = true;
UCanvasPanelSlot VersionSlot = RootCanvas.AddChildToCanvas(BuildVersionText);
VersionSlot.SetAnchors(FAnchors(1.0f, 1.0f, 1.0f, 1.0f));
VersionSlot.SetAlignment(FVector2D(1.0f, 1.0f));
VersionSlot.SetPosition(FVector2D(-28.0f, -20.0f));
VersionSlot.SetAutoSize(true);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("buttonCount", ButtonNames.Num());
Report.SetArrayField("buttons", ButtonNames);
Report.SetBoolField("hasGamepadWrapNavigation", true);

Log(f"Constructed main menu {WidgetBP.GetPathName()} with {ButtonNames.Num()} buttons and wrap navigation.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
