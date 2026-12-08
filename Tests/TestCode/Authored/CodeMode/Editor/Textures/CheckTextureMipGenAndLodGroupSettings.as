/**
 * @version v1
 * @summary Audits Texture2D MipGenSettings and LODGroup assignments to flag world textures missing mipmaps or miscategorized as UI textures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-texture-mip-gen-and-lod-group-settings
 */
/**
 * @begin check-texture-mip-gen-and-lod-group-settings
 * @summary Scans world and character Texture2D assets for TMGS_NoMipmaps or TEXTUREGROUP_UI assignments that cause aliasing and VRAM spikes.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), TextureAssets, true);

FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	bool bNoMips = Texture.MipGenSettings == TextureMipGenSettings::TMGS_NoMipmaps;
	bool bWrongUiGroup = Texture.LODGroup == TextureGroup::TEXTUREGROUP_UI;

	if (bNoMips || bWrongUiGroup)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("width", Texture.GetSizeX());
		Entry.SetNumberField("height", Texture.GetSizeY());
		Entry.SetBoolField("noMipmaps", bNoMips);
		Entry.SetBoolField("assignedToUiLodGroup", bWrongUiGroup);
		Entry.SetStringField("lodGroup", FString::Format("{}", Texture.LODGroup));
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTextures", AuditedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} character textures; found {} MipGen or LODGroup violations.", AuditedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
