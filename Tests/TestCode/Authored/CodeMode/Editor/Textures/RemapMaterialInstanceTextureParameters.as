/**
 * @version v1
 * @summary Detects material instance texture parameters referencing temporary or deprecated folders and remaps them to approved fallback textures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * remap-material-instance-texture-parameters
 */
/**
 * @begin remap-material-instance-texture-parameters
 * @summary Scans UMaterialInstanceConstant texture parameter slots for /Game/Temp/ references and replaces them with a fallback UTexture.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsystem = UEditorAssetSubsystem::Get();
if (AssetSubsystem == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable.");
}

UTexture FallbackTexture = Cast<UTexture>(AssetSubsystem.LoadAsset("/Game/Shared/Textures/T_Default_Neutral_D"));
if (FallbackTexture == nullptr)
{
	Throw("Fallback texture /Game/Shared/Textures/T_Default_Neutral_D could not be loaded.");
}

TArray<FName> TextureSlots;
TextureSlots.Add(n"BaseColorMap");
TextureSlots.Add(n"NormalMap");
TextureSlots.Add(n"ORMMap");

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Props", Assets, true);

FJsonArray RemappedEntries;
int32 CheckedInstances = 0;
int32 RemappedSlots = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterialInstanceConstant Instance = Cast<UMaterialInstanceConstant>(Assets[Index].GetAsset());
	if (Instance == nullptr)
	{
		continue;
	}

	CheckedInstances += 1;
	bool bInstanceChanged = false;

	for (int32 SlotIndex = 0; SlotIndex < TextureSlots.Num(); ++SlotIndex)
	{
		FName SlotName = TextureSlots[SlotIndex];
		UTexture BoundTexture = UMaterialEditingLibrary::GetMaterialInstanceTextureParameterValue(Instance, SlotName);
		if (BoundTexture == nullptr)
		{
			continue;
		}

		FString TexturePath = BoundTexture.GetPathName();
		if (!TexturePath.StartsWith("/Game/Temp/") && !TexturePath.Contains("Placeholder"))
		{
			continue;
		}

		Instance.Modify();
		UMaterialEditingLibrary::SetMaterialInstanceTextureParameterValue(Instance, SlotName, FallbackTexture);
		bInstanceChanged = true;
		RemappedSlots += 1;

		FJsonObject Entry;
		Entry.SetStringField("materialInstance", Instance.GetPathName());
		Entry.SetStringField("parameter", f"{SlotName}");
		Entry.SetStringField("previousTexture", TexturePath);
		Entry.SetStringField("replacementTexture", FallbackTexture.GetPathName());
		RemappedEntries.AddObject(Entry);
	}

	if (bInstanceChanged)
	{
		UMaterialEditingLibrary::UpdateMaterialInstance(Instance);
	}
}

FJsonObject Report;
Report.SetNumberField("checkedInstances", CheckedInstances);
Report.SetNumberField("remappedSlots", RemappedSlots);
Report.SetArrayField("remapped", RemappedEntries);

Log(f"Remapped {RemappedSlots} temporary texture parameter bindings across {CheckedInstances} prop material instances.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
