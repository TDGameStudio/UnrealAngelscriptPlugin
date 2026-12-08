/**
 * @version v1
 * @summary Inspects UI and icon RGBA textures via FTextureSource::LockMipReadOnly to detect unbled black or white transparent edge pixels causing alpha halos.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * detect-premul-alpha-halos-ui-tex
 */
/**
 * @begin detect-premul-alpha-halos-ui-tex
 * @summary Checks transparent border pixels adjacent to opaque regions on /Game/UI textures for black or white color fringes during bilinear filtering.
 * @topic CodeMode
 */
float32 FringeRatioThreshold = 0.08f;
TArray<FAssetData> UiTextures;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), UiTextures, true);

FJsonArray HaloOffenders;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < UiTextures.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(UiTextures[Index].GetAsset());
	if (Texture == nullptr || Texture.CompressionNoAlpha)
	{
		continue;
	}

	AuditedCount += 1;
	FAlphaFringeAudit FringeAudit = TextureAudit::AnalyzeAlphaEdgeBleed(Texture);
	if (FringeAudit.OpaqueBorderPixelCount == 0)
	{
		continue;
	}

	float32 BadEdgeRatio = float32(FringeAudit.UnbledBlackOrWhiteEdgePixels) / float32(FringeAudit.OpaqueBorderPixelCount);
	if (BadEdgeRatio >= FringeRatioThreshold)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("opaqueBorderPixels", FringeAudit.OpaqueBorderPixelCount);
		Entry.SetNumberField("unbledFringePixels", FringeAudit.UnbledBlackOrWhiteEdgePixels);
		Entry.SetNumberField("badEdgeRatio", BadEdgeRatio);
		HaloOffenders.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedUiTextures", AuditedCount);
Report.SetNumberField("haloOffenderCount", HaloOffenders.Num());
Report.SetArrayField("haloOffenders", HaloOffenders);

if (HaloOffenders.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} UI textures with unbled transparent border pixels likely to produce alpha halos.", HaloOffenders.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UI textures passed alpha edge bleed checks.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
