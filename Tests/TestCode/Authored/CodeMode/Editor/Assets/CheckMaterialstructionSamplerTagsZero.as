/**
 * @version v1
 * @summary Audits base Material assets via zero-load AssetRegistry tags to detect materials approaching the hardware texture sampler limit.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-materialstruction-sampler-tags-zero
 */
/**
 * @begin check-materialstruction-sampler-tags-zero
 * @summary Reads NumTextureSamples and ShadingModel AssetRegistry tags on /Game/ Material assets and flags shaders using 12 or more texture samplers.
 * @topic CodeMode
 */
TArray<FAssetData> MaterialAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"Material"), MaterialAssets);

const int32 SamplerWarningLimit = 12;
int32 GameMaterialsScanned = 0;
int32 MaxSamplersObserved = 0;
FJsonArray HighSamplerMaterials;

for (int32 Index = 0; Index < MaterialAssets.Num(); ++Index)
{
	FAssetData Asset = MaterialAssets[Index];
	FString PkgPath = f"{Asset.PackageName}";
	if (!PkgPath.StartsWith("/Game/"))
	{
		continue;
	}

	GameMaterialsScanned += 1;

	FString SamplerStr;
	FString ShadingModelStr;
	IAssetRegistry::GetAssetTagValue(Asset, n"NumTextureSamples", SamplerStr);
	IAssetRegistry::GetAssetTagValue(Asset, n"ShadingModel", ShadingModelStr);

	int32 SamplerCount = String::Conv_StringToInt(SamplerStr);
	if (SamplerCount > MaxSamplersObserved)
	{
		MaxSamplersObserved = SamplerCount;
	}

	if (SamplerCount >= SamplerWarningLimit)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", PkgPath);
		Item.SetNumberField("numTextureSamples", SamplerCount);
		Item.SetStringField("shadingModel", ShadingModelStr);
		HighSamplerMaterials.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("gameMaterialsScanned", GameMaterialsScanned);
Report.SetNumberField("samplerWarningLimit", SamplerWarningLimit);
Report.SetNumberField("maxSamplersObserved", MaxSamplersObserved);
Report.SetNumberField("flaggedCount", HighSamplerMaterials.Num());
Report.SetArrayField("highSamplerMaterials", HighSamplerMaterials);

if (HighSamplerMaterials.Num() > 0)
{
	Warning(f"Found {HighSamplerMaterials.Num()} materials with >= {SamplerWarningLimit} texture samplers (peak {MaxSamplersObserved}).");
}
else
{
	Log(f"All {GameMaterialsScanned} base materials remain below {SamplerWarningLimit} texture samplers.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
