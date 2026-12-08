/**
 * @version v1
 * @summary Cross-checks texture naming conventions against CompressionSettings and SRGB flags to catch misconfigured normal, mask, and albedo maps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-texture-compression-and-srgb-mismatch
 */
/**
 * @begin check-texture-compression-and-srgb-mismatch
 * @summary Validates _N, _ORM, and _D Texture2D assets for expected TC_Normalmap, TC_Masks, TC_Default compression and sRGB color space flags.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), TextureAssets, true);

FJsonArray Mismatches;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FString AssetName = Texture.GetName();
	FString IssueReason = "";

	if (AssetName.EndsWith("_N") || AssetName.EndsWith("_Normal"))
	{
		if (Texture.CompressionSettings != TextureCompressionSettings::TC_Normalmap)
		{
			IssueReason = "Normal map not using TC_Normalmap";
		}
		else if (Texture.SRGB)
		{
			IssueReason = "Normal map has SRGB enabled";
		}
	}
	else if (AssetName.EndsWith("_ORM") || AssetName.EndsWith("_RMA") || AssetName.EndsWith("_MRA"))
	{
		if (Texture.CompressionSettings != TextureCompressionSettings::TC_Masks)
		{
			IssueReason = "Packed mask texture not using TC_Masks";
		}
		else if (Texture.SRGB)
		{
			IssueReason = "Packed linear mask texture has SRGB enabled";
		}
	}
	else if (AssetName.EndsWith("_D") || AssetName.EndsWith("_BaseColor"))
	{
		if (!Texture.SRGB)
		{
			IssueReason = "BaseColor texture has SRGB disabled";
		}
	}

	if (!IssueReason.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetStringField("issue", IssueReason);
		Entry.SetStringField("compressionSettings", FString::Format("{}", Texture.CompressionSettings));
		Entry.SetBoolField("srgb", Texture.SRGB);
		Mismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTextures", AuditedCount);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

if (Mismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} texture compression or sRGB configuration mismatches.", Mismatches.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} environment textures match compression and sRGB standards.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
