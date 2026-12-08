/**
 * @version v1
 * @summary Measures Nanite adoption across environment prop StaticMeshes using zero-load AssetRegistry tags and lists dense non-Nanite holdouts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-nanite-adoption-zero-load
 */
/**
 * @begin check-nanite-adoption-zero-load
 * @summary Reads NaniteEnabled and Triangles AssetRegistry tags on /Game/Environment/Props StaticMeshes to compute Nanite adoption rate and list dense non-Nanite props.
 * @topic CodeMode
 */
TArray<FAssetData> PropAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/Props"), PropAssets, true);

const int32 NonNaniteTriThreshold = 15000;
int32 TotalStaticMeshes = 0;
int32 NaniteEnabledCount = 0;
FJsonArray DenseNonNaniteHoldouts;

for (int32 Index = 0; Index < PropAssets.Num(); ++Index)
{
	FAssetData Asset = PropAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("StaticMesh"))
	{
		continue;
	}

	TotalStaticMeshes += 1;
	FString NaniteTag;
	bool bHasNaniteTag = IAssetRegistry::GetAssetTagValue(Asset, FName("NaniteEnabled"), NaniteTag);
	bool bIsNanite = bHasNaniteTag && (NaniteTag == "True" || NaniteTag == "true" || NaniteTag == "1");

	if (bIsNanite)
	{
		NaniteEnabledCount += 1;
		continue;
	}

	FString TriTag;
	if (IAssetRegistry::GetAssetTagValue(Asset, FName("Triangles"), TriTag))
	{
		int32 TriCount = String::Conv_StringToInt(TriTag);
		if (TriCount >= NonNaniteTriThreshold)
		{
			FJsonObject Holdout;
			Holdout.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
			Holdout.SetNumberField("triangles", TriCount);
			DenseNonNaniteHoldouts.AddObject(Holdout);
		}
	}
}

float64 AdoptionPercent = TotalStaticMeshes > 0 ? (100.0 * float64(NaniteEnabledCount) / float64(TotalStaticMeshes)) : 0.0;

FJsonObject Report;
Report.SetNumberField("totalPropStaticMeshes", TotalStaticMeshes);
Report.SetNumberField("naniteEnabledCount", NaniteEnabledCount);
Report.SetNumberField("naniteAdoptionPercent", AdoptionPercent);
Report.SetNumberField("denseNonNaniteCount", DenseNonNaniteHoldouts.Num());
Report.SetArrayField("denseNonNaniteHoldouts", DenseNonNaniteHoldouts);

UE_LOGFMT(LogAngelscript, Log, "Nanite adoption on environment props: {}/{} ({}%), {} dense holdouts.", NaniteEnabledCount, TotalStaticMeshes, AdoptionPercent, DenseNonNaniteHoldouts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
