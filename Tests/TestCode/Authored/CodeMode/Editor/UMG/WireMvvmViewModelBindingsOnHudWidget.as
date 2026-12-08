/**
 * @version v1
 * @summary Wires UMVVMBlueprintView and FieldNotify one-way ViewModel bindings onto an authored HUD WidgetBlueprint for vitals progress bars and text labels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * wire-mvvm-viewmodel-bindings-on-hud-widget
 */
/**
 * @begin wire-mvvm-viewmodel-bindings-on-hud-widget
 * @summary Loads WBP_HUD_VitalsCluster, attaches a UMVVMBlueprintView extension with a HeroVitalsViewModel context, and registers one-way FieldNotify bindings.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(AssetSub.LoadAsset("/Game/UI/Generated/HUD/WBP_HUD_VitalsCluster"));
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw("Target HUD WidgetBlueprint /Game/UI/Generated/HUD/WBP_HUD_VitalsCluster was not found.");
}

UClass ViewModelClass = UClass::FindClass(FName("HeroVitalsViewModel"));
if (ViewModelClass == nullptr)
{
	Throw("ViewModel class HeroVitalsViewModel is not loaded.");
}

WidgetBP.Modify();
UMVVMWidgetBlueprintExtension_View ViewExt = UMVVMWidgetBlueprintExtension_View::RequestExtension(WidgetBP);
UMVVMBlueprintView BlueprintView = ViewExt.GetBlueprintView();
if (BlueprintView == nullptr)
{
	ViewExt.CreateBlueprintViewInstance();
	BlueprintView = ViewExt.GetBlueprintView();
}

FMVVMBlueprintViewModelContext VmContext(ViewModelClass, FName("VM_HeroVitals"));
VmContext.CreationType = EMVVMBlueprintViewModelContextCreationType::CreateInstance;
BlueprintView.AddViewModel(VmContext);

TArray<FString> SourceFields;
SourceFields.Add("HealthPercent");
SourceFields.Add("StaminaPercent");
SourceFields.Add("ManaPercent");

TArray<FString> TargetWidgets;
TargetWidgets.Add("PB_Health");
TargetWidgets.Add("PB_Stamina");
TargetWidgets.Add("PB_Mana");

FJsonArray WiredBindings;
int32 AddedCount = 0;
for (int32 Idx = 0; Idx < SourceFields.Num(); ++Idx)
{
	UWidget TargetWidget = WidgetBP.WidgetTree.FindWidget(FName(TargetWidgets[Idx]));
	if (TargetWidget == nullptr)
	{
		UE_LOGFMT(LogAngelscript, Warning, "Skipping missing target widget {} in {}.", TargetWidgets[Idx], WidgetBP.GetName());
		continue;
	}

	FMVVMBlueprintViewBinding NewBinding = BlueprintView.AddDefaultBinding();
	NewBinding.BindingType = EMVVMBindingMode::OneWayToDestination;
	NewBinding.bEnabled = true;
	NewBinding.bCompile = true;
	NewBinding.ViewModelPath.SetPropertyPath(FName("VM_HeroVitals"), FName(SourceFields[Idx]));
	NewBinding.WidgetPath.SetPropertyPath(FName(TargetWidgets[Idx]), FName("Percent"));
	AddedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("sourceField", FString::Format("VM_HeroVitals.{}", SourceFields[Idx]));
	Entry.SetStringField("destinationWidget", FString::Format("{}.Percent", TargetWidgets[Idx]));
	Entry.SetStringField("mode", "OneWayToDestination");
	WiredBindings.AddObject(Entry);
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("widgetBlueprint", WidgetBP.GetPathName());
Report.SetStringField("viewModelClass", ViewModelClass.GetName());
Report.SetNumberField("bindingsAdded", AddedCount);
Report.SetArrayField("bindings", WiredBindings);

UE_LOGFMT(LogAngelscript, Log, "Wired {} MVVM FieldNotify bindings on {}.", AddedCount, WidgetBP.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
