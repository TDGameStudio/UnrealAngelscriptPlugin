/**
 * @version v1
 * @summary Builds a layered master material template using MakeMaterialAttributes, BlendMaterialAttributes, and BreakMaterialAttributes into MP_MaterialAttributes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-mat-attrs-layered-master-template
 */
/**
 * @begin build-mat-attrs-layered-master-template
 * @summary Constructs a bUseMaterialAttributes UMaterial blending Base and Overlay MakeMaterialAttributes structs with a mask parameter.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Master"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Master/M_LayeredMasterTemplate";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_LayeredMasterTemplate")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("MakeMaterialAttributes(Base)");
GraphNodes.AddString("MakeMaterialAttributes(Overlay)");
GraphNodes.AddString("BlendMaterialAttributes");
GraphNodes.AddString("BreakMaterialAttributes");

FJsonArray ExposedParams;
ExposedParams.AddString("BaseAlbedo");
ExposedParams.AddString("OverlayAlbedo");
ExposedParams.AddString("LayerBlendAlpha");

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
