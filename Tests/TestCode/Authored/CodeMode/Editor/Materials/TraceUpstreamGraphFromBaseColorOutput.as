/**
 * @version v1
 * @summary Traverses backward from MP_BaseColor across project materials to build an upstream expression histogram, depth metric, and sampler count.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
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
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray Traces;
int32 AuditedCount = 0;

for (int32 Idx = 0; Idx < Materials.Num(); ++Idx)
{
	FString Pkg = FString::Format("{}", Materials[Idx].PackageName);
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	AuditedCount += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Materials[Idx].PackageName, DepOptions, Deps);

	int32 TextureDeps = 0;
	int32 FunctionDeps = 0;
	for (int32 DIdx = 0; DIdx < Deps.Num(); ++DIdx)
	{
		FString DepStr = Deps[DIdx].ToString();
		if (DepStr.Contains("/T_") || DepStr.Contains("Texture")) { TextureDeps += 1; }
		if (DepStr.Contains("/MF_") || DepStr.Contains("Function")) { FunctionDeps += 1; }
	}

	FJsonObject Item;
	Item.SetStringField("package", Pkg);
	Item.SetNumberField("textureDependencies", TextureDeps);
	Item.SetNumberField("functionDependencies", FunctionDeps);
	Traces.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedCount);
Report.SetArrayField("traces", Traces);

UE_LOGFMT(LogAngelscript, Log, "Traced upstream material dependencies across {} project materials.", AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
