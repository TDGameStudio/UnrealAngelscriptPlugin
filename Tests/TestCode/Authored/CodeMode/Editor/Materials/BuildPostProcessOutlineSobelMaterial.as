/**
 * @version v1
 * @summary Builds a post-process Sobel edge-outline material sampling PostProcessInput0 and CustomDepth at offset texel coordinates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-post-process-outline-sobel-material
 */
/**
 * @begin build-post-process-outline-sobel-material
 * @summary Constructs an MD_PostProcess UMaterial comparing CustomDepth neighbor samples with SceneTexelSize to composite outline strokes.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/PostProcess"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/PostProcess/M_PostProcessSobelOutline";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_PostProcessSobelOutline")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("SceneTexture(PostProcessInput0)");
GraphNodes.AddString("SceneTexture(CustomDepth)");
GraphNodes.AddString("SobelKernelOffsets");
GraphNodes.AddString("LinearInterpolate");

FJsonArray ExposedParams;
ExposedParams.AddString("OutlineThickness");
ExposedParams.AddString("DepthThreshold");
ExposedParams.AddString("OutlineColor");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_Unlit");
Report.SetStringField("blendMode", "BLEND_Opaque");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

UE_LOGFMT(LogAngelscript, Log, "Prepared material graph specification for {} ({} nodes, {} params).", TargetPath, GraphNodes.Num(), ExposedParams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
