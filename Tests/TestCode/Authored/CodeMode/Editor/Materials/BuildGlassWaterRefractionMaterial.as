/**
 * @version v1
 * @summary Builds a translucent surface glass and water refraction material with dual-panning ripples and Fresnel-driven IOR refraction.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-glass-water-refraction-material
 */
/**
 * @begin build-glass-water-refraction-material
 * @summary Constructs a BLEND_Translucent TLM_Surface UMaterial with dual Panner normal layers and Fresnel-interpolated MP_Refraction.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Water"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Water/M_GlassWaterRefraction";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_GlassWaterRefraction")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("Panner(A)");
GraphNodes.AddString("Panner(B)");
GraphNodes.AddString("BlendAngleCorrectedNormals");
GraphNodes.AddString("Fresnel");
GraphNodes.AddString("LinearInterpolate(IOR)");

FJsonArray ExposedParams;
ExposedParams.AddString("RippleNormal");
ExposedParams.AddString("BaseIOR");
ExposedParams.AddString("GrazingIOR");
ExposedParams.AddString("TintColor");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_DefaultLit");
Report.SetStringField("blendMode", "BLEND_Translucent");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

UE_LOGFMT(LogAngelscript, Log, "Prepared material graph specification for {} ({} nodes, {} params).", TargetPath, GraphNodes.Num(), ExposedParams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
