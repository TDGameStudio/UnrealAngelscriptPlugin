/**
 * @version v1
 * @summary Audits Texture2D assets marked NeverStream and sums their permanently locked VRAM footprint to protect the texture streaming pool.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * inspect-never-stream-texture-vram-budget
 */
/**
 * @begin inspect-never-stream-texture-vram-budget
 * @summary Finds non-UI UTexture2D assets with NeverStream enabled and calculates total non-streamable VRAM via CalcTextureMemorySizeEnum.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

FJsonArray LockedTextures;
int64 TotalLockedBytes = 0;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", TextureAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/") || PackageStr.StartsWith("/Game/UI/"))
	{
		continue;
	}

	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	if (!Texture.NeverStream)
	{
		continue;
	}

	int64 AllMipsBytes = TextureAudit::CalcVRAMBytes(Texture, ETextureMipCount::TMC_AllMips);
	TotalLockedBytes += AllMipsBytes;

	FJsonObject Entry;
	Entry.SetStringField("texturePath", Texture.GetPathName());
	Entry.SetNumberField("width", Texture.GetSizeX());
	Entry.SetNumberField("height", Texture.GetSizeY());
	Entry.SetNumberField("lockedVramMB", float64(AllMipsBytes) / (1024.0 * 1024.0));
	Entry.SetStringField("lodGroup", FString::Format("{}", Texture.LODGroup));
	LockedTextures.AddObject(Entry);
}

float64 TotalLockedMB = float64(TotalLockedBytes) / (1024.0 * 1024.0);

FJsonObject Report;
Report.SetNumberField("auditedNonUiTextures", AuditedCount);
Report.SetNumberField("neverStreamCount", LockedTextures.Num());
Report.SetNumberField("totalLockedVramMB", TotalLockedMB);
Report.SetArrayField("neverStreamTextures", LockedTextures);

if (TotalLockedMB > 64.0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Non-UI NeverStream textures consume {} MB across {} assets.", TotalLockedMB, LockedTextures.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Non-UI NeverStream textures total {} MB across {} assets.", TotalLockedMB, LockedTextures.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
