/**
 * @version v1
 * @summary Audits static switch parameter overrides on distant prop material instances and disables expensive parallax occlusion mapping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * audit-and-toggle-material-static-switches
 */
/**
 * @begin audit-and-toggle-material-static-switches
 * @summary Inspects bEnableParallaxOcclusion static switch parameters on LOD/background material instances and disables unnecessary overrides.
 * @topic CodeMode
 */
FName SwitchName = n"bEnableParallaxOcclusion";
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment/BackgroundProps", Assets, true);

FJsonArray ToggledEntries;
int32 AuditedCount = 0;
int32 DisabledCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterialInstanceConstant Instance = Cast<UMaterialInstanceConstant>(Assets[Index].GetAsset());
	if (Instance == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	bool bCurrentSwitch = UMaterialEditingLibrary::GetMaterialInstanceStaticSwitchParameterValue(Instance, SwitchName);
	if (!bCurrentSwitch)
	{
		continue;
	}

	Instance.Modify();
	UMaterialEditingLibrary::SetMaterialInstanceStaticSwitchParameterValue(Instance, SwitchName, false);
	UMaterialEditingLibrary::UpdateMaterialInstance(Instance);
	DisabledCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("assetPath", Instance.GetPathName());
	Entry.SetStringField("switchParameter", f"{SwitchName}");
	Entry.SetBoolField("previousValue", true);
	Entry.SetBoolField("newValue", false);
	ToggledEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("switchParameter", f"{SwitchName}");
Report.SetNumberField("auditedInstances", AuditedCount);
Report.SetNumberField("disabledCount", DisabledCount);
Report.SetArrayField("toggled", ToggledEntries);

Log(f"Disabled {SwitchName} on {DisabledCount} background prop material instances out of {AuditedCount} audited.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
