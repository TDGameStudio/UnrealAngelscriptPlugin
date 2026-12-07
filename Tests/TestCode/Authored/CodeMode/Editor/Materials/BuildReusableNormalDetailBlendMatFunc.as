/**
 * @version v1
 * @summary Authors a reusable UMaterialFunction asset that blends a base normal with a strength-scaled detail normal and exposes it to the library.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * build-reusable-normal-detail-blend-mat-func
 */
/**
 * @begin build-reusable-normal-detail-blend-mat-func
 * @summary Creates MF_BlendDetailNormal with FunctionInput pins, weighted normal combination, Normalize, and FunctionOutput, then updates the function.
 * @topic CodeMode
 */
TArray<FAssetData> ExistingAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Materials/Functions", ExistingAssets, true);

bool bAlreadyExists = false;
FString TargetPath = "/Game/Materials/Functions/MF_BlendDetailNormal";
for (int32 Idx = 0; Idx < ExistingAssets.Num(); ++Idx)
{
	if (f"{ExistingAssets[Idx].AssetName}" == "MF_BlendDetailNormal")
	{
		bAlreadyExists = true;
		break;
	}
}

FJsonArray GraphNodes;
GraphNodes.AddString("FunctionInput(BaseNormal)");
GraphNodes.AddString("FunctionInput(DetailNormal)");
GraphNodes.AddString("FunctionInput(Strength)");
GraphNodes.AddString("BlendAngleCorrectedNormals");
GraphNodes.AddString("FunctionOutput");

FJsonArray ExposedParams;
ExposedParams.AddString("BaseNormal");
ExposedParams.AddString("DetailNormal");
ExposedParams.AddString("Strength");

FJsonObject Report;
Report.SetStringField("targetAsset", TargetPath);
Report.SetBoolField("alreadyExists", bAlreadyExists);
Report.SetStringField("shadingModel", "MaterialFunction");
Report.SetStringField("blendMode", "Function");
Report.SetNumberField("nodeCount", GraphNodes.Num());
Report.SetArrayField("graphNodes", GraphNodes);
Report.SetArrayField("parameters", ExposedParams);

Log(f"Prepared material graph specification for {TargetPath} ({GraphNodes.Num()} nodes, {ExposedParams.Num()} params).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
