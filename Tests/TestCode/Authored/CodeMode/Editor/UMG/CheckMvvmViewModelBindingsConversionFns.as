/**
 * @version v1
 * @summary Audit UMVVMBlueprintView extensions on UWidgetBlueprint assets for disabled bindings, missing ViewModels, and heavy conversion functions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-mvvm-view-model-bindings-conversion-fns
 */
/**
 * @begin check-mvvm-view-model-bindings-conversion-fns
 * @summary Inspects UMVVMBlueprintView bindings and ViewModel contexts across WidgetBlueprints to flag broken bindings and Blueprint conversion overhead.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray DisabledBindings;
FJsonArray MissingViewModelClasses;
FJsonArray BlueprintConversionBindings;
int32 TotalMvvmViews = 0;
int32 TotalMvvmBindings = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	UMVVMBlueprintView MvvmView = UMGAudit::GetMvvmBlueprintView(WidgetBP);
	if (MvvmView == nullptr)
	{
		continue;
	}

	TotalMvvmViews += 1;
	TArray<FMVVMBlueprintViewModelContext> Contexts = MvvmView.GetViewModels();
	for (int32 CIdx = 0; CIdx < Contexts.Num(); ++CIdx)
	{
		if (Contexts[CIdx].GetViewModelClass() == nullptr)
		{
			FJsonObject MissingVm;
			MissingVm.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			MissingVm.SetStringField("viewModelName", Contexts[CIdx].GetViewModelName().ToString());
			MissingViewModelClasses.AddObject(MissingVm);
		}
	}

	int32 NumBindings = MvvmView.GetNumBindings();
	for (int32 BIdx = 0; BIdx < NumBindings; ++BIdx)
	{
		TotalMvvmBindings += 1;
		FMVVMBlueprintViewBinding Binding = MvvmView.GetBindingAt(BIdx);
		if (!Binding.bEnabled)
		{
			FJsonObject DisabledItem;
			DisabledItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			DisabledItem.SetStringField("displayName", Binding.GetDisplayNameString(WidgetBP));
			DisabledBindings.AddObject(DisabledItem);
		}

		if (Binding.Conversion.DestinationToSourceConversion != nullptr || Binding.Conversion.SourceToDestinationConversion != nullptr)
		{
			FJsonObject ConvItem;
			ConvItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			ConvItem.SetStringField("displayName", Binding.GetDisplayNameString(WidgetBP));
			BlueprintConversionBindings.AddObject(ConvItem);
		}
	}
}

Report.SetNumberField("totalMvvmViews", TotalMvvmViews);
Report.SetNumberField("totalMvvmBindings", TotalMvvmBindings);
Report.SetNumberField("missingViewModelClassCount", MissingViewModelClasses.Num());
Report.SetArrayField("missingViewModelClasses", MissingViewModelClasses);
Report.SetNumberField("disabledBindingCount", DisabledBindings.Num());
Report.SetArrayField("disabledBindings", DisabledBindings);
Report.SetNumberField("conversionFunctionBindingCount", BlueprintConversionBindings.Num());
Report.SetArrayField("conversionFunctionBindings", BlueprintConversionBindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} MVVM views ({} bindings, {} missing ViewModel classes, {} disabled).", TotalMvvmViews, TotalMvvmBindings, MissingViewModelClasses.Num(), DisabledBindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
