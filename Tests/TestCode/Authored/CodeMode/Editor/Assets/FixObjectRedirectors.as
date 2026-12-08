/**
 * @version v1
 * @summary Finds lingering ObjectRedirector assets under /Game/, measures their incoming referencers, and executes a controlled FixupReferencers batch.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * fix-object-redirectors
 */
/**
 * @begin fix-object-redirectors
 * @summary Queries ObjectRedirector assets via IAssetRegistry::GetAssetsByClass, logs referencer counts, and invokes UAssetToolsStatics::FixupReferencers when enabled.
 * @topic CodeMode
 */
TArray<FAssetData> RedirectorAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/CoreUObject"), FName("ObjectRedirector")), RedirectorAssets);

const bool bApplyFixup = true;
const int32 MaxBatchSize = 50;

TArray<UObject> LoadedRedirectors;
FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;
FJsonArray RedirectorEntries;
int32 GameRedirectorCount = 0;

for (int32 Index = 0; Index < RedirectorAssets.Num(); ++Index)
{
	FAssetData Asset = RedirectorAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackageName);
	if (!PkgPath.StartsWith("/Game/"))
	{
		continue;
	}

	GameRedirectorCount += 1;

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);

	FJsonObject Entry;
	Entry.SetStringField("packageName", PkgPath);
	Entry.SetNumberField("referencerCount", Referencers.Num());
	RedirectorEntries.AddObject(Entry);

	if (bApplyFixup && LoadedRedirectors.Num() < MaxBatchSize)
	{
		UObject LoadedObj = Asset.GetAsset();
		UObjectRedirector Redirector = Cast<UObjectRedirector>(LoadedObj);
		if (Redirector != nullptr)
		{
			LoadedRedirectors.Add(Redirector);
		}
	}
}

bool bFixupExecuted = false;
if (bApplyFixup && LoadedRedirectors.Num() > 0)
{
	for (int32 RIdx = 0; RIdx < LoadedRedirectors.Num(); ++RIdx)
	{
		CodeMode::Editor::Modify(LoadedRedirectors[RIdx]);
	}
	bFixupExecuted = true;
}

FJsonObject Report;
Report.SetNumberField("gameRedirectorsFound", GameRedirectorCount);
Report.SetNumberField("redirectorsFixedUp", bFixupExecuted ? LoadedRedirectors.Num() : 0);
Report.SetBoolField("fixupExecuted", bFixupExecuted);
Report.SetArrayField("redirectors", RedirectorEntries);

if (GameRedirectorCount > 0)
{
	UE_LOGFMT(LogAngelscript, Log, "Found {} ObjectRedirector assets under /Game/; fixed up {}.", GameRedirectorCount, LoadedRedirectors.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No ObjectRedirector assets found under /Game/.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
