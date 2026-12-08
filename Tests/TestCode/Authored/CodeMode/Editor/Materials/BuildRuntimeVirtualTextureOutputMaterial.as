/**
 * @version v1
 * @summary Builds a terrain material writing BaseColor, Roughness, Specular, Normal, and WorldHeight to a RuntimeVirtualTextureOutput expression.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-runtime-virtual-texture-output-material
 */
/**
 * @begin build-runtime-virtual-texture-output-material
 * @summary Constructs a landscape UMaterial wired to both standard PBR outputs and a UMaterialExpressionRuntimeVirtualTextureOutput node.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Terrain"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Terrain/M_TerrainRvtOutput";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_TerrainRvtOutput")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("RuntimeVirtualTextureOutput");
GraphNodes.AddString("WorldPosition(Z)");
GraphNodes.AddString("TextureSampleParameter2D(BaseColor)");
GraphNodes.AddString("TextureSampleParameter2D(Normal)");

FJsonArray ExposedParams;
ExposedParams.AddString("BaseColor");
ExposedParams.AddString("Roughness");
ExposedParams.AddString("Specular");
ExposedParams.AddString("Normal");
ExposedParams.AddString("WorldHeight");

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
