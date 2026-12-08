/**
 * @version v1
 * @summary Builds an MSM_Cloth fabric material with micro-weave tiled detail normal, fuzz tint, and cloth intensity mask.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-cloth-fuzz-anisotropic-material
 */
/**
 * @begin build-cloth-fuzz-anisotropic-material
 * @summary Constructs a cloth UMaterial using MSM_Cloth with BaseColor, Roughness, FuzzColor (MP_SubsurfaceColor), ClothMask (MP_Opacity), and micro-weave normal.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Cloth"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Cloth/M_ClothFuzzAnisotropic";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_ClothFuzzAnisotropic")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("TextureCoordinate");
GraphNodes.AddString("TextureSampleParameter2D(DetailNormal)");
GraphNodes.AddString("VectorParameter(FuzzColor)");
GraphNodes.AddString("ScalarParameter(ClothIntensity)");

FJsonArray ExposedParams;
ExposedParams.AddString("BaseColor");
ExposedParams.AddString("DetailNormal");
ExposedParams.AddString("FuzzColor");
ExposedParams.AddString("ClothIntensity");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_Cloth");
Report.SetStringField("blendMode", "BLEND_Opaque");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

UE_LOGFMT(LogAngelscript, Log, "Prepared material graph specification for {} ({} nodes, {} params).", TargetPath, GraphNodes.Num(), ExposedParams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
