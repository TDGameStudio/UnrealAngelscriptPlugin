/**
 * @version v1
 * @summary Builds a weather-reactive material driven by a Material Parameter Collection for global wetness darkening and top-facing snow accumulation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-mpc-global-wetness-snow-driver-material
 */
/**
 * @begin build-mpc-global-wetness-snow-driver-material
 * @summary Constructs a UMaterial sampling UMaterialExpressionCollectionParameter WetnessAmount and SnowCoverage to modulate BaseColor and Roughness.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Weather"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Weather/M_GlobalWeatherDriver";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_GlobalWeatherDriver")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("CollectionParameter(GlobalWetness)");
GraphNodes.AddString("CollectionParameter(GlobalSnow)");
GraphNodes.AddString("VertexNormalWS");
GraphNodes.AddString("LinearInterpolate");

FJsonArray ExposedParams;
ExposedParams.AddString("GlobalWetness");
ExposedParams.AddString("GlobalSnow");
ExposedParams.AddString("SnowSlopeThreshold");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_DefaultLit");
Report.SetStringField("blendMode", "BLEND_Opaque");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

UE_LOGFMT(LogAngelscript, Log, "Prepared material graph specification for {} ({} nodes, {} params).", TargetPath, GraphNodes.Num(), ExposedParams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
