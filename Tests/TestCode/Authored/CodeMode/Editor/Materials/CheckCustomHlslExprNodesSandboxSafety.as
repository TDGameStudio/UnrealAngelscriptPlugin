/**
 * @version v1
 * @summary Audits UMaterialExpressionCustom HLSL nodes across project materials for unsafe includes, unbounded loops, and opaque clip calls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * check-custom-hlsl-expr-nodes-sandbox-safety
 */
/**
 * @begin check-custom-hlsl-expr-nodes-sandbox-safety
 * @summary Inspects UMaterialExpressionCustom Code and IncludeFilePaths via Clang-bound internals to flag HLSL sandbox and shader-perf hazards.
 * @topic CodeMode
 */
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray Violations;
int32 AuditedMaterials = 0;
int32 TotalCustomNodes = 0;

for (int32 MatIdx = 0; MatIdx < Materials.Num(); ++MatIdx)
{
	FString PkgStr = FString::Format("{}", Materials[MatIdx].PackageName);
	if (!PkgStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterial Material = Cast<UMaterial>(Materials[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedMaterials += 1;
	TArray<UMaterialExpression> Expressions = MaterialGraphAudit::GetAllMaterialExpressions(Material);

	for (int32 ExprIdx = 0; ExprIdx < Expressions.Num(); ++ExprIdx)
	{
		UMaterialExpressionCustom CustomNode = Cast<UMaterialExpressionCustom>(Expressions[ExprIdx]);
		if (CustomNode == nullptr)
		{
			continue;
		}

		TotalCustomNodes += 1;
		FString HlslCode = CustomNode.Code;
		FJsonArray Flags;

		if (HlslCode.Contains("while(") || HlslCode.Contains("while ("))
		{
			Flags.AddString("UnboundedWhileLoop");
		}
		if (HlslCode.Contains("#include"))
		{
			Flags.AddString("InlinePreprocessorInclude");
		}
		if (Material.BlendMode == EBlendMode::BLEND_Opaque && (HlslCode.Contains("clip(") || HlslCode.Contains("discard")))
		{
			Flags.AddString("DiscardInOpaqueMaterial");
		}
		if (HlslCode.Contains("ddx(") || HlslCode.Contains("ddy("))
		{
			Flags.AddString("ExplicitScreenDerivatives");
		}
		for (int32 IncIdx = 0; IncIdx < CustomNode.IncludeFilePaths.Num(); ++IncIdx)
		{
			FString IncPath = CustomNode.IncludeFilePaths[IncIdx];
			if (!IncPath.StartsWith("/Project/Shaders/"))
			{
				Flags.AddString(FString::Format("UnapprovedIncludePath:{}", IncPath));
			}
		}

		if (Flags.Num() > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("materialPath", Material.GetPathName());
			Entry.SetStringField("nodeDescription", CustomNode.Description);
			Entry.SetNumberField("codeLength", HlslCode.Len());
			Entry.SetNumberField("inputCount", CustomNode.Inputs.Num());
			Entry.SetArrayField("flags", Flags);
			Violations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedMaterials);
Report.SetNumberField("totalCustomHlslNodes", TotalCustomNodes);
Report.SetNumberField("flaggedCustomNodes", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} Custom HLSL nodes out of {} inspected across {} materials.", Violations.Num(), TotalCustomNodes, AuditedMaterials);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Custom HLSL nodes across {} materials passed sandbox checks.", TotalCustomNodes, AuditedMaterials);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
