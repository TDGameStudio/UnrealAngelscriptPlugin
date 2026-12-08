/**
 * @version v1
 * @summary Validates UDataRegistry RegistryType uniqueness, non-null ItemStruct declarations, and GameplayTag IdFormat prefixes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataRegistryInspect
 *
 * check-data-registry-id-format-and-item-struct
 */
/**
 * @begin check-data-registry-id-format-and-item-struct
 * @summary Audits RegistryType, ItemStruct, and FDataRegistryIdFormat across all UDataRegistry assets to catch duplicate types and missing structs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAllAssets(Assets);

TMap<FName, FString> RegistryTypeOwners;
FJsonArray Violations;
int32 ScannedRegistries = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("DataRegistry"))
	{
		continue;
	}

	UDataRegistry Registry = Cast<UDataRegistry>(Assets[Index].GetAsset());
	if (Registry == nullptr)
	{
		continue;
	}

	ScannedRegistries += 1;
	FName RegType = Registry.GetRegistryType();
	UScriptStruct ItemStruct = Registry.GetItemStruct();
	FDataRegistryIdFormat IdFormat = Registry.GetIdFormat();

	bool bMissingType = RegType.IsNone();
	bool bMissingStruct = ItemStruct == nullptr;
	bool bInvalidTagFormat = IdFormat.BaseGameplayTag.IsValid() && !DataRegistryAudit::IsGameplayTagRegistered(IdFormat.BaseGameplayTag);

	FString ExistingOwner;
	bool bDuplicateType = !bMissingType && RegistryTypeOwners.Find(RegType, ExistingOwner);
	if (!bMissingType && !bDuplicateType)
	{
		RegistryTypeOwners.Add(RegType, Registry.GetPathName());
	}

	if (bMissingType || bMissingStruct || bDuplicateType || bInvalidTagFormat)
	{
		FJsonObject Entry;
		Entry.SetStringField("registryPath", Registry.GetPathName());
		Entry.SetStringField("registryType", RegType.ToString());
		Entry.SetBoolField("missingType", bMissingType);
		Entry.SetBoolField("missingItemStruct", bMissingStruct);
		Entry.SetBoolField("duplicateRegistryType", bDuplicateType);
		Entry.SetBoolField("unregisteredBaseGameplayTag", bInvalidTagFormat);
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedRegistries", ScannedRegistries);
Report.SetNumberField("uniqueRegistryTypes", RegistryTypeOwners.Num());
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} RegistryType, ItemStruct, or IdFormat errors across {} UDataRegistry assets.", Violations.Num(), ScannedRegistries);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UDataRegistry assets declare unique RegistryTypes, valid ItemStructs, and registered IdFormat tags.", ScannedRegistries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
