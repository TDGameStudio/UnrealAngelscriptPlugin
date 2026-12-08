/**
 * @version v1
 * @summary Prunes disconnected orphan material expressions unreachable from any active material output property while preserving comment boxes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * prune-disconnected-orphan-mat-exprs
 */
/**
 * @begin prune-disconnected-orphan-mat-exprs
 * @summary Performs backward reachability from all active EMaterialProperty pins and deletes unreachable non-comment expressions via DeleteMaterialExpression.
 * @topic CodeMode
 */
TArray<EMaterialProperty> RootProperties;
RootProperties.Add(EMaterialProperty::MP_BaseColor);
RootProperties.Add(EMaterialProperty::MP_Metallic);
RootProperties.Add(EMaterialProperty::MP_Specular);
RootProperties.Add(EMaterialProperty::MP_Roughness);
RootProperties.Add(EMaterialProperty::MP_Anisotropy);
RootProperties.Add(EMaterialProperty::MP_EmissiveColor);
RootProperties.Add(EMaterialProperty::MP_Opacity);
RootProperties.Add(EMaterialProperty::MP_OpacityMask);
RootProperties.Add(EMaterialProperty::MP_Normal);
RootProperties.Add(EMaterialProperty::MP_WorldPositionOffset);
RootProperties.Add(EMaterialProperty::MP_SubsurfaceColor);
RootProperties.Add(EMaterialProperty::MP_AmbientOcclusion);
RootProperties.Add(EMaterialProperty::MP_Refraction);
RootProperties.Add(EMaterialProperty::MP_PixelDepthOffset);
RootProperties.Add(EMaterialProperty::MP_MaterialAttributes);

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), Assets, true);

FJsonArray CleanedMaterials;
int32 TotalPrunedNodes = 0;
int32 AuditedMaterials = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedMaterials += 1;
	TArray<UMaterialExpression> AllExpressions = MaterialGraphAudit::GetAllMaterialExpressions(Material);
	if (AllExpressions.Num() == 0)
	{
		continue;
	}

	TSet<UMaterialExpression> Reachable;
	TArray<UMaterialExpression> WorkStack;

	for (int32 PropIdx = 0; PropIdx < RootProperties.Num(); ++PropIdx)
	{
		UMaterialExpression RootExpr = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, RootProperties[PropIdx]);
		if (RootExpr != nullptr && !Reachable.Contains(RootExpr))
		{
			Reachable.Add(RootExpr);
			WorkStack.Add(RootExpr);
		}
	}

	for (int32 ExprIdx = 0; ExprIdx < AllExpressions.Num(); ++ExprIdx)
	{
		if (Cast<UMaterialExpressionRuntimeVirtualTextureOutput>(AllExpressions[ExprIdx]) != nullptr)
		{
			if (!Reachable.Contains(AllExpressions[ExprIdx]))
			{
				Reachable.Add(AllExpressions[ExprIdx]);
				WorkStack.Add(AllExpressions[ExprIdx]);
			}
		}
	}

	int32 StackPos = 0;
	while (StackPos < WorkStack.Num())
	{
		UMaterialExpression Current = WorkStack[StackPos];
		StackPos += 1;
		TArray<UMaterialExpression> Inputs = UMaterialEditingLibrary::GetInputsForMaterialExpression(Material, Current);
		for (int32 InIdx = 0; InIdx < Inputs.Num(); ++InIdx)
		{
			if (Inputs[InIdx] != nullptr && !Reachable.Contains(Inputs[InIdx]))
			{
				Reachable.Add(Inputs[InIdx]);
				WorkStack.Add(Inputs[InIdx]);
			}
		}
	}

	TArray<UMaterialExpression> Orphans;
	for (int32 ExprIdx = 0; ExprIdx < AllExpressions.Num(); ++ExprIdx)
	{
		UMaterialExpression Candidate = AllExpressions[ExprIdx];
		if (Candidate == nullptr || Cast<UMaterialExpressionComment>(Candidate) != nullptr)
		{
			continue;
		}
		if (!Reachable.Contains(Candidate))
		{
			Orphans.Add(Candidate);
		}
	}

	if (Orphans.Num() > 0)
	{
		Material.Modify();
		for (int32 OrphIdx = 0; OrphIdx < Orphans.Num(); ++OrphIdx)
		{
			UMaterialEditingLibrary::DeleteMaterialExpression(Material, Orphans[OrphIdx]);
		}
		UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
		UMaterialEditingLibrary::RecompileMaterial(Material);
		TotalPrunedNodes += Orphans.Num();

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("prunedExpressionCount", Orphans.Num());
		Entry.SetNumberField("remainingExpressionCount", UMaterialEditingLibrary::GetNumMaterialExpressions(Material));
		CleanedMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedMaterials);
Report.SetNumberField("cleanedMaterialCount", CleanedMaterials.Num());
Report.SetNumberField("totalPrunedExpressions", TotalPrunedNodes);
Report.SetArrayField("cleanedMaterials", CleanedMaterials);

UE_LOGFMT(LogAngelscript, Log, "Pruned {} disconnected orphan expressions across {} materials.", TotalPrunedNodes, CleanedMaterials.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
