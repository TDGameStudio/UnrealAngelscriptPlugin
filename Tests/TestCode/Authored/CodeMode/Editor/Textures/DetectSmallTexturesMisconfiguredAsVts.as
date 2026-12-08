/**
 * @version v1
 * @summary Detects small or UI Texture2D assets misconfigured with VirtualTextureStreaming enabled where VT indirection overhead hurts performance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * detect-small-textures-misconfigured-as-vts
 */
/**
 * @begin detect-small-textures-misconfigured-as-vts
 * @summary Flags VirtualTextureStreaming textures at or below 512 pixels or assigned to UI and ColorLookupTable LOD groups.
 * @topic CodeMode
 */
int32 SmallTextureThresholdPx = 512;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

FJsonArray MisconfiguredVts;
int32 TotalVtTextures = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", TextureAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UTexture2D Tex = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Tex == nullptr || !Tex.VirtualTextureStreaming)
	{
		continue;
	}

	TotalVtTextures += 1;
	int32 Width = Tex.Blueprint_GetSizeX();
	int32 Height = Tex.Blueprint_GetSizeY();
	bool bTooSmall = Width <= SmallTextureThresholdPx && Height <= SmallTextureThresholdPx;
	bool bForbiddenGroup = Tex.LODGroup == TextureGroup::TEXTUREGROUP_UI || Tex.LODGroup == TextureGroup::TEXTUREGROUP_ColorLookupTable;

	if (bTooSmall || bForbiddenGroup)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Tex.GetPathName());
		Entry.SetNumberField("width", Width);
		Entry.SetNumberField("height", Height);
		Entry.SetStringField("lodGroup", FString::Format("{}", Tex.LODGroup));
		Entry.SetNumberField("vramBytes", TextureAudit::CalcVRAMBytes(Tex));
		Entry.SetStringField("reason", bForbiddenGroup ? "UI or LUT texture should never use VT streaming." : "Small texture incurs VT page-table overhead without streaming savings.");
		MisconfiguredVts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalVirtualTextures", TotalVtTextures);
Report.SetNumberField("smallTextureThresholdPx", SmallTextureThresholdPx);
Report.SetNumberField("misconfiguredCount", MisconfiguredVts.Num());
Report.SetArrayField("misconfiguredVirtualTextures", MisconfiguredVts);

if (MisconfiguredVts.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} small or UI/LUT textures misconfigured with VirtualTextureStreaming enabled.", MisconfiguredVts.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Streaming Virtual Textures meet resolution and LODGroup guidelines.", TotalVtTextures);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
