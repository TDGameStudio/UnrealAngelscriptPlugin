/**
 * @version v1
 * @summary Validates texture compression settings and sRGB flags against asset naming suffixes for textures in the active changelist.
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
 * gate-changelist-texture-compression-and-srgb
 */
/**
 * @begin gate-changelist-texture-compression-and-srgb
 * @summary Checks active changelist UTexture2D assets for _N normal-map, _ORM mask, and _D/_BC albedo compression and sRGB compliance.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 AuditedTextures = 0;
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
		FString Name = Tex.GetName();
		FString ExpectedRule = "";
		FString Issue = "";

		if (Name.EndsWith("_N") || Name.EndsWith("_Normal"))
		{
			ExpectedRule = "TC_Normalmap + sRGB=false";
			if (Tex.CompressionSettings != TextureCompressionSettings::TC_Normalmap || Tex.SRGB)
			{
				Issue = FString::Format("Expected TC_Normalmap and linear space, got compression={}, sRGB={}", int32(Tex.CompressionSettings), Tex.SRGB);
			}
		}
		else if (Name.EndsWith("_ORM") || Name.EndsWith("_RMA") || Name.EndsWith("_M"))
		{
			ExpectedRule = "TC_Masks + sRGB=false";
			if (Tex.CompressionSettings != TextureCompressionSettings::TC_Masks || Tex.SRGB)
			{
				Issue = FString::Format("Expected TC_Masks and linear space, got compression={}, sRGB={}", int32(Tex.CompressionSettings), Tex.SRGB);
			}
		}
		else if (Name.EndsWith("_D") || Name.EndsWith("_BC") || Name.EndsWith("_Albedo"))
		{
			ExpectedRule = "TC_Default + sRGB=true";
			if (Tex.CompressionSettings != TextureCompressionSettings::TC_Default || !Tex.SRGB)
			{
				Issue = FString::Format("Expected TC_Default and sRGB=true, got compression={}, sRGB={}", int32(Tex.CompressionSettings), Tex.SRGB);
			}
		}

		if (!Issue.IsEmpty())
		{
			FJsonObject BadTex;
			BadTex.SetStringField("packageName", PackageName);
			BadTex.SetStringField("textureName", Name);
			BadTex.SetStringField("expectedRule", ExpectedRule);
			BadTex.SetStringField("issue", Issue);
			Violations.AddObject(BadTex);
		}
	}
}

bool bGatePassed = Violations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedTextures", AuditedTextures);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist texture compression/sRGB gate failed on {} of {} textures.", Violations.Num(), AuditedTextures);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist texture compression/sRGB gate passed for all {} textures.", AuditedTextures);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
