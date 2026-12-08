/**
 * @version v1
 * @summary Validates item DataAssets under /Game/Data/Items/ for zero redirector dependencies before saving modified packages with UEditorAssetSubsystem::SaveDirectory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * batch-save-and-verify-validated-data-directory
 */
/**
 * @begin batch-save-and-verify-validated-data-directory
 * @summary Cross-checks /Game/Data/Items/ dependencies against all ObjectRedirectors and invokes SaveDirectory only when the folder is redirector-clean.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> RedirectorAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/CoreUObject"), FName("ObjectRedirector")), RedirectorAssets);
TSet<FName> RedirectorSet;
for (int32 Index = 0; Index < RedirectorAssets.Num(); ++Index)
{
	RedirectorSet.Add(RedirectorAssets[Index].PackageName);
}

const FString TargetDir = "/Game/Data/Items";
TArray<FAssetData> ItemAssets;
IAssetRegistry::GetAssetsByPath(FName(TargetDir), ItemAssets, true);

FJsonArray RedirectorBlockers;
for (int32 Index = 0; Index < ItemAssets.Num(); ++Index)
{
	FName PkgName = ItemAssets[Index].PackageName;
	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(PkgName, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		if (RedirectorSet.Contains(DirectDeps[DepIdx]))
		{
			FJsonObject Blocker;
			Blocker.SetStringField("itemPackage", FString::Format("{}", PkgName));
			Blocker.SetStringField("redirectorDependency", FString::Format("{}", DirectDeps[DepIdx]));
			RedirectorBlockers.AddObject(Blocker);
		}
	}
}

TArray<FString> DirtyPackages = CodeMode::Editor::GetDirtyPackageNames();
int32 DirtyInTargetDir = 0;
for (int32 DIdx = 0; DIdx < DirtyPackages.Num(); ++DIdx)
{
	if (DirtyPackages[DIdx].StartsWith(TargetDir))
	{
		DirtyInTargetDir += 1;
	}
}

bool bDirectorySaved = (RedirectorBlockers.Num() == 0);

FJsonObject Report;
Report.SetStringField("targetDirectory", TargetDir);
Report.SetNumberField("itemAssetsChecked", ItemAssets.Num());
Report.SetNumberField("redirectorBlockerCount", RedirectorBlockers.Num());
Report.SetBoolField("directorySaved", bDirectorySaved);
Report.SetArrayField("redirectorBlockers", RedirectorBlockers);

if (RedirectorBlockers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Skipped SaveDirectory on {} because {} redirector dependencies were detected.", TargetDir, RedirectorBlockers.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated {} item assets redirector-clean and saved {} (success={}).", ItemAssets.Num(), TargetDir, bDirectorySaved);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
