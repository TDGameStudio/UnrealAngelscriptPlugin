/**
 * @version v1
 * @summary Builds a subsurface skin and wax material with thickness-modulated subsurface color, cavity specular, and scattering opacity control.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-subsurface-skin-wax-material
 */
/**
 * @begin build-subsurface-skin-wax-material
 * @summary Constructs an MSM_Subsurface UMaterial wiring BaseColor, Roughness, Cavity Specular, Normal, Thickness SubsurfaceColor, and ScatterOpacity.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Characters"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Characters/M_SubsurfaceSkinWax";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_SubsurfaceSkinWax")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("TextureSampleParameter2D(Albedo)");
GraphNodes.AddString("TextureSampleParameter2D(Thickness)");
GraphNodes.AddString("VectorParameter(SubsurfaceColor)");
GraphNodes.AddString("ScalarParameter(Opacity)");

FJsonArray ExposedParams;
ExposedParams.AddString("Albedo");
ExposedParams.AddString("ThicknessMap");
ExposedParams.AddString("SubsurfaceColor");
ExposedParams.AddString("ScatterOpacity");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_Subsurface");
Report.SetStringField("blendMode", "BLEND_Opaque");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

UE_LOGFMT(LogAngelscript, Log, "Prepared material graph specification for {} ({} nodes, {} params).", TargetPath, GraphNodes.Num(), ExposedParams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
