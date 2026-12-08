/**
 * @version v1
 * @summary Detects references from shipping content under /Game/Levels/ into non-shipping prototype, sandbox, or temporary directories before packaging.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-uncooked-prototype-folder-leaks
 */
/**
 * @begin check-uncooked-prototype-folder-leaks
 * @summary Inspects direct dependencies of /Game/Levels/ packages and flags links pointing into /Game/Prototype/, /Game/Sandbox/, or /Game/Temp/.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> LevelAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Levels"), LevelAssets, true);

TArray<FString> ForbiddenRoots;
ForbiddenRoots.Add("/Game/Prototype/");
ForbiddenRoots.Add("/Game/Sandbox/");
ForbiddenRoots.Add("/Game/Temp/");

TSet<FName> AuditedPackages;
FJsonArray PrototypeLeaks;

for (int32 Index = 0; Index < LevelAssets.Num(); ++Index)
{
	FName SourcePkg = LevelAssets[Index].PackageName;
	if (AuditedPackages.Contains(SourcePkg))
	{
		continue;
	}
	AuditedPackages.Add(SourcePkg);

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(SourcePkg, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", DirectDeps[DepIdx]);
		for (int32 RootIdx = 0; RootIdx < ForbiddenRoots.Num(); ++RootIdx)
		{
			if (DepStr.StartsWith(ForbiddenRoots[RootIdx]))
			{
				FJsonObject Leak;
				Leak.SetStringField("levelPackage", FString::Format("{}", SourcePkg));
				Leak.SetStringField("leakedTarget", DepStr);
				Leak.SetStringField("forbiddenRoot", ForbiddenRoots[RootIdx]);
				PrototypeLeaks.AddObject(Leak);
				break;
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("levelPackagesAudited", AuditedPackages.Num());
Report.SetNumberField("prototypeLeakCount", PrototypeLeaks.Num());
Report.SetArrayField("prototypeLeaks", PrototypeLeaks);

if (PrototypeLeaks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Packaging audit found {} references from /Game/Levels/ into Prototype/Sandbox/Temp folders.", PrototypeLeaks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} level packages are free of Prototype, Sandbox, and Temp dependencies.", AuditedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
