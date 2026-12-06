/**
 * @version v1
 * @summary Traverses backward from MP_BaseColor across project materials to build an upstream expression histogram, depth metric, and sampler count.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * trace-upstream-graph-from-base-color-output
 */
/**
 * @begin trace-upstream-graph-from-base-color-output
 * @summary Walks upstream material expressions from MP_BaseColor using GetMaterialPropertyInputNode and GetInputsForMaterialExpression.
 * @topic CodeMode
 */
TArray<FAssetData> Materials;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Materials, true);

FJsonArray MaterialReports;
TMap<FString, int32> GlobalClassHistogram;
int32 AuditedMaterials = 0;

for (int32 MatIdx = 0; MatIdx < Materials.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Materials[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedMaterials += 1;
	UMaterialExpression RootExpr = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_BaseColor);
	if (RootExpr == nullptr)
	{
		continue;
	}

	TArray<UMaterialExpression> QueueNodes;
	TArray<int32> QueueDepths;
	TSet<UMaterialExpression> Visited;
	QueueNodes.Add(RootExpr);
	QueueDepths.Add(1);
	Visited.Add(RootExpr);

	int32 MaxDepth = 1;
	int32 TextureSampleCount = 0;
	int32 Cursor = 0;

	while (Cursor < QueueNodes.Num())
	{
		UMaterialExpression Current = QueueNodes[Cursor];
		int32 CurrentDepth = QueueDepths[Cursor];
		Cursor += 1;

		if (CurrentDepth > MaxDepth)
		{
			MaxDepth = CurrentDepth;
		}

		FString ClassName = Current.GetClass().GetName();
		if (GlobalClassHistogram.Contains(ClassName))
		{
			GlobalClassHistogram[ClassName] = GlobalClassHistogram[ClassName] + 1;
		}
		else
		{
			GlobalClassHistogram.Add(ClassName, 1);
		}

		if (Cast<UMaterialExpressionTextureSample>(Current) != nullptr)
		{
			TextureSampleCount += 1;
		}

		TArray<UMaterialExpression> UpstreamInputs = UMaterialEditingLibrary::GetInputsForMaterialExpression(Material, Current);
		for (int32 InIdx = 0; InIdx < UpstreamInputs.Num(); ++InIdx)
		{
			UMaterialExpression NextNode = UpstreamInputs[InIdx];
			if (NextNode != nullptr && !Visited.Contains(NextNode))
			{
				Visited.Add(NextNode);
				QueueNodes.Add(NextNode);
				QueueDepths.Add(CurrentDepth + 1);
			}
		}
	}

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("rootExpressionClass", RootExpr.GetClass().GetName());
	Entry.SetNumberField("upstreamNodeCount", Visited.Num());
	Entry.SetNumberField("maxGraphDepth", MaxDepth);
	Entry.SetNumberField("textureSampleCount", TextureSampleCount);
	MaterialReports.AddObject(Entry);
}

FJsonObject HistogramJson;
for (auto Key, auto Value : GlobalClassHistogram)
{
	HistogramJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedMaterials);
Report.SetNumberField("materialsWithBaseColorGraph", MaterialReports.Num());
Report.SetObjectField("upstreamClassHistogram", HistogramJson);
Report.SetArrayField("materials", MaterialReports);

Log(f"Traced MP_BaseColor upstream graphs for {MaterialReports.Num()} materials out of {AuditedMaterials} audited.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
