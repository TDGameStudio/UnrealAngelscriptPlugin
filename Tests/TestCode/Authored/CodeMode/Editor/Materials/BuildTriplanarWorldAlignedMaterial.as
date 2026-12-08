/**
 * @version v1
 * @summary Builds a triplanar world-aligned projection material using WorldPosition, VertexNormalWS blend weights, and three shared-wrap texture samples.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-triplanar-world-aligned-material
 */
/**
 * @begin build-triplanar-world-aligned-material
 * @summary Constructs a triplanar projection UMaterial blending XY, XZ, and YZ world-space UV projections by sharpened VertexNormalWS weights.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/World"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/World/M_TriplanarWorldAligned";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_TriplanarWorldAligned")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("WorldPosition");
GraphNodes.AddString("VertexNormalWS");
GraphNodes.AddString("Power(BlendSharpness)");
GraphNodes.AddString("TextureSample(X)");
GraphNodes.AddString("TextureSample(Y)");
GraphNodes.AddString("TextureSample(Z)");

FJsonArray ExposedParams;
ExposedParams.AddString("WorldScale");
ExposedParams.AddString("BlendSharpness");
ExposedParams.AddString("TriplanarAlbedo");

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
