/**
 * @version v1
 * @summary Audits normal map mip 0 pixels via FTextureSource::LockMipReadOnly to detect flat placeholder maps and unnormalized or inverted-Z vectors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * detect-flat-and-unnormalized-normal-maps
 */
/**
 * @begin detect-flat-and-unnormalized-normal-maps
 * @summary Decodes tangent-space normal vectors from TC_Normalmap source pixels to flag flat normal maps and invalid vector lengths or negative Z values.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), TextureAssets, true);

FJsonArray NormalViolations;
int32 AuditedNormalMaps = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr || Texture.CompressionSettings != TextureCompressionSettings::TC_Normalmap)
	{
		continue;
	}

	AuditedNormalMaps += 1;
	FNormalMapPixelAudit Audit = TextureAudit::AnalyzeNormalMapPixels(Texture);
	bool bIsFlat = Audit.TangentXYStdDev < 0.008f;
	bool bUnnormalized = Audit.PercentOutOfUnitLength > 0.05f;
	bool bInvertedZ = Audit.PercentNegativeOrLowZ > 0.02f;

	if (bIsFlat || bUnnormalized || bInvertedZ)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("width", Texture.GetSizeX());
		Entry.SetNumberField("height", Texture.GetSizeY());
		Entry.SetBoolField("isFlatNormalMap", bIsFlat);
		Entry.SetBoolField("hasUnnormalizedVectors", bUnnormalized);
		Entry.SetBoolField("hasLowOrNegativeZ", bInvertedZ);
		Entry.SetNumberField("xyStdDev", Audit.TangentXYStdDev);
		Entry.SetNumberField("percentOutOfUnitLength", Audit.PercentOutOfUnitLength);
		NormalViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedNormalMaps", AuditedNormalMaps);
Report.SetNumberField("violationCount", NormalViolations.Num());
Report.SetArrayField("violations", NormalViolations);

if (NormalViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} normal maps with flat, unnormalized, or inverted-Z pixel data.", NormalViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} normal maps passed pixel-level tangent vector validation.", AuditedNormalMaps);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
