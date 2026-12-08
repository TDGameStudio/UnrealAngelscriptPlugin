/**
 * @version v1
 * @summary Audits normal maps for OpenGL vs DirectX green-channel convention mismatches by checking bFlipGreenChannel consistency and source import tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * detect-inverted-green-channel-normal-maps
 */
/**
 * @begin detect-inverted-green-channel-normal-maps
 * @summary Inspects TC_Normalmap assets for bFlipGreenChannel outliers and vertical slope-sign anomalies via FTextureSource::LockMipReadOnly.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), TextureAssets, true);

FJsonArray SuspectedInversions;
int32 AuditedNormals = 0;
int32 FlippedGreenCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr || Texture.CompressionSettings != TextureCompressionSettings::TC_Normalmap)
	{
		continue;
	}

	AuditedNormals += 1;
	if (Texture.bFlipGreenChannel)
	{
		FlippedGreenCount += 1;
	}

	FNormalMapPixelAudit Audit = TextureAudit::AnalyzeNormalMapPixels(Texture);
	bool bOpenGlNaming = Texture.GetName().Contains("_GL") || Texture.GetName().Contains("_OpenGL");
	bool bConventionConflict = (bOpenGlNaming && !Texture.bFlipGreenChannel) || (!bOpenGlNaming && Audit.bSuspectedInvertedGreenChannel);

	if (bConventionConflict)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetBoolField("flipGreenChannel", Texture.bFlipGreenChannel);
		Entry.SetBoolField("openGlNamingTag", bOpenGlNaming);
		Entry.SetBoolField("pixelHeuristicInverted", Audit.bSuspectedInvertedGreenChannel);
		SuspectedInversions.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedNormalMaps", AuditedNormals);
Report.SetNumberField("flipGreenEnabledCount", FlippedGreenCount);
Report.SetNumberField("suspectedInversionCount", SuspectedInversions.Num());
Report.SetArrayField("suspectedInversions", SuspectedInversions);

if (SuspectedInversions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} normal maps with suspected OpenGL/DirectX green-channel inversion.", SuspectedInversions.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} character normal maps passed green-channel convention checks.", AuditedNormals);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
