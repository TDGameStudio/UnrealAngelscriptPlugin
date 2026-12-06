/**
 * @version v1
 * @summary Batch-updates a scalar parameter across environment material instances with clamping and optional dry-run preview.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * batch-update-material-instance-scalar-parameter
 */
/**
 * @begin batch-update-material-instance-scalar-parameter
 * @summary Updates RoughnessMultiplier on environment UMaterialInstanceConstant assets within safe PBR bounds and emits a JSON summary.
 * @topic CodeMode
 */
FName TargetFolder = n"/Game/Environment/Materials";
FName ParameterName = n"RoughnessMultiplier";
float32 TargetScale = 1.15f;
float32 MinClamp = 0.08f;
float32 MaxClamp = 1.0f;
bool bDryRun = false;

TArray<FAssetData> MaterialAssets;
AssetRegistry::GetAssetsByPath(TargetFolder, MaterialAssets, true);

FJsonArray UpdatedEntries;
int32 InspectedCount = 0;
int32 ModifiedCount = 0;
int32 SkippedCount = 0;

for (int32 Index = 0; Index < MaterialAssets.Num(); ++Index)
{
	UObject LoadedAsset = MaterialAssets[Index].GetAsset();
	UMaterialInstanceConstant MaterialInstance = Cast<UMaterialInstanceConstant>(LoadedAsset);
	if (MaterialInstance == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	float32 CurrentValue = UMaterialEditingLibrary::GetMaterialInstanceScalarParameterValue(MaterialInstance, ParameterName);
	float32 NextValue = Math::Clamp(CurrentValue * TargetScale, MinClamp, MaxClamp);
	if (Math::Abs(NextValue - CurrentValue) < 0.001f)
	{
		SkippedCount += 1;
		continue;
	}

	if (!bDryRun)
	{
		MaterialInstance.Modify();
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(MaterialInstance, ParameterName, NextValue);
		UMaterialEditingLibrary::UpdateMaterialInstance(MaterialInstance);
	}

	ModifiedCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("assetPath", MaterialInstance.GetPathName());
	Entry.SetNumberField("previousValue", CurrentValue);
	Entry.SetNumberField("newValue", NextValue);
	UpdatedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("folder", f"{TargetFolder}");
Report.SetStringField("parameter", f"{ParameterName}");
Report.SetBoolField("dryRun", bDryRun);
Report.SetNumberField("inspectedInstances", InspectedCount);
Report.SetNumberField("modifiedInstances", ModifiedCount);
Report.SetNumberField("skippedInstances", SkippedCount);
Report.SetArrayField("updated", UpdatedEntries);

Log(f"Updated {ModifiedCount} of {InspectedCount} material instances for scalar parameter {ParameterName}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
