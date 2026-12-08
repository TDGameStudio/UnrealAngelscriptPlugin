/**
 * @version v1
 * @summary Audits MetaHuman facial animated wrinkle and cavity map texture resolutions, streaming flags, and VRAM footprint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MetaHumanRigLogic
 * @topic Cap:TexturePixelInspect
 *
 * check-face-rig-animated-wrinkle-map-tex-budget
 */
/**
 * @begin check-face-rig-animated-wrinkle-map-tex-budget
 * @summary Scans MetaHuman face texture folders to catch oversized 8K wrinkle maps, NeverStream flags, or excessive cumulative VRAM budgets.
 * @topic CodeMode
 */
int32 MaxWrinkleMapDim = 4096;
float32 MaxFaceTextureVramMb = 96.0f;

TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/MetaHumans"), TextureAssets, true);

FJsonArray OversizedWrinkleMaps;
int32 InspectedFaceTextures = 0;
float32 TotalFaceVramMb = 0.0f;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString AssetNameStr = FString::Format("{}", TextureAssets[Index].AssetName);
	if (!AssetNameStr.Contains("WM") && !AssetNameStr.Contains("Wrinkle") && !AssetNameStr.Contains("Cavity"))
	{
		continue;
	}

	UTexture2D Tex = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Tex == nullptr)
	{
		continue;
	}

	InspectedFaceTextures += 1;
	int32 SizeX = Tex.Blueprint_GetSizeX();
	int32 SizeY = Tex.Blueprint_GetSizeY();
	bool bNeverStream = TextureAudit::IsNeverStreamEnabled(Tex);
	float32 VramMb = float32(TextureAudit::CalcVRAMBytes(Tex)) / (1024.0f * 1024.0f);
	TotalFaceVramMb += VramMb;

	if (SizeX > MaxWrinkleMapDim || SizeY > MaxWrinkleMapDim || bNeverStream)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Tex.GetPathName());
		Entry.SetNumberField("sizeX", SizeX);
		Entry.SetNumberField("sizeY", SizeY);
		Entry.SetBoolField("neverStream", bNeverStream);
		Entry.SetNumberField("vramMb", VramMb);
		OversizedWrinkleMaps.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedWrinkleTextures", InspectedFaceTextures);
Report.SetNumberField("totalWrinkleVramMb", TotalFaceVramMb);
Report.SetNumberField("vramBudgetMb", MaxFaceTextureVramMb);
Report.SetNumberField("violationCount", OversizedWrinkleMaps.Num());
Report.SetArrayField("oversizedWrinkleMaps", OversizedWrinkleMaps);

if (OversizedWrinkleMaps.Num() > 0 || TotalFaceVramMb > MaxFaceTextureVramMb)
{
	UE_LOGFMT(LogAngelscript, Warning, "FaceRig wrinkle map audit flagged {} textures (total {} MB VRAM).", OversizedWrinkleMaps.Num(), TotalFaceVramMb);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} MetaHuman wrinkle/cavity textures within {} MB VRAM budget.", InspectedFaceTextures, MaxFaceTextureVramMb);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
