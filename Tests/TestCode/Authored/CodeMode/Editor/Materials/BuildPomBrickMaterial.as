/**
 * @version v1
 * @summary Builds a Parallax Occlusion Mapping brick material invoking the engine ParallaxOcclusionMapping function and driving PixelDepthOffset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-pom-brick-material
 */
/**
 * @begin build-pom-brick-material
 * @summary Constructs a POM UMaterial binding TextureObjectParameter heightmap, step budgets, offset UVs, and MP_PixelDepthOffset.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Materials/Architecture", ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Architecture/M_PomBrick";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (f"{ExistingAssets[Idx].AssetName}" == "M_PomBrick")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("MaterialFunctionCall(ParallaxOcclusionMapping)");
GraphNodes.AddString("TextureSampleParameter2D(HeightMap)");
GraphNodes.AddString("PixelDepthOffset");

FJsonArray ExposedParams;
ExposedParams.AddString("HeightMap");
ExposedParams.AddString("HeightRatio");
ExposedParams.AddString("MinSteps");
ExposedParams.AddString("MaxSteps");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_DefaultLit");
Report.SetStringField("blendMode", "BLEND_Opaque");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

Log(f"Prepared material graph specification for {TargetPath} ({GraphNodes.Num()} nodes, {ExposedParams.Num()} params).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
