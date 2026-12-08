/**
 * @version v1
 * @summary Audits production content packages under /Game/ to catch illegal dependencies pointing into /Game/Developers/ or /Game/Sandbox/.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-content-to-developer-leak
 */
/**
 * @begin check-content-to-developer-leak
 * @summary Scans shipping /Game/ assets via IAssetRegistry::GetDependencies and flags any package referencing developer or sandbox folders.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> AllGameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllGameAssets, true);

TSet<FName> CheckedPackages;
FJsonArray Violations;
int32 ProductionPackages = 0;

for (int32 Index = 0; Index < AllGameAssets.Num(); ++Index)
{
	FName PkgName = AllGameAssets[Index].PackageName;
	if (CheckedPackages.Contains(PkgName))
	{
		continue;
	}
	CheckedPackages.Add(PkgName);

	FString PkgPath = FString::Format("{}", PkgName);
	if (PkgPath.StartsWith("/Game/Developers/") || PkgPath.StartsWith("/Game/Sandbox/"))
	{
		continue;
	}

	ProductionPackages += 1;

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(PkgName, DepOptions, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepPath = FString::Format("{}", Deps[DepIdx]);
		bool bIsDevLeak = DepPath.StartsWith("/Game/Developers/");
		bool bIsSandboxLeak = DepPath.StartsWith("/Game/Sandbox/");
		if (bIsDevLeak || bIsSandboxLeak)
		{
			FJsonObject Leak;
			Leak.SetStringField("productionPackage", PkgPath);
			Leak.SetStringField("leakedTarget", DepPath);
			Leak.SetStringField("leakZone", bIsDevLeak ? "Developers" : "Sandbox");
			Violations.AddObject(Leak);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("productionPackagesScanned", ProductionPackages);
Report.SetNumberField("leakCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} production-to-developer/sandbox dependency leaks.", Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} production packages have zero leaks into Developers or Sandbox.", ProductionPackages);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
