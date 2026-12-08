/**
 * @version v1
 * @summary Strips per-frame UMG property polling bindings from WidgetBlueprints and emits MVVM FieldNotify migration descriptors.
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
 * batch-migrate-legacy-umg-bindings-to-field-notify
 */
/**
 * @begin batch-migrate-legacy-umg-bindings-to-field-notify
 * @summary Identifies polling FDelegateEditorBinding entries on HUD widgets, removes them from WidgetBP Bindings, and records FieldNotify targets.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/HUD"), Assets, true);

TSet<FName> PropertiesToMigrateToMVVM;
PropertiesToMigrateToMVVM.Add(FName("Text"));
PropertiesToMigrateToMVVM.Add(FName("Percent"));
PropertiesToMigrateToMVVM.Add(FName("Visibility"));

bool bRemoveLegacyBindings = true;
int32 StrippedBindings = 0;
int32 ModifiedWidgetBPs = 0;
FJsonArray FieldNotifySpecs;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Asset.GetAsset());
	if (WidgetBP == nullptr || WidgetBP.Bindings.Num() == 0)
	{
		continue;
	}

	int32 RemovedInAsset = 0;
	for (int32 BIdx = WidgetBP.Bindings.Num() - 1; BIdx >= 0; --BIdx)
	{
		FDelegateEditorBinding Binding = WidgetBP.Bindings[BIdx];
		if (!PropertiesToMigrateToMVVM.Contains(Binding.PropertyName))
		{
			continue;
		}

		FJsonObject Spec;
		Spec.SetStringField("widgetBlueprint", Asset.PackageName.ToString());
		Spec.SetStringField("widgetObjectName", Binding.ObjectName);
		Spec.SetStringField("boundProperty", Binding.PropertyName.ToString());
		Spec.SetStringField("legacyGetterFunction", Binding.FunctionName.ToString());
		Spec.SetStringField("suggestedFieldNotify", FString::Format("VM_{}_{}", Binding.ObjectName, Binding.PropertyName));
		FieldNotifySpecs.AddObject(Spec);

		if (bRemoveLegacyBindings)
		{
			WidgetBP.Modify();
			WidgetBP.Bindings.RemoveAt(BIdx);
			RemovedInAsset += 1;
			StrippedBindings += 1;
		}
	}

	if (RemovedInAsset > 0)
	{
		ModifiedWidgetBPs += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);
	}
}

FJsonObject Report;
Report.SetBoolField("removedLegacyBindings", bRemoveLegacyBindings);
Report.SetNumberField("strippedBindings", StrippedBindings);
Report.SetNumberField("modifiedWidgetBPs", ModifiedWidgetBPs);
Report.SetArrayField("fieldNotifySpecs", FieldNotifySpecs);

UE_LOGFMT(LogAngelscript, Log, "Migrated {} per-frame UMG property bindings to FieldNotify descriptors across {} HUD WidgetBlueprints.", StrippedBindings, ModifiedWidgetBPs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
