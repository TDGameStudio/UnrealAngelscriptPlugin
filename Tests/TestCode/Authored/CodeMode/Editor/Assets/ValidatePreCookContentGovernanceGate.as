/**
 * @version v1
 * @summary Runs a unified pre-cook content governance gatekeeper across /Game/Shipping/ combining redirector zero-tolerance, developer leak checks, and package size caps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * validate-pre-cook-content-governance-gate
 */
/**
 * @begin validate-pre-cook-content-governance-gate
 * @summary Audits /Game/Shipping/ packages for ObjectRedirectors, /Game/Developers/ leaks, and single-package disk sizes above 64 MB to produce a pass/fail cook verdict.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> ShippingAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Shipping"), ShippingAssets, true);

const int64 MaxSinglePackageBytes = 64 * 1024 * 1024;
TSet<FName> AuditedPackages;
FJsonArray RedirectorHits;
FJsonArray DevLeakHits;
FJsonArray OversizedHits;
int64 TotalShippingBytes = 0;

for (int32 Index = 0; Index < ShippingAssets.Num(); ++Index)
{
	FAssetData Asset = ShippingAssets[Index];
	if (Asset.AssetClassPath.AssetName == FName("ObjectRedirector"))
	{
		RedirectorHits.AddString(FString::Format("{}", Asset.PackageName));
		continue;
	}

	if (AuditedPackages.Contains(Asset.PackageName))
	{
		continue;
	}
	AuditedPackages.Add(Asset.PackageName);

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes > 0)
	{
		TotalShippingBytes += DiskBytes;
	}
	if (DiskBytes > MaxSinglePackageBytes)
	{
		FJsonObject Heavy;
		Heavy.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Heavy.SetNumberField("diskSizeMB", float64(DiskBytes) / (1024.0 * 1024.0));
		OversizedHits.AddObject(Heavy);
	}

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(Asset.PackageName, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", DirectDeps[DepIdx]);
		if (DepStr.StartsWith("/Game/Developers/") || DepStr.StartsWith("/Game/EditorOnly/"))
		{
			FJsonObject Leak;
			Leak.SetStringField("shippingPackage", FString::Format("{}", Asset.PackageName));
			Leak.SetStringField("illegalDependency", DepStr);
			DevLeakHits.AddObject(Leak);
		}
	}
}

bool bCookGatePassed = RedirectorHits.Num() == 0 && DevLeakHits.Num() == 0 && OversizedHits.Num() == 0;
FJsonObject Report;
Report.SetNumberField("shippingPackagesAudited", AuditedPackages.Num());
Report.SetNumberField("totalShippingMB", float64(TotalShippingBytes) / (1024.0 * 1024.0));
Report.SetNumberField("redirectorCount", RedirectorHits.Num());
Report.SetNumberField("devOrEditorLeakCount", DevLeakHits.Num());
Report.SetNumberField("oversizedPackageCount", OversizedHits.Num());
Report.SetBoolField("cookGatePassed", bCookGatePassed);
Report.SetArrayField("redirectors", RedirectorHits);
Report.SetArrayField("devOrEditorLeaks", DevLeakHits);
Report.SetArrayField("oversizedPackages", OversizedHits);

if (!bCookGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Pre-cook governance gate FAILED: redirectors={}, leaks={}, oversized={}.", RedirectorHits.Num(), DevLeakHits.Num(), OversizedHits.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Pre-cook governance gate PASSED across {} shipping packages ({} MB).", AuditedPackages.Num(), TotalShippingBytes / (1024 * 1024));
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
