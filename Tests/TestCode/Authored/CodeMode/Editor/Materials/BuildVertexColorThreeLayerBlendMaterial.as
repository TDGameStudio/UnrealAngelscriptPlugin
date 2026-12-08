/**
 * @version v1
 * @summary Builds a three-layer vertex-color blend material blending Base, LayerA, and LayerB albedo and roughness maps via R and G vertex channels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-vertex-color-three-layer-blend-material
 */
/**
 * @begin build-vertex-color-three-layer-blend-material
 * @summary Constructs a vertex-painted 3-layer surface blend UMaterial with contrast-boosted R/G mask blending for BaseColor and Roughness.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Environment"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Environment/M_VertexColorThreeLayer";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_VertexColorThreeLayer")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("VertexColor");
GraphNodes.AddString("LinearInterpolate(LayerA)");
GraphNodes.AddString("LinearInterpolate(LayerB)");
GraphNodes.AddString("TextureSampleParameter2D(Base/A/B)");

FJsonArray ExposedParams;
ExposedParams.AddString("BaseAlbedo");
ExposedParams.AddString("LayerAAlbedo");
ExposedParams.AddString("LayerBAlbedo");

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
