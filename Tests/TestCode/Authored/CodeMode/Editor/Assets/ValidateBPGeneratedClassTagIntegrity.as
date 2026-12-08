/**
 * @version v1
 * @summary Verify that every Blueprint asset under /Game exposes a valid GeneratedClass AssetRegistry tag via IAssetRegistry::GetGeneratedClassName.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * validate-bp-generated-class-tag-integrity
 */
/**
 * @begin validate-bp-generated-class-tag-integrity
 * @summary Iterate all UBlueprint assets under /Game and detect broken or stale Blueprints lacking a valid GeneratedClass tag.
 * @topic CodeMode
 */
FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(FName("/Game"));
Filter.ClassPaths.Add(FTopLevelAssetPath("/Script/Engine.Blueprint"));

TArray<FAssetData> Blueprints;
IAssetRegistry::GetAssets(Filter, Blueprints, true);

FJsonArray MissingTagAssets;
int32 ValidTagCount = 0;

for (int32 Index = 0; Index < Blueprints.Num(); ++Index)
{
	FAssetData Asset = Blueprints[Index];
	FTopLevelAssetPath GeneratedClassPath;
	bool bHasGeneratedClass = IAssetRegistry::GetGeneratedClassName(Asset, GeneratedClassPath);

	if (bHasGeneratedClass && GeneratedClassPath.IsValid())
	{
		ValidTagCount += 1;
	}
	else
	{
		MissingTagAssets.AddString(Asset.GetObjectPathString());
		UE_LOGFMT(LogAngelscript, Warning, "Blueprint missing valid GeneratedClass registry tag: {}", Asset.GetObjectPathString());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprints", Blueprints.Num());
Report.SetNumberField("validGeneratedClassCount", ValidTagCount);
Report.SetNumberField("missingTagCount", MissingTagAssets.Num());
Report.SetArrayField("missingTagAssets", MissingTagAssets);

UE_LOGFMT(LogAngelscript, Log, "Blueprint GeneratedClass tag integrity check: {}/{} valid.", ValidTagCount, Blueprints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
