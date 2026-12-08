/**
 * @version v1
 * @summary Verify that MVVM OneWay and TwoWay binding sources declare FieldNotify metadata on their owning ViewModel classes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-mvvm-field-notify-missing-declarations
 */
/**
 * @begin check-mvvm-field-notify-missing-declarations
 * @summary Checks UMVVMBlueprintView dynamic bindings against INotifyFieldValueChanged descriptors to catch silent runtime update failures.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray MissingFieldNotifies;
int32 CheckedDynamicBindings = 0;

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

	int32 NumBindings = MvvmView.GetNumBindings();
	for (int32 BIdx = 0; BIdx < NumBindings; ++BIdx)
	{
		FMVVMBlueprintViewBinding Binding = MvvmView.GetBindingAt(BIdx);
		if (!Binding.bEnabled || Binding.BindingType == EMVVMBindingMode::OneTimeToDestination)
		{
			continue;
		}

		CheckedDynamicBindings += 1;
		bool bHasFieldNotify = UMGAudit::VerifyMvvmBindingFieldNotify(WidgetBP, BIdx);
		if (!bHasFieldNotify)
		{
			FJsonObject Issue;
			Issue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Issue.SetStringField("bindingName", Binding.GetDisplayNameString(WidgetBP));
			Issue.SetStringField("sourcePath", Binding.ViewModelPath.GetPropertyPath(WidgetBP));
			Issue.SetStringField("destinationPath", Binding.WidgetPath.GetPropertyPath(WidgetBP));
			MissingFieldNotifies.AddObject(Issue);
		}
	}
}

Report.SetNumberField("checkedDynamicBindings", CheckedDynamicBindings);
Report.SetNumberField("missingFieldNotifyCount", MissingFieldNotifies.Num());
Report.SetArrayField("missingFieldNotifies", MissingFieldNotifies);

if (MissingFieldNotifies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} dynamic MVVM bindings without FieldNotify declarations out of {} checked.", MissingFieldNotifies.Num(), CheckedDynamicBindings);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified FieldNotify declarations across all {} dynamic MVVM bindings.", CheckedDynamicBindings);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
