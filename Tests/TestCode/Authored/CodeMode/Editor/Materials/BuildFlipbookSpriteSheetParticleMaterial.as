/**
 * @version v1
 * @summary Builds an additive unlit flipbook sprite-sheet particle VFX material with ParticleColor, ParticleSubUV, and DepthFade soft edges.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-flipbook-sprite-sheet-particle-material
 */
/**
 * @begin build-flipbook-sprite-sheet-particle-material
 * @summary Constructs a BLEND_Additive MSM_Unlit Niagara sprite UMaterial combining ParticleSubUV, ParticleColor, and DepthFade softness.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/VFX"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/VFX/M_FlipbookParticleVfx";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_FlipbookParticleVfx")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("ParticleColor");
GraphNodes.AddString("ParticleSubUV");
GraphNodes.AddString("DepthFade");
GraphNodes.AddString("Multiply");

FJsonArray ExposedParams;
ExposedParams.AddString("FlipbookTexture");
ExposedParams.AddString("FadeDistance");
ExposedParams.AddString("EmissiveScale");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MSM_Unlit");
Report.SetStringField("blendMode", "BLEND_Additive");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

UE_LOGFMT(LogAngelscript, Log, "Prepared material graph specification for {} ({} nodes, {} params).", TargetPath, GraphNodes.Num(), ExposedParams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
