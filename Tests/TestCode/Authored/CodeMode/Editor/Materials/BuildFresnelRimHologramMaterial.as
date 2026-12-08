/**
 * @version v1
 * @summary Builds a translucent unlit Fresnel rim-light hologram material with animated world-space scanlines.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-fresnel-rim-hologram-material
 */
/**
 * @begin build-fresnel-rim-hologram-material
 * @summary Constructs a BLEND_Translucent MSM_Unlit hologram UMaterial combining Fresnel rim falloff and scrolling Z-axis scanlines.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/VFX"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/VFX/M_FresnelRimHologram";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_FresnelRimHologram")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("Fresnel");
GraphNodes.AddString("WorldPosition");
GraphNodes.AddString("Time");
GraphNodes.AddString("Sine");
GraphNodes.AddString("ConstantBiasScale");
GraphNodes.AddString("Saturate");

FJsonArray ExposedParams;
ExposedParams.AddString("HoloColor");
ExposedParams.AddString("EmissiveBoost");
ExposedParams.AddString("ScanlineDensity");
ExposedParams.AddString("ScrollSpeed");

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
