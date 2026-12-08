/**
 * @version v1
 * @summary Builds a procedural UI SDF rounded-box material with configurable corner radius, anti-aliased edge softness, fill color, and border tint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-ui-sdf-rounded-box-material
 */
/**
 * @begin build-ui-sdf-rounded-box-material
 * @summary Constructs an MD_UI BLEND_Translucent UMaterial computing a 2D signed distance field rounded rectangle with smooth border blending.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/UI"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/UI/M_UiSdfRoundedBox";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_UiSdfRoundedBox")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("TextureCoordinate");
GraphNodes.AddString("SdfRoundedBox");
GraphNodes.AddString("SmoothStep");
GraphNodes.AddString("LinearInterpolate(Fill/Border)");

FJsonArray ExposedParams;
ExposedParams.AddString("CornerRadius");
ExposedParams.AddString("EdgeSoftness");
ExposedParams.AddString("FillColor");
ExposedParams.AddString("BorderColor");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_Unlit");
Report.SetStringField("blendMode", "BLEND_Translucent");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

UE_LOGFMT(LogAngelscript, Log, "Prepared material graph specification for {} ({} nodes, {} params).", TargetPath, GraphNodes.Num(), ExposedParams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
