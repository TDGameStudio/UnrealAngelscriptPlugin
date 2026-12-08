/**
 * @version v1
 * @summary Ranks all project Texture2D assets by runtime VRAM footprint using CalcTextureMemorySizeEnum to surface the largest memory offenders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * rank-texture-vram-offenders
 */
/**
 * @begin rank-texture-vram-offenders
 * @summary Computes all-mip and resident-mip VRAM bytes via UTexture::CalcTextureMemorySizeEnum and flags textures above 16 MB.
 * @topic CodeMode
 */
int64 ThresholdBytes = 16 * 1024 * 1024;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

FJsonArray Offenders;
int64 TotalAllMipsBytes = 0;
int64 TotalResidentBytes = 0;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", TextureAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	int64 AllMipsBytes = TextureAudit::CalcVRAMBytes(Texture, ETextureMipCount::TMC_AllMips);
	int64 ResidentBytes = TextureAudit::CalcVRAMBytes(Texture, ETextureMipCount::TMC_ResidentMips);
	TotalAllMipsBytes += AllMipsBytes;
	TotalResidentBytes += ResidentBytes;

	if (AllMipsBytes >= ThresholdBytes)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("width", Texture.GetSizeX());
		Entry.SetNumberField("height", Texture.GetSizeY());
		Entry.SetNumberField("allMipsMB", float64(AllMipsBytes) / (1024.0 * 1024.0));
		Entry.SetNumberField("residentMipsMB", float64(ResidentBytes) / (1024.0 * 1024.0));
		Entry.SetStringField("compressionSettings", FString::Format("{}", Texture.CompressionSettings));
		Offenders.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTextures", AuditedCount);
Report.SetNumberField("totalAllMipsMB", float64(TotalAllMipsBytes) / (1024.0 * 1024.0));
Report.SetNumberField("totalResidentMipsMB", float64(TotalResidentBytes) / (1024.0 * 1024.0));
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Texture2D assets ({} MB total); {} exceed 16 MB.", AuditedCount, float64(TotalAllMipsBytes) / (1024.0 * 1024.0), Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
