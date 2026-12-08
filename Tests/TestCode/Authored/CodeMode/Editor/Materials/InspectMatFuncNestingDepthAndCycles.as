/**
 * @version v1
 * @summary Audits UMaterialFunction assets across the project to measure nested MaterialFunctionCall depth and detect excessive call-chain nesting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * inspect-mat-func-nesting-depth-and-cycles
 */
/**
 * @begin inspect-mat-func-nesting-depth-and-cycles
 * @summary Iteratively traverses nested UMaterialExpressionMaterialFunctionCall graphs in /Game MaterialFunctions and flags nesting deeper than 4 levels.
 * @topic CodeMode
 */
int32 MaxSafeNestingDepth = 4;
TArray<FAssetData> FuncAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("MaterialFunction")), FuncAssets);

FJsonArray DeepFunctions;
int32 AuditedFunctions = 0;
int32 PeakDepthOverall = 0;

for (int32 FuncIdx = 0; FuncIdx < FuncAssets.Num(); ++FuncIdx)
{
	FString PkgStr = FString::Format("{}", FuncAssets[FuncIdx].PackageName);
	if (!PkgStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterialFunction RootFunc = Cast<UMaterialFunction>(FuncAssets[FuncIdx].GetAsset());
	if (RootFunc == nullptr)
	{
		continue;
	}

	AuditedFunctions += 1;
	TArray<UMaterialFunction> QueueFuncs;
	TArray<int32> QueueDepths;
	TSet<UMaterialFunction> Visited;
	QueueFuncs.Add(RootFunc);
	QueueDepths.Add(0);
	Visited.Add(RootFunc);

	int32 MaxDepth = 0;
	int32 TotalNestedCalls = 0;
	int32 Cursor = 0;

	while (Cursor < QueueFuncs.Num())
	{
		UMaterialFunction CurrentFunc = QueueFuncs[Cursor];
		int32 CurrentDepth = QueueDepths[Cursor];
		Cursor += 1;

		if (CurrentDepth > MaxDepth)
		{
			MaxDepth = CurrentDepth;
		}

		TArray<UMaterialExpression> Expressions = MaterialGraphAudit::GetAllFunctionExpressions(CurrentFunc);
		for (int32 ExprIdx = 0; ExprIdx < Expressions.Num(); ++ExprIdx)
		{
			UMaterialExpressionMaterialFunctionCall CallNode = Cast<UMaterialExpressionMaterialFunctionCall>(Expressions[ExprIdx]);
			if (CallNode == nullptr)
			{
				continue;
			}

			UMaterialFunction Callee = Cast<UMaterialFunction>(CallNode.MaterialFunction);
			if (Callee == nullptr)
			{
				continue;
			}

			TotalNestedCalls += 1;
			if (!Visited.Contains(Callee) && CurrentDepth < 16)
			{
				Visited.Add(Callee);
				QueueFuncs.Add(Callee);
				QueueDepths.Add(CurrentDepth + 1);
			}
		}
	}

	if (MaxDepth > PeakDepthOverall)
	{
		PeakDepthOverall = MaxDepth;
	}

	if (MaxDepth > MaxSafeNestingDepth)
	{
		FJsonObject Entry;
		Entry.SetStringField("functionPath", RootFunc.GetPathName());
		Entry.SetNumberField("maxNestingDepth", MaxDepth);
		Entry.SetNumberField("uniqueCalleeCount", Visited.Num() - 1);
		Entry.SetNumberField("totalNestedCallNodes", TotalNestedCalls);
		DeepFunctions.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedFunctions", AuditedFunctions);
Report.SetNumberField("maxSafeNestingDepth", MaxSafeNestingDepth);
Report.SetNumberField("peakNestingDepthObserved", PeakDepthOverall);
Report.SetNumberField("overDepthFunctionCount", DeepFunctions.Num());
Report.SetArrayField("overDepthFunctions", DeepFunctions);

if (DeepFunctions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} MaterialFunctions exceeding nesting depth {} (peak: {}).", DeepFunctions.Num(), MaxSafeNestingDepth, PeakDepthOverall);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} MaterialFunctions are within nesting depth {}.", AuditedFunctions, MaxSafeNestingDepth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
