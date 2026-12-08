/**
 * @version v1
 * @summary Normalizes material parameter Group names and SortPriority values across master materials using deterministic naming conventions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * normalize-mat-param-groups-and-sort-priorities
 */
/**
 * @begin normalize-mat-param-groups-and-sort-priorities
 * @summary Scans UMaterialExpressionParameter and TextureSampleParameter2D nodes in master materials and standardizes Group and SortPriority fields.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Master"), Assets, true);

FJsonArray UpdatedMaterials;
int32 TotalParamsNormalized = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	TArray<UMaterialExpression> Expressions = MaterialGraphAudit::GetAllMaterialExpressions(Material);
	int32 NormalizedInMat = 0;

	for (int32 ExprIdx = 0; ExprIdx < Expressions.Num(); ++ExprIdx)
	{
		UMaterialExpressionParameter ParamNode = Cast<UMaterialExpressionParameter>(Expressions[ExprIdx]);
		if (ParamNode == nullptr)
		{
			continue;
		}

		FString ParamStr = FString::Format("{}", ParamNode.ParameterName);
		FName TargetGroup = FName("05_Advanced");
		int32 TargetPriority = 50;

		if (ParamStr.Contains("BaseColor") || ParamStr.Contains("Albedo") || ParamStr.Contains("Tint"))
		{
			TargetGroup = FName("01_BaseColor");
			TargetPriority = 10;
		}
		else if (ParamStr.Contains("Roughness") || ParamStr.Contains("Metallic") || ParamStr.Contains("Specular") || ParamStr.Contains("ORM"))
		{
			TargetGroup = FName("02_Surface");
			TargetPriority = 20;
		}
		else if (ParamStr.Contains("Normal") || ParamStr.Contains("Bump"))
		{
			TargetGroup = FName("03_Normal");
			TargetPriority = 30;
		}
		else if (ParamStr.Contains("Emissive") || ParamStr.Contains("Glow") || ParamStr.Contains("Pulse"))
		{
			TargetGroup = FName("04_Emissive");
			TargetPriority = 40;
		}

		if (ParamNode.Group != TargetGroup || ParamNode.SortPriority != TargetPriority)
		{
			if (NormalizedInMat == 0)
			{
				Material.Modify();
			}
			ParamNode.Modify();
			ParamNode.Group = TargetGroup;
			ParamNode.SortPriority = TargetPriority;
			NormalizedInMat += 1;
		}
	}

	if (NormalizedInMat > 0)
	{
		TotalParamsNormalized += NormalizedInMat;
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("normalizedParameterCount", NormalizedInMat);
		UpdatedMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("updatedMaterialCount", UpdatedMaterials.Num());
Report.SetNumberField("totalParametersNormalized", TotalParamsNormalized);
Report.SetArrayField("materials", UpdatedMaterials);

UE_LOGFMT(LogAngelscript, Log, "Normalized Group and SortPriority on {} parameters across {} master materials.", TotalParamsNormalized, UpdatedMaterials.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
