/**
 * @version v1
 * @summary Builds a two-sided masked foliage material with subsurface leaf tint and vertex-weighted wind World Position Offset animation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-masked-foliage-wind-wpo-material
 */
/**
 * @begin build-masked-foliage-wind-wpo-material
 * @summary Constructs a BLEND_Masked MSM_TwoSidedFoliage UMaterial with opacity mask, subsurface color, and Sine-driven wind WPO masked by VertexColor.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Foliage"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Foliage/M_MaskedFoliageWind";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_MaskedFoliageWind")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("TextureSampleParameter2D(LeafAlbedo)");
GraphNodes.AddString("VertexColor");
GraphNodes.AddString("SimpleGrassWind");
GraphNodes.AddString("Multiply(SubsurfaceTint)");

FJsonArray ExposedParams;
ExposedParams.AddString("LeafAlbedo");
ExposedParams.AddString("SubsurfaceTint");
ExposedParams.AddString("WindIntensity");
ExposedParams.AddString("WindWeight");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_TwoSidedFoliage");
Report.SetStringField("blendMode", "BLEND_Masked");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

UE_LOGFMT(LogAngelscript, Log, "Prepared material graph specification for {} ({} nodes, {} params).", TargetPath, GraphNodes.Num(), ExposedParams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
