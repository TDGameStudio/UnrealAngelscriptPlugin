/**
 * @version v1
 * @summary Audits server-side gameplay assets under /Game/Gameplay/Server/ to prevent hard dependencies on client-only Audio and Niagara VFX assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-ded-server-excluded-audio-and-vfx-refs
 */
/**
 * @begin check-ded-server-excluded-audio-and-vfx-refs
 * @summary Resolves direct dependencies of /Game/Gameplay/Server/ packages and flags links to SoundWave, SoundCue, MetaSoundSource, or NiagaraSystem assets.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> AllAssets;
IAssetRegistry::GetAllAssets(AllAssets);

TSet<FString> ClientOnlyClasses;
ClientOnlyClasses.Add("SoundWave");
ClientOnlyClasses.Add("SoundCue");
ClientOnlyClasses.Add("MetaSoundSource");
ClientOnlyClasses.Add("NiagaraSystem");
ClientOnlyClasses.Add("ParticleSystem");

TMap<FName, FString> ClientMediaPackages;
for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FString ClassPathStr = AllAssets[Index].AssetClassPath.ToString();
	int32 DotIdx = ClassPathStr.Find(".", ESearchCase::IgnoreCase, ESearchDir::FromEnd);
	FString ClassName = ClassPathStr;
	if (DotIdx >= 0) { ClassName = ClassPathStr.Mid(DotIdx + 1); }
	if (ClientOnlyClasses.Contains(ClassName))
	{
		ClientMediaPackages.Add(AllAssets[Index].PackageName, ClassName);
	}
}

TArray<FAssetData> ServerAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay/Server"), ServerAssets, true);

FJsonArray ServerMediaViolations;
TSet<FName> CheckedServerPkgs;

for (int32 Index = 0; Index < ServerAssets.Num(); ++Index)
{
	FName ServerPkg = ServerAssets[Index].PackageName;
	if (CheckedServerPkgs.Contains(ServerPkg))
	{
		continue;
	}
	CheckedServerPkgs.Add(ServerPkg);

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(ServerPkg, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString MediaClass;
		if (ClientMediaPackages.Find(DirectDeps[DepIdx], MediaClass))
		{
			FJsonObject Violation;
			Violation.SetStringField("serverPackage", FString::Format("{}", ServerPkg));
			Violation.SetStringField("clientMediaPackage", FString::Format("{}", DirectDeps[DepIdx]));
			Violation.SetStringField("clientMediaClass", MediaClass);
			ServerMediaViolations.AddObject(Violation);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("serverPackagesAudited", CheckedServerPkgs.Num());
Report.SetNumberField("clientMediaViolationCount", ServerMediaViolations.Num());
Report.SetArrayField("violations", ServerMediaViolations);

if (ServerMediaViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Dedicated server cook audit flagged {} hard references to client-only Audio/VFX assets.", ServerMediaViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} server-side packages are clean of client-only Audio and VFX hard dependencies.", CheckedServerPkgs.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
