/**
 * @version v1
 * @summary Scaffolds a tabbed settings menu WidgetBlueprint with Graphics, Audio, and Controls pages hosted inside a UWidgetSwitcher.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * scaffold-tabbed-settings-menu-widget
 */
/**
 * @begin scaffold-tabbed-settings-menu-widget
 * @summary Builds WBP_Menu_Settings with three tab header buttons and a UWidgetSwitcher populated with ComboBoxString, Slider, and CheckBox setting rows.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Menus";
FString AssetName = "WBP_Menu_Settings";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create settings WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UBorder RootBorder = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FName("SettingsRootBorder"));
RootBorder.SetBrushColor(FLinearColor(0.05f, 0.06f, 0.09f, 0.94f));
RootBorder.SetPadding(FMargin(48.0f, 36.0f, 48.0f, 36.0f));
Tree.RootWidget = RootBorder;

UVerticalBox MainColumn = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("SettingsMainColumn"));
RootBorder.SetContent(MainColumn);

UHorizontalBox TabStrip = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName("SettingsTabStrip"));
UVerticalBoxSlot TabStripSlot = MainColumn.AddChildToVerticalBox(TabStrip);
TabStripSlot.SetPadding(FMargin(0.0f, 0.0f, 0.0f, 18.0f));

TArray<FString> TabNames;
TabNames.Add("Graphics");
TabNames.Add("Audio");
TabNames.Add("Controls");

for (int32 TabIdx = 0; TabIdx < TabNames.Num(); ++TabIdx)
{
	UButton TabBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(FString::Format("Btn_Tab_{}", TabNames[TabIdx])));
	TabBtn.bIsVariable = true;
	UTextBlock TabTxt = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Tab_{}", TabNames[TabIdx])));
	TabTxt.SetText(FText::FromString(TabNames[TabIdx]));
	TabBtn.SetContent(TabTxt);
	UHorizontalBoxSlot TabBtnSlot = TabStrip.AddChildToHorizontalBox(TabBtn);
	TabBtnSlot.SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
}

UWidgetSwitcher PageSwitcher = Tree.ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), FName("SettingsPageSwitcher"));
PageSwitcher.bIsVariable = true;
UVerticalBoxSlot SwitcherSlot = MainColumn.AddChildToVerticalBox(PageSwitcher);
SwitcherSlot.SetSize(FSlateChildSize(ESlateSizeRule::Fill));

// Page 0: Graphics (Quality dropdown + VSync checkbox)
UVerticalBox GraphicsPage = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("Page_Graphics"));
PageSwitcher.AddChild(GraphicsPage);

UComboBoxString QualityDropdown = Tree.ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), FName("Combo_OverallQuality"));
QualityDropdown.AddOption("Low");
QualityDropdown.AddOption("Medium");
QualityDropdown.AddOption("High");
QualityDropdown.AddOption("Epic");
QualityDropdown.SetSelectedOption("High");
QualityDropdown.bIsVariable = true;
GraphicsPage.AddChildToVerticalBox(QualityDropdown);

UCheckBox VSyncToggle = Tree.ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), FName("Chk_EnableVSync"));
VSyncToggle.bIsVariable = true;
GraphicsPage.AddChildToVerticalBox(VSyncToggle);

// Page 1: Audio (Master, Music, SFX sliders)
UVerticalBox AudioPage = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("Page_Audio"));
PageSwitcher.AddChild(AudioPage);

TArray<FString> AudioChannels;
AudioChannels.Add("MasterVolume");
AudioChannels.Add("MusicVolume");
AudioChannels.Add("SfxVolume");
for (int32 ChIdx = 0; ChIdx < AudioChannels.Num(); ++ChIdx)
{
	USlider VolSlider = Tree.ConstructWidget<USlider>(USlider::StaticClass(), FName(FString::Format("Slider_{}", AudioChannels[ChIdx])));
	VolSlider.SetValue(0.8f);
	VolSlider.bIsVariable = true;
	AudioPage.AddChildToVerticalBox(VolSlider);
}

// Page 2: Controls (Mouse sensitivity slider + Invert Y checkbox)
UVerticalBox ControlsPage = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName("Page_Controls"));
PageSwitcher.AddChild(ControlsPage);

USlider SensSlider = Tree.ConstructWidget<USlider>(USlider::StaticClass(), FName("Slider_MouseSensitivity"));
SensSlider.SetValue(0.5f);
SensSlider.bIsVariable = true;
ControlsPage.AddChildToVerticalBox(SensSlider);

UCheckBox InvertYCheck = Tree.ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), FName("Chk_InvertLookY"));
InvertYCheck.bIsVariable = true;
ControlsPage.AddChildToVerticalBox(InvertYCheck);

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("tabCount", TabNames.Num());
Report.SetNumberField("switcherPageCount", PageSwitcher.GetChildrenCount());

UE_LOGFMT(LogAngelscript, Log, "Scaffolded tabbed settings menu {} with {} switcher pages.", WidgetBP.GetPathName(), PageSwitcher.GetChildrenCount());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
