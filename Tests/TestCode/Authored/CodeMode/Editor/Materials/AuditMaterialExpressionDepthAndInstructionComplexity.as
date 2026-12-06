/**
 * @version v1
 * @summary Measures per-property DAG depth, reachable expression count, and expensive node counts across project materials to flag overly complex graphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * audit-material-expression-depth-and-instruction-complexity
 */
/**
 * @begin audit-material-expression-depth-and-instruction-complexity
 * @summary Traverses backward from core PBR outputs to measure graph depth and expensive SceneTexture, Noise, and Custom node budgets.
 * @topic CodeMode
 */
int32 MaxAllowedDepth = 16;
int32 MaxExpensiveNodes = 4;

TArray<EMaterialProperty> TrackedProps;
TrackedProps.Add(EMaterialProperty::MP_BaseColor);
TrackedProps.Add(EMaterialProperty::MP_Roughness);
TrackedProps.Add(EMaterialProperty::MP_Normal);
TrackedProps.Add(EMaterialProperty::MP_EmissiveColor);
TrackedProps.Add(EMaterialProperty::MP_WorldPositionOffset);

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray ComplexMaterials;
int32 AuditedCount = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	TArray<UMaterialExpression> QueueNodes;
	TArray<int32> QueueDepths;
	TSet<UMaterialExpression> Visited;

	for (int32 PropIdx = 0; PropIdx < TrackedProps.Num(); ++PropIdx)
	{
		UMaterialExpression Root = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, TrackedProps[PropIdx]);
		if (Root != nullptr && !Visited.Contains(Root))
		{
			Visited.Add(Root);
			QueueNodes.Add(Root);
			QueueDepths.Add(1);
		}
	}

	int32 MaxDepth = 0;
	int32 ExpensiveCount = 0;
	int32 FunctionCallCount = 0;
	int32 Cursor = 0;

	while (Cursor < QueueNodes.Num())
	{
		UMaterialExpression Current = QueueNodes[Cursor];
		int32 Depth = QueueDepths[Cursor];
		Cursor += 1;

		if (Depth > MaxDepth)
		{
			MaxDepth = Depth;
		}

		if (Cast<UMaterialExpressionSceneTexture>(Current) != nullptr ||
			Cast<UMaterialExpressionNoise>(Current) != nullptr ||
			Cast<UMaterialExpressionCustom>(Current) != nullptr)
		{
			ExpensiveCount += 1;
		}
		if (Cast<UMaterialExpressionMaterialFunctionCall>(Current) != nullptr)
		{
			FunctionCallCount += 1;
		}

		TArray<UMaterialExpression> Inputs = UMaterialEditingLibrary::GetInputsForMaterialExpression(Material, Current);
		for (int32 InIdx = 0; InIdx < Inputs.Num(); ++InIdx)
		{
			if (Inputs[InIdx] != nullptr && !Visited.Contains(Inputs[InIdx]))
			{
				Visited.Add(Inputs[InIdx]);
				QueueNodes.Add(Inputs[InIdx]);
				QueueDepths.Add(Depth + 1);
			}
		}
	}

	if (MaxDepth > MaxAllowedDepth || ExpensiveCount > MaxExpensiveNodes)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("maxDagDepth", MaxDepth);
		Entry.SetNumberField("reachableNodes", Visited.Num());
		Entry.SetNumberField("expensiveNodes", ExpensiveCount);
		Entry.SetNumberField("functionCallNodes", FunctionCallCount);
		ComplexMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedCount);
Report.SetNumberField("maxAllowedDepth", MaxAllowedDepth);
Report.SetNumberField("maxExpensiveNodes", MaxExpensiveNodes);
Report.SetNumberField("flaggedComplexMaterials", ComplexMaterials.Num());
Report.SetArrayField("flagged", ComplexMaterials);

if (ComplexMaterials.Num() > 0)
{
	Warning(f"Flagged {ComplexMaterials.Num()} materials exceeding depth/complexity budgets out of {AuditedCount} audited.");
}
else
{
	Log(f"All {AuditedCount} audited materials stayed within depth <= {MaxAllowedDepth} and expensive nodes <= {MaxExpensiveNodes}.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
