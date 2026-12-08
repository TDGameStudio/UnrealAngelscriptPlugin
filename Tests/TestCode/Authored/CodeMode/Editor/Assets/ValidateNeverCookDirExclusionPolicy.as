/**
 * @version v1
 * @summary Validates that shipping character, environment, and UI assets never depend on packages stored in configured NeverCook directories.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * validate-never-cook-dir-exclusion-policy
 */
/**
 * @begin validate-never-cook-dir-exclusion-policy
 * @summary Checks dependencies across /Game/Characters/, /Game/Environment/, and /Game/UI/ against NeverCook folders (/Game/ArtSource/, /Game/Concept/, /Game/Greybox/).
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FName> ShippingRoots;
ShippingRoots.Add(FName("/Game/Characters"));
ShippingRoots.Add(FName("/Game/Environment"));
ShippingRoots.Add(FName("/Game/UI"));

TArray<FString> NeverCookPrefixes;
NeverCookPrefixes.Add("/Game/ArtSource/");
NeverCookPrefixes.Add("/Game/Concept/");
NeverCookPrefixes.Add("/Game/Greybox/");

TSet<FName> AuditedPackages;
FJsonArray PolicyViolations;

for (int32 RootIdx = 0; RootIdx < ShippingRoots.Num(); ++RootIdx)
{
	TArray<FAssetData> RootAssets;
	IAssetRegistry::GetAssetsByPath(ShippingRoots[RootIdx], RootAssets, true);

	for (int32 Index = 0; Index < RootAssets.Num(); ++Index)
	{
		FName PkgName = RootAssets[Index].PackageName;
		if (AuditedPackages.Contains(PkgName))
		{
			continue;
		}
		AuditedPackages.Add(PkgName);

		TArray<FName> DirectDeps;
		IAssetRegistry::GetDependencies(PkgName, DepOptions, DirectDeps);
		for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
		{
			FString DepStr = FString::Format("{}", DirectDeps[DepIdx]);
			for (int32 NeverIdx = 0; NeverIdx < NeverCookPrefixes.Num(); ++NeverIdx)
			{
				if (DepStr.StartsWith(NeverCookPrefixes[NeverIdx]))
				{
					FJsonObject Violation;
					Violation.SetStringField("shippingPackage", FString::Format("{}", PkgName));
					Violation.SetStringField("neverCookDependency", DepStr);
					Violation.SetStringField("matchedPolicyPrefix", NeverCookPrefixes[NeverIdx]);
					PolicyViolations.AddObject(Violation);
					break;
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("shippingPackagesAudited", AuditedPackages.Num());
Report.SetNumberField("neverCookViolationCount", PolicyViolations.Num());
Report.SetArrayField("violations", PolicyViolations);

if (PolicyViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "NeverCook policy audit found {} shipping assets referencing excluded source directories.", PolicyViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} shipping packages obey all NeverCook directory exclusion rules.", AuditedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
