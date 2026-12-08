/**
 * @version v1
 * @summary Checks UTexture platform-data DDC key residency across target cook platforms to identify textures that will stall cook with expensive compression.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DerivedDataCache
 *
 * check-texture-platform-data-ddc-coverage
 */
/**
 * @begin check-texture-platform-data-ddc-coverage
 * @summary Queries texture derived-data keys for Windows, PS5, and Android_ASTC across /Game/Textures to report cold cook compression candidates per platform.
 * @topic CodeMode
 */
TArray<FString> TargetPlatforms;
TargetPlatforms.Add("Windows");
TargetPlatforms.Add("PS5");
TargetPlatforms.Add("Android_ASTC");

TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Textures"), TextureAssets, true);

TMap<FString, int32> WarmByPlatform;
TMap<FString, int32> ColdByPlatform;
for (int32 p = 0; p < TargetPlatforms.Num(); ++p)
{
	WarmByPlatform.Add(TargetPlatforms[p], 0);
	ColdByPlatform.Add(TargetPlatforms[p], 0);
}

FJsonArray MultiPlatformColdTextures;
int32 AuditedTextures = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture Tex = cast<UTexture>(TextureAssets[Index].GetAsset());
	if (Tex == nullptr)
	{
		continue;
	}
	AuditedTextures += 1;

	FJsonArray MissingPlatforms;
	for (int32 p = 0; p < TargetPlatforms.Num(); ++p)
	{
		FString Plat = TargetPlatforms[p];
		FString DDCKey;
		if (!DDCAudit::BuildTexturePlatformDDCKey(Tex, Plat, DDCKey))
		{
			continue;
		}

		if (DDCAudit::CachedDataProbablyExists(DDCKey))
		{
			WarmByPlatform[Plat] = WarmByPlatform[Plat] + 1;
		}
		else
		{
			ColdByPlatform[Plat] = ColdByPlatform[Plat] + 1;
			MissingPlatforms.AddString(Plat);
		}
	}

	if (MissingPlatforms.Num() > 0 && MultiPlatformColdTextures.Num() < 200)
	{
		FJsonObject Item;
		Item.SetStringField("texturePath", Tex.GetPathName());
		Item.SetArrayField("coldPlatforms", MissingPlatforms);
		MultiPlatformColdTextures.AddObject(Item);
	}
}

FJsonObject PlatformSummary;
int32 TotalColdMisses = 0;
for (auto& __Pair : WarmByPlatform)
{
	auto PlatName = __Pair.Key;
	auto WarmCount = __Pair.Value;
	int32 ColdCount = ColdByPlatform[PlatName];
	TotalColdMisses += ColdCount;
	int32 Total = WarmCount + ColdCount;
	float64 CoveragePct = (Total > 0) ? (float64(WarmCount) * 100.0 / float64(Total)) : 100.0;

	FJsonObject PlatObj;
	PlatObj.SetNumberField("warmCount", WarmCount);
	PlatObj.SetNumberField("coldCount", ColdCount);
	PlatObj.SetNumberField("coveragePct", CoveragePct);
	PlatformSummary.SetObjectField(PlatName, PlatObj);
}

FJsonObject Report;
Report.SetNumberField("auditedTextures", AuditedTextures);
Report.SetNumberField("totalColdMisses", TotalColdMisses);
Report.SetObjectField("platformCoverage", PlatformSummary);
Report.SetArrayField("coldTextures", MultiPlatformColdTextures);

if (TotalColdMisses > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Texture DDC coverage audit detected {} cold platform builds across {} textures.", TotalColdMisses, MultiPlatformColdTextures.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} textures have 100% warm DDC coverage across Windows, PS5, and Android_ASTC.", AuditedTextures);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
