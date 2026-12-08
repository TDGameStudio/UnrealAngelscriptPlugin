/**
 * @version v1
 * @summary Classifies opacity mask alpha channels as hard binary vs soft gradient via FTextureSource::LockMipReadOnly to convert misconfigured translucent materials to masked.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-alpha-mask-binary-vs-soft-gradient
 */
/**
 * @begin check-alpha-mask-binary-vs-soft-gradient
 * @summary Measures intermediate alpha pixel ratios (10 < A < 245) on foliage and decal opacity maps to identify binary masks wasting translucent sorting.
 * @topic CodeMode
 */
float32 BinaryIntermediateCeiling = 0.02f;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Foliage"), TextureAssets, true);

FJsonArray BinaryMaskCandidates;
int32 AuditedAlphaTextures = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr || Texture.CompressionNoAlpha)
	{
		continue;
	}

	FTextureChannelStats Stats = TextureAudit::AnalyzeSourceChannels(Texture);
	if (!Stats.bHasAlphaChannel)
	{
		continue;
	}

	AuditedAlphaTextures += 1;
	bool bIsBinaryMask = Stats.IntermediateAlphaPixelRatio <= BinaryIntermediateCeiling && Stats.MinAlpha < 20 && Stats.MaxAlpha > 235;
	if (!bIsBinaryMask)
	{
		continue;
	}

	int32 TranslucentUserCount = TextureAudit::CountTranslucentMaterialReferencers(Texture);
	if (TranslucentUserCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("intermediateAlphaRatio", Stats.IntermediateAlphaPixelRatio);
		Entry.SetNumberField("translucentMaterialReferencers", TranslucentUserCount);
		Entry.SetStringField("recommendation", "Switch referencing materials from BLEND_Translucent to BLEND_Masked");
		BinaryMaskCandidates.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedAlphaTextures", AuditedAlphaTextures);
Report.SetNumberField("binaryMaskUsedAsTranslucentCount", BinaryMaskCandidates.Num());
Report.SetArrayField("candidates", BinaryMaskCandidates);

if (BinaryMaskCandidates.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} binary alpha masks referenced by BLEND_Translucent materials that should use BLEND_Masked.", BinaryMaskCandidates.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} foliage alpha textures match their material blend modes.", AuditedAlphaTextures);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
