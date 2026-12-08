/**
 * @version v1
 * @summary Linearizes sRGB BaseColor texture pixels via FTextureSource::LockMipReadOnly to flag albedo maps violating physical PBR luminance ceilings or floors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-albedo-pbr-luminance-range-pixels
 */
/**
 * @begin check-albedo-pbr-luminance-range-pixels
 * @summary Computes linearized pixel luminance histograms on _D and _BaseColor textures and flags assets exceeding 10% out-of-range PBR pixels.
 * @topic CodeMode
 */
float32 MaxViolationRatio = 0.10f;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), TextureAssets, true);

FJsonArray OutOfRangeAlbedos;
int32 AuditedAlbedos = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr || !Texture.SRGB)
	{
		continue;
	}

	FString AssetName = Texture.GetName();
	if (!AssetName.EndsWith("_D") && !AssetName.EndsWith("_BaseColor") && !AssetName.EndsWith("_Albedo"))
	{
		continue;
	}

	AuditedAlbedos += 1;
	FPbrLuminanceAudit LumAudit = TextureAudit::AnalyzeAlbedoLuminance(Texture, 0.02f, 0.85f);
	if (LumAudit.RatioBelowMin > MaxViolationRatio || LumAudit.RatioAboveMax > MaxViolationRatio)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("ratioBelowCharcoalFloor", LumAudit.RatioBelowMin);
		Entry.SetNumberField("ratioAboveSnowCeiling", LumAudit.RatioAboveMax);
		Entry.SetNumberField("meanLinearLuminance", LumAudit.MeanLinearLuminance);
		OutOfRangeAlbedos.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedAlbedoTextures", AuditedAlbedos);
Report.SetNumberField("violationCount", OutOfRangeAlbedos.Num());
Report.SetArrayField("violations", OutOfRangeAlbedos);

UE_LOGFMT(LogAngelscript, Log, "Audited {} albedo textures; {} exceed {}% PBR luminance violation ratio.", AuditedAlbedos, OutOfRangeAlbedos.Num(), MaxViolationRatio * 100.0f);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
