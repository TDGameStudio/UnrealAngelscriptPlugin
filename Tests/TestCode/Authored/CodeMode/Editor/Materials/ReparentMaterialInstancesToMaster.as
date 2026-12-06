/**
 * @version v1
 * @summary Reparents legacy material instances from a deprecated master material to a unified uber-master while logging affected assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * reparent-material-instances-to-master
 */
/**
 * @begin reparent-material-instances-to-master
 * @summary Finds UMaterialInstanceConstant assets referencing a deprecated master material and reparents them to the new standard master.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsystem = UEditorAssetSubsystem::Get();
if (AssetSubsystem == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable.");
}

FString LegacyMasterPath = "/Game/Materials/Legacy/M_Prop_Legacy";
UMaterialInterface TargetMaster = Cast<UMaterialInterface>(AssetSubsystem.LoadAsset("/Game/Materials/Master/M_Prop_UberMaster"));
if (TargetMaster == nullptr)
{
	Throw("Target master material /Game/Materials/Master/M_Prop_UberMaster could not be loaded.");
}

FAssetRegistryDependencyOptions DepOptions;
TArray<FName> Referencers;
AssetRegistry::GetReferencers(FName(LegacyMasterPath), DepOptions, Referencers);

FJsonArray ReparentedList;
int32 ReparentedCount = 0;

for (int32 Index = 0; Index < Referencers.Num(); ++Index)
{
	FString PackagePath = f"{Referencers[Index]}";
	UMaterialInstanceConstant Instance = Cast<UMaterialInstanceConstant>(AssetSubsystem.LoadAsset(PackagePath));
	if (Instance == nullptr)
	{
		continue;
	}

	UMaterialInterface CurrentParent = Instance.Parent;
	if (CurrentParent == nullptr || !CurrentParent.GetPathName().StartsWith(LegacyMasterPath))
	{
		continue;
	}

	Instance.Modify();
	UMaterialEditingLibrary::SetMaterialInstanceParent(Instance, TargetMaster);
	UMaterialEditingLibrary::UpdateMaterialInstance(Instance);
	ReparentedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("instancePath", Instance.GetPathName());
	Entry.SetStringField("oldParent", CurrentParent.GetPathName());
	Entry.SetStringField("newParent", TargetMaster.GetPathName());
	ReparentedList.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("legacyMaster", LegacyMasterPath);
Report.SetStringField("targetMaster", TargetMaster.GetPathName());
Report.SetNumberField("reparentedCount", ReparentedCount);
Report.SetArrayField("reparented", ReparentedList);

Log(f"Reparented {ReparentedCount} material instances from {LegacyMasterPath} to {TargetMaster.GetPathName()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
