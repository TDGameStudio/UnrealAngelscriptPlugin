/**
 * @version v1
 * @summary Probes FMaterialResource shader-map DDC keys via CachedDataProbablyExists to predict cold shader-compile storms before opening levels or launching cooks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DerivedDataCache
 *
 * check-shader-map-ddc-key-cold-misses
 */
/**
 * @begin check-shader-map-ddc-key-cold-misses
 * @summary Evaluates shader-map DDC key residency for /Game/Materials assets on the active shader platform and reports materials with cold DDC misses.
 * @topic CodeMode
 */
const FString TargetShaderPlatform = "PCD3D_SM6";

TArray<FAssetData> MaterialAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Materials", MaterialAssets, true);

FJsonArray ColdMaterials;
int32 AuditedMaterials = 0;
int32 WarmShaderMaps = 0;
int32 ColdShaderMaps = 0;

for (int32 Index = 0; Index < MaterialAssets.Num(); ++Index)
{
	FName ClassName = MaterialAssets[Index].AssetClassPath.AssetName;
	if (ClassName != n"Material" && ClassName != n"MaterialInstanceConstant")
	{
		continue;
	}

	UMaterialInterface Mat = cast<UMaterialInterface>(MaterialAssets[Index].GetAsset());
	if (Mat == nullptr)
	{
		continue;
	}
	AuditedMaterials += 1;

	TArray<FString> ShaderMapDDCKeys;
	DDCAudit::GetMaterialShaderMapDDCKeys(Mat, TargetShaderPlatform, ShaderMapDDCKeys);

	int32 MatColdCount = 0;
	for (int32 k = 0; k < ShaderMapDDCKeys.Num(); ++k)
	{
		if (DDCAudit::CachedDataProbablyExists(ShaderMapDDCKeys[k]))
		{
			WarmShaderMaps += 1;
		}
		else
		{
			ColdShaderMaps += 1;
			MatColdCount += 1;
		}
	}

	if (MatColdCount > 0)
	{
		FJsonObject Item;
		Item.SetStringField("materialPath", Mat.GetPathName());
		Item.SetNumberField("totalShaderMapKeys", ShaderMapDDCKeys.Num());
		Item.SetNumberField("coldMissCount", MatColdCount);
		ColdMaterials.AddObject(Item);
	}
}

int32 TotalKeys = WarmShaderMaps + ColdShaderMaps;
float64 WarmRatioPct = (TotalKeys > 0) ? (float64(WarmShaderMaps) * 100.0 / float64(TotalKeys)) : 100.0;

FJsonObject Report;
Report.SetStringField("shaderPlatform", TargetShaderPlatform);
Report.SetNumberField("auditedMaterials", AuditedMaterials);
Report.SetNumberField("warmShaderMapKeys", WarmShaderMaps);
Report.SetNumberField("coldShaderMapKeys", ColdShaderMaps);
Report.SetNumberField("warmCoveragePct", WarmRatioPct);
Report.SetNumberField("coldMaterialCount", ColdMaterials.Num());
Report.SetArrayField("coldMaterials", ColdMaterials);

if (ColdShaderMaps > 0)
{
	Warning(f"Shader DDC probe for {TargetShaderPlatform} found {ColdShaderMaps} cold shader maps across {ColdMaterials.Num()} materials ({WarmRatioPct}% warm).");
}
else
{
	Log(f"All {WarmShaderMaps} shader maps across {AuditedMaterials} materials are warm in DDC for {TargetShaderPlatform}.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
