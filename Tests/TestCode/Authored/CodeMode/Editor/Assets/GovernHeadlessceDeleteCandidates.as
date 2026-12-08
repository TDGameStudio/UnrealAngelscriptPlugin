/**
 * @version v1
 * @summary Evaluates deprecated asset deletion candidates with 3-arg IAssetRegistry::GetReferencers and ObjectTools governance before executing headless ForceDeleteObjects.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ObjectTools
 *
 * govern-headlessce-delete-candidates
 */
/**
 * @begin govern-headlessce-delete-candidates
 * @summary Classifies /Game/Deprecated assets into safe-to-delete versus blocked-by-referencers sets and executes a guarded dry-run ObjectTools::ForceDeleteObjects audit.
 * @topic CodeMode
 */
const bool bExecuteDeletion = false;

TArray<FAssetData> DeprecatedAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Deprecated"), DeprecatedAssets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeSoftPackageReferences = true;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeSoftManagementReferences = true;
DepOptions.bIncludeHardManagementReferences = true;

TArray<UObject> SafeDeleteObjects;
FJsonArray SafeCandidates;
FJsonArray BlockedCandidates;

for (int32 Index = 0; Index < DeprecatedAssets.Num(); ++Index)
{
	FAssetData AssetData = DeprecatedAssets[Index];
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(AssetData.PackageName, DepOptions, Referencers);

	FJsonArray ExternalRefs;
	for (int32 r = 0; r < Referencers.Num(); ++r)
	{
		FString RefStr = FString::Format("{}", Referencers[r]);
		if (!RefStr.StartsWith("/Game/Deprecated/"))
		{
			ExternalRefs.AddString(RefStr);
		}
	}

	if (ExternalRefs.Num() > 0)
	{
		FJsonObject Blocked;
		Blocked.SetStringField("packageName", FString::Format("{}", AssetData.PackageName));
		Blocked.SetNumberField("externalReferencerCount", ExternalRefs.Num());
		Blocked.SetArrayField("externalReferencers", ExternalRefs);
		BlockedCandidates.AddObject(Blocked);
	}
	else
	{
		SafeCandidates.AddString(FString::Format("{}", AssetData.PackageName));
		if (bExecuteDeletion)
		{
			UObject Obj = AssetData.GetAsset();
			if (Obj != nullptr)
			{
				SafeDeleteObjects.Add(Obj);
			}
		}
	}
}

int32 DeletedCount = 0;
if (bExecuteDeletion && SafeDeleteObjects.Num() > 0)
{
	DeletedCount = ObjectTools::ForceDeleteObjects(SafeDeleteObjects, false);
}

FJsonObject Report;
Report.SetBoolField("dryRunMode", !bExecuteDeletion);
Report.SetNumberField("deprecatedAssetCount", DeprecatedAssets.Num());
Report.SetNumberField("safeDeleteCandidateCount", SafeCandidates.Num());
Report.SetNumberField("blockedByReferencersCount", BlockedCandidates.Num());
Report.SetNumberField("deletedObjectCount", DeletedCount);
Report.SetArrayField("safeCandidates", SafeCandidates);
Report.SetArrayField("blockedCandidates", BlockedCandidates);

if (BlockedCandidates.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Headless ForceDelete governance blocked {} deprecated assets still referenced outside /Game/Deprecated/; {} are safe.", BlockedCandidates.Num(), SafeCandidates.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Headless ForceDelete governance verified all {} deprecated assets have zero external referencers.", SafeCandidates.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
