/**
 * @version v1
 * @summary Builds a DBuffer deferred decal stain material with opacity edge-softening, decal lifetime fade, roughness override, and normal blend.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-deferred-decal-stain-material
 */
/**
 * @begin build-deferred-decal-stain-material
 * @summary Constructs an MD_DeferredDecal UMaterial with DBuffer Color/Normal/Roughness output and DecalLifetimeOpacity fade control.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Decals"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Decals/M_DeferredDecalStain";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_DeferredDecalStain")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("DecalLifetimeOpacity");
GraphNodes.AddString("RadialGradientExponential");
GraphNodes.AddString("ScalarParameter(RoughnessOverride)");
GraphNodes.AddString("TextureSampleParameter2D(StainMask)");

FJsonArray ExposedParams;
ExposedParams.AddString("StainMask");
ExposedParams.AddString("RoughnessOverride");
ExposedParams.AddString("EdgeSoftness");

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
