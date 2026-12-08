/**
 * @version v1
 * @summary Batch replaces deprecated UMaterialFunction call nodes across all project materials with an updated replacement function and recompiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * batch-replace-deprecated-mat-func-calls
 */
/**
 * @begin batch-replace-deprecated-mat-func-calls
 * @summary Finds UMaterialExpressionMaterialFunctionCall nodes referencing MF_LegacyTriplanar, swaps to MF_TriplanarV2, and recompiles affected materials.
 * @topic CodeMode
 */
FString DeprecatedFuncPath = "/Game/MaterialFunctions/MF_LegacyTriplanar";
FString ReplacementFuncPath = "/Game/MaterialFunctions/MF_TriplanarV2";

UMaterialFunction DeprecatedFunc = Cast<UMaterialFunction>(UEditorAssetSubsystem::Get().LoadAsset(DeprecatedFuncPath));
UMaterialFunction ReplacementFunc = Cast<UMaterialFunction>(UEditorAssetSubsystem::Get().LoadAsset(ReplacementFuncPath));

if (DeprecatedFunc == nullptr || ReplacementFunc == nullptr)
{
	UE_LOGFMT(LogAngelscript, Warning, "Missing required material function asset: deprecated={}, replacement={}.", DeprecatedFuncPath, ReplacementFuncPath);
	FJsonObject FailReport;
	FailReport.SetBoolField("ready", false);
	FailReport.SetBoolField("deprecatedLoaded", DeprecatedFunc != nullptr);
	FailReport.SetBoolField("replacementLoaded", ReplacementFunc != nullptr);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	TArray<FAssetData> Materials;
	IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

	FJsonArray MigratedEntries;
	int32 TotalSwappedCalls = 0;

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

		TArray<UMaterialExpression> Expressions = MaterialGraphAudit::GetAllMaterialExpressions(Material);
		int32 SwappedInMaterial = 0;

		for (int32 ExprIdx = 0; ExprIdx < Expressions.Num(); ++ExprIdx)
		{
			UMaterialExpressionMaterialFunctionCall FuncCall = Cast<UMaterialExpressionMaterialFunctionCall>(Expressions[ExprIdx]);
			if (FuncCall == nullptr || FuncCall.MaterialFunction != DeprecatedFunc)
			{
				continue;
			}

			if (SwappedInMaterial == 0)
			{
				Material.Modify();
			}

			FuncCall.Modify();
			FuncCall.SetMaterialFunction(ReplacementFunc);
			SwappedInMaterial += 1;
		}

		if (SwappedInMaterial > 0)
		{
			UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
			UMaterialEditingLibrary::RecompileMaterial(Material);
			TotalSwappedCalls += SwappedInMaterial;

			FJsonObject Entry;
			Entry.SetStringField("materialPath", Material.GetPathName());
			Entry.SetNumberField("replacedCallCount", SwappedInMaterial);
			MigratedEntries.AddObject(Entry);
		}
	}

	FJsonObject Report;
	Report.SetBoolField("ready", true);
	Report.SetStringField("deprecatedFunction", DeprecatedFunc.GetPathName());
	Report.SetStringField("replacementFunction", ReplacementFunc.GetPathName());
	Report.SetNumberField("migratedMaterialCount", MigratedEntries.Num());
	Report.SetNumberField("totalReplacedCalls", TotalSwappedCalls);
	Report.SetArrayField("migratedMaterials", MigratedEntries);

	UE_LOGFMT(LogAngelscript, Log, "Replaced {} deprecated material function calls across {} materials.", TotalSwappedCalls, MigratedEntries.Num());
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
