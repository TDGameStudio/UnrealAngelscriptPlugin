/**
 * @version v1
 * @summary Inspects emissive textures via FTextureSource::LockMipReadOnly to detect completely black or ultra-sparse high-resolution emissive maps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-emissive-mask-sparsity-and-blackout
 */
/**
 * @begin check-emissive-mask-sparsity-and-blackout
 * @summary Scans _E and _Emissive Texture2D assets for 100% black images or < 1% lit coverage at >= 1024px resolution to reclaim VRAM.
 * @topic CodeMode
 */
float32 SparseCoverageCutoff = 0.01f;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), TextureAssets, true);

FJsonArray FlaggedEmissives;
int32 AuditedEmissives = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	FString AssetName = Texture.GetName();
	if (!AssetName.EndsWith("_E") && !AssetName.EndsWith("_Emissive"))
	{
		continue;
	}

	AuditedEmissives += 1;
	FTextureChannelStats Stats = TextureAudit::AnalyzeSourceChannels(Texture);
	bool bCompletelyBlack = Stats.MaxR <= 1 && Stats.MaxG <= 1 && Stats.MaxB <= 1;
	bool bHighResSparse = FMath::Max(Texture.GetSizeX(), Texture.GetSizeY()) >= 1024 && Stats.NonBlackPixelRatio < SparseCoverageCutoff;

	if (bCompletelyBlack || bHighResSparse)
	{
		int64 MemBytes = TextureAudit::CalcVRAMBytes(Texture, ETextureMipCount::TMC_AllMips);
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("width", Texture.GetSizeX());
		Entry.SetNumberField("height", Texture.GetSizeY());
		Entry.SetBoolField("isCompletelyBlack", bCompletelyBlack);
		Entry.SetNumberField("litPixelRatio", Stats.NonBlackPixelRatio);
		Entry.SetNumberField("vramMB", float64(MemBytes) / (1024.0 * 1024.0));
		FlaggedEmissives.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedEmissiveTextures", AuditedEmissives);
Report.SetNumberField("flaggedCount", FlaggedEmissives.Num());
Report.SetArrayField("flaggedEmissives", FlaggedEmissives);

UE_LOGFMT(LogAngelscript, Log, "Audited {} emissive maps; flagged {} black or ultra-sparse high-resolution textures.", AuditedEmissives, FlaggedEmissives.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
