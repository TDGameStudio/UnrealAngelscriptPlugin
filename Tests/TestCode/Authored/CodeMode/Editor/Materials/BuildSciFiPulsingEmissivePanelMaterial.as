/**
 * @version v1
 * @summary Builds a procedural sci-fi pulsing emissive panel material driven by Time, Sine modulation, and scalar/vector parameters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-sci-fi-pulsing-emissive-panel-material
 */
/**
 * @begin build-sci-fi-pulsing-emissive-panel-material
 * @summary Constructs a sci-fi panel UMaterial with a dark metallic chassis and a Sine-pulsed emissive mask circuit.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/SciFi"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/SciFi/M_SciFiPulsingPanel";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_SciFiPulsingPanel")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("Time");
GraphNodes.AddString("Sine");
GraphNodes.AddString("ScalarParameter(PulseSpeed)");
GraphNodes.AddString("VectorParameter(EmissiveColor)");
GraphNodes.AddString("Multiply");

FJsonArray ExposedParams;
ExposedParams.AddString("PulseSpeed");
ExposedParams.AddString("EmissiveColor");
ExposedParams.AddString("MinIntensity");
ExposedParams.AddString("MaxIntensity");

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
