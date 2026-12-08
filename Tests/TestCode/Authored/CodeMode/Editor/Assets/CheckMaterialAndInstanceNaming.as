/**
 * @version v1
 * @summary Enforce M_, MI_, MF_, and MPC_ naming prefixes across Material, MaterialInstanceConstant, MaterialFunction, and MaterialParameterCollection assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-material-and-instance-naming
 */
/**
 * @begin check-material-and-instance-naming
 * @summary Query material-family assets under /Game and verify each class uses its corresponding M_, MI_, MF_, or MPC_ prefix.
 * @topic CodeMode
 */
FTopLevelAssetPath MasterPath("/Script/Engine.Material");
FTopLevelAssetPath InstancePath("/Script/Engine.MaterialInstanceConstant");
FTopLevelAssetPath FunctionPath("/Script/Engine.MaterialFunction");
FTopLevelAssetPath ParamCollectionPath("/Script/Engine.MaterialParameterCollection");

FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(FName("/Game"));
Filter.ClassPaths.Add(MasterPath);
Filter.ClassPaths.Add(InstancePath);
Filter.ClassPaths.Add(FunctionPath);
Filter.ClassPaths.Add(ParamCollectionPath);

TArray<FAssetData> Assets;
IAssetRegistry::GetAssets(Filter, Assets, true);

FJsonArray Violations;
int32 CompliantCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	FString Name = FString::Format("{}", Asset.AssetName);
	FString ExpectedPrefix = "M_";

	if (Asset.AssetClassPath == InstancePath)
	{
		ExpectedPrefix = "MI_";
	}
	else if (Asset.AssetClassPath == FunctionPath)
	{
		ExpectedPrefix = "MF_";
	}
	else if (Asset.AssetClassPath == ParamCollectionPath)
	{
		ExpectedPrefix = "MPC_";
	}

	if (Name.StartsWith(ExpectedPrefix))
	{
		CompliantCount += 1;
	}
	else
	{
		FJsonObject Violation;
		Violation.SetStringField("path", Asset.GetObjectPathString());
		Violation.SetStringField("expectedPrefix", ExpectedPrefix);
		Violation.SetStringField("actualName", Name);
		Violations.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMaterialAssets", Assets.Num());
Report.SetNumberField("compliantCount", CompliantCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} material-family naming prefix violations.", Violations.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Material naming audit complete: {} compliant, {} non-compliant.", CompliantCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
