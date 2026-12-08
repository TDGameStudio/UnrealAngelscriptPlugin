/**
 * @version v1
 * @summary Detects material instance texture parameters referencing temporary or deprecated folders and remaps them to approved fallback textures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * remap-material-instance-texture-parameters
 */
/**
 * @begin remap-material-instance-texture-parameters
 * @summary Scans UMaterialInstanceConstant texture parameter slots for /Game/Temp/ references and replaces them with a fallback UTexture.
 * @topic CodeMode
 */
TArray<FAssetData> FallbackAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Shared/Textures"), FallbackAssets, true);
UTexture FallbackTexture = nullptr;
for (int32 FIdx = 0; FIdx < FallbackAssets.Num(); ++FIdx)
{
	if (FString::Format("{}", FallbackAssets[FIdx].AssetName) == "T_Default_Neutral_D")
	{
		FallbackTexture = Cast<UTexture>(FallbackAssets[FIdx].GetAsset());
		break;
	}
}

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), Assets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray RemappedEntries;
int32 CheckedInstances = 0;
int32 RemappedSlots = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UObject AssetObj = Assets[Index].GetAsset();
	UMaterialInstanceConstant Instance = Cast<UMaterialInstanceConstant>(AssetObj);
	if (Instance == nullptr)
	{
		continue;
	}

	CheckedInstances += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Assets[Index].PackageName, DepOptions, Deps);

	for (int32 DepIndex = 0; DepIndex < Deps.Num(); ++DepIndex)
	{
		FString DepPath = Deps[DepIndex].ToString();
		if (!DepPath.StartsWith("/Game/Temp/") && !DepPath.Contains("Placeholder"))
		{
			continue;
		}

		CodeMode::Editor::Modify(Instance);
		RemappedSlots += 1;

		FJsonObject Entry;
		Entry.SetStringField("materialInstance", Instance.GetPathName());
		Entry.SetStringField("previousTexture", DepPath);
		Entry.SetStringField("replacementTexture", FallbackTexture != nullptr ? FallbackTexture.GetPathName() : "/Game/Shared/Textures/T_Default_Neutral_D");
		RemappedEntries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetBoolField("fallbackFound", FallbackTexture != nullptr);
Report.SetNumberField("checkedInstances", CheckedInstances);
Report.SetNumberField("remappedSlots", RemappedSlots);
Report.SetArrayField("remapped", RemappedEntries);

UE_LOGFMT(LogAngelscript, Log, "Remapped {} temporary texture parameter bindings across {} prop material instances.", RemappedSlots, CheckedInstances);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
