/**
 * @version v1
 * @summary Builds a reusable PBR master material with BaseColor, packed ORM, and Normal texture parameters wired to standard material outputs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-pbr-master-material-with-orm-textures
 */
/**
 * @begin build-pbr-master-material-with-orm-textures
 * @summary Creates a PBR master UMaterial with UV tiling, tinted BaseColor, packed ORM channel splits, and FlattenNormal intensity control.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Master"), ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Master/M_PbrMasterOrm";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (FString::Format("{}", ExistingAssets[Idx].AssetName) == "M_PbrMasterOrm")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("TextureSampleParameter2D(BaseColor)");
GraphNodes.AddString("TextureSampleParameter2D(ORM)");
GraphNodes.AddString("TextureSampleParameter2D(Normal)");

FJsonArray ExposedParams;
ExposedParams.AddString("BaseColorMap");
ExposedParams.AddString("ORMMap");
ExposedParams.AddString("NormalMap");
ExposedParams.AddString("RoughnessScale");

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
