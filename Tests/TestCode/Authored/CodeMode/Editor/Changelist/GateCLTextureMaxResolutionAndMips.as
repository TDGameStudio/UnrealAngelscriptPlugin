/**
 * @version v1
 * @summary Enforces power-of-two dimensions, mipmap generation, and LOD-group resolution ceilings on textures in the active changelist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:TexturePixelInspect
 * @topic Cap:ClangAutoBind
 *
 * gate-cl-texture-max-resolution-and-mips
 */
/**
 * @begin gate-cl-texture-max-resolution-and-mips
 * @summary Audits active changelist textures for non-POT world dimensions, disabled mipmaps, and excessive VRAM resolution caps.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 AuditedTextures = 0;
int64 TotalEstimatedVramBytes = 0;
FJsonArray Violations;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], PackageName))
	{
		continue;
	}

	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), Assets);
	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		if (FString::Format("{}", Assets[AssetIdx].AssetClassPath.AssetName) != "Texture2D")
		{
			continue;
		}

		UTexture2D Tex = Cast<UTexture2D>(Assets[AssetIdx].GetAsset());
		if (Tex == nullptr)
		{
			continue;
		}

		AuditedTextures += 1;
		int32 SizeX = Tex.GetSizeX();
		int32 SizeY = Tex.GetSizeY();
		int64 VramBytes = TextureAudit::CalcVRAMBytes(Tex);
		TotalEstimatedVramBytes += VramBytes;

		bool bIsUI = Tex.LODGroup == TextureGroup::TEXTUREGROUP_UI;
		int32 MaxAllowedDim = bIsUI ? 2048 : 4096;
		bool bIsPotX = (SizeX > 0) && ((SizeX & (SizeX - 1)) == 0);
		bool bIsPotY = (SizeY > 0) && ((SizeY & (SizeY - 1)) == 0);

		FJsonArray Reasons;
		if (!bIsUI && (!bIsPotX || !bIsPotY))
		{
			Reasons.AddString(FString::Format("Non-POT world texture dimensions {}x{}", SizeX, SizeY));
		}
		if (SizeX > MaxAllowedDim || SizeY > MaxAllowedDim)
		{
			Reasons.AddString(FString::Format("Exceeds max dimension {}: {}x{}", MaxAllowedDim, SizeX, SizeY));
		}
		if (!bIsUI && Tex.MipGenSettings == TextureMipGenSettings::TMGS_NoMipmaps)
		{
			Reasons.AddString("World/Character texture has TMGS_NoMipmaps enabled");
		}

		if (Reasons.Num() > 0)
		{
			FJsonObject Item;
			Item.SetStringField("packageName", PackageName);
			Item.SetNumberField("width", SizeX);
			Item.SetNumberField("height", SizeY);
			Item.SetNumberField("vramMB", float(VramBytes) / (1024.0f * 1024.0f));
			Item.SetArrayField("reasons", Reasons);
			Violations.AddObject(Item);
		}
	}
}

bool bGatePassed = Violations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedTextures", AuditedTextures);
Report.SetNumberField("totalEstimatedVramMB", float(TotalEstimatedVramBytes) / (1024.0f * 1024.0f));
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist texture resolution/mip gate found {} non-compliant textures.", Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist texture resolution/mip gate passed for {} textures.", AuditedTextures);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
