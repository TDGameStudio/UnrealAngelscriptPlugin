/**
 * @version v1
 * @summary Audits high-resolution 2K and 4K Texture2D assets for Streaming Virtual Texture eligibility and estimates VRAM savings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * validate-svt-eligibility-by-resolution
 */
/**
 * @begin validate-svt-eligibility-by-resolution
 * @summary Scans Texture2D assets at or above 2048 pixels without VirtualTextureStreaming enabled and sums their VRAM footprint via TextureAudit.
 * @topic CodeMode
 */
int32 MinSvtResolution = 2048;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

FJsonArray SvtCandidates;
int32 InspectedHighRes = 0;
float64 CandidateVramMb = 0.0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", TextureAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/") || PackageStr.Contains("/UI/") || PackageStr.Contains("/HUD/"))
	{
		continue;
	}

	UTexture2D Tex = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Tex == nullptr)
	{
		continue;
	}

	int32 Width = Tex.Blueprint_GetSizeX();
	int32 Height = Tex.Blueprint_GetSizeY();
	if (Width < MinSvtResolution && Height < MinSvtResolution)
	{
		continue;
	}

	InspectedHighRes += 1;
	bool bPowerOfTwo = (Width > 0) && ((Width & (Width - 1)) == 0) && (Height > 0) && ((Height & (Height - 1)) == 0);
	if (!Tex.VirtualTextureStreaming && bPowerOfTwo && Tex.LODGroup != TextureGroup::TEXTUREGROUP_UI)
	{
		int64 VramBytes = TextureAudit::CalcVRAMBytes(Tex);
		float64 VramMb = float64(VramBytes) / (1024.0 * 1024.0);
		CandidateVramMb += VramMb;

		FJsonObject Entry;
		Entry.SetStringField("texturePath", Tex.GetPathName());
		Entry.SetNumberField("width", Width);
		Entry.SetNumberField("height", Height);
		Entry.SetNumberField("vramMb", VramMb);
		Entry.SetStringField("lodGroup", FString::Format("{}", Tex.LODGroup));
		SvtCandidates.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("minSvtResolutionPx", MinSvtResolution);
Report.SetNumberField("inspectedHighResTextures", InspectedHighRes);
Report.SetNumberField("svtCandidateCount", SvtCandidates.Num());
Report.SetNumberField("candidateAggregateVramMb", CandidateVramMb);
Report.SetArrayField("svtCandidates", SvtCandidates);

if (SvtCandidates.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Identified {} high-resolution textures ({} MB VRAM) eligible for Streaming Virtual Texturing.", SvtCandidates.Num(), CandidateVramMb);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} eligible high-resolution textures already utilize Streaming Virtual Texturing.", InspectedHighRes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
