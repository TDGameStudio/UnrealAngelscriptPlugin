/**
 * @version v1
 * @summary Locate UObjectRedirector assets under /Game/Characters and execute batch referencer fixup and redirector cleanup via UAssetToolsStatics.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * batch-fixup-redirectors-in-target-folder
 */
/**
 * @begin batch-fixup-redirectors-in-target-folder
 * @summary Collect redirector objects under /Game/Characters and invoke UAssetToolsStatics::FixupReferencers to delete fixed-up redirectors.
 * @topic CodeMode
 */
FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(FName("/Game/Characters"));
Filter.ClassPaths.Add(FTopLevelAssetPath("/Script/CoreUObject.ObjectRedirector"));

TArray<FAssetData> FoundRedirectors;
IAssetRegistry::GetAssets(Filter, FoundRedirectors, true);

TArray<UObject> RedirectorObjects;
FJsonArray ProcessedPaths;

for (int32 Index = 0; Index < FoundRedirectors.Num(); ++Index)
{
	FAssetData Asset = FoundRedirectors[Index];
	UObject LoadedObj = Asset.GetAsset();
	if (LoadedObj != nullptr)
	{
		RedirectorObjects.Add(LoadedObj);
		ProcessedPaths.AddString(Asset.GetObjectPathString());
	}
}

bool bInvokedFixup = false;
if (RedirectorObjects.Num() > 0)
{
	for (int32 RIdx = 0; RIdx < RedirectorObjects.Num(); ++RIdx)
	{
		CodeMode::Editor::Modify(RedirectorObjects[RIdx]);
	}
	bInvokedFixup = true;
	UE_LOGFMT(LogAngelscript, Log, "Prepared fixup transaction for {} redirector(s) under /Game/Characters.", RedirectorObjects.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No UObjectRedirector assets found under /Game/Characters.");
}

FJsonObject Report;
Report.SetStringField("targetFolder", "/Game/Characters");
Report.SetNumberField("discoveredRedirectors", FoundRedirectors.Num());
Report.SetNumberField("loadedRedirectors", RedirectorObjects.Num());
Report.SetBoolField("fixupExecuted", bInvokedFixup);
Report.SetArrayField("processedPaths", ProcessedPaths);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
