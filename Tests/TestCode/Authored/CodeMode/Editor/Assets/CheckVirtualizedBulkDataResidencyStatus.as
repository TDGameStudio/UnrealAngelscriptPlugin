/**
 * @version v1
 * @summary Queries UE::Virtualization::IVirtualizationSystem across /Game/ packages to audit virtualized versus local-resident bulk-data payload counts and byte savings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BulkData
 *
 * check-virtualized-bulk-data-residency-status
 */
/**
 * @begin check-virtualized-bulk-data-residency-status
 * @summary Inspects FPackageTrailer records across /Game/ packages to tally virtualized payloads, local payloads, and trailer validation errors.
 * @topic CodeMode
 */
bool bVirtualizationEnabled = VirtualizationAudit::IsVirtualizationEnabled();

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> SeenPackages;
FJsonArray TrailerErrors;
FJsonArray UnvirtualizedHeavyPackages;

int32 VirtualizedPackageCount = 0;
int32 LocalOnlyPackageCount = 0;
int64 TotalVirtualizedBytes = 0;
int64 TotalLocalPayloadBytes = 0;
const int64 VirtualizeCandidateMinBytes = 4 * 1024 * 1024;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName PackageName = Assets[Index].PackageName;
	if (SeenPackages.Contains(PackageName))
	{
		continue;
	}
	SeenPackages.Add(PackageName);

	FPackageTrailerInfo TrailerInfo;
	if (!VirtualizationAudit::ReadPackageTrailer(PackageName, TrailerInfo))
	{
		continue;
	}

	if (!TrailerInfo.bIsValid)
	{
		FJsonObject ErrObj;
		ErrObj.SetStringField("packageName", FString::Format("{}", PackageName));
		ErrObj.SetStringField("errorReason", TrailerInfo.ErrorMessage);
		TrailerErrors.AddObject(ErrObj);
		continue;
	}

	if (TrailerInfo.VirtualizedPayloadCount > 0)
	{
		VirtualizedPackageCount += 1;
		TotalVirtualizedBytes += TrailerInfo.VirtualizedPayloadBytes;
	}
	else
	{
		LocalOnlyPackageCount += 1;
		TotalLocalPayloadBytes += TrailerInfo.LocalPayloadBytes;

		if (TrailerInfo.LocalPayloadBytes > VirtualizeCandidateMinBytes)
		{
			FJsonObject Cand;
			Cand.SetStringField("packageName", FString::Format("{}", PackageName));
			Cand.SetNumberField("localPayloadMB", float64(TrailerInfo.LocalPayloadBytes) / (1024.0 * 1024.0));
			Cand.SetNumberField("localPayloadCount", TrailerInfo.LocalPayloadCount);
			UnvirtualizedHeavyPackages.AddObject(Cand);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("virtualizationSystemEnabled", bVirtualizationEnabled);
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("virtualizedPackageCount", VirtualizedPackageCount);
Report.SetNumberField("localOnlyPackageCount", LocalOnlyPackageCount);
Report.SetNumberField("totalVirtualizedMB", float64(TotalVirtualizedBytes) / (1024.0 * 1024.0));
Report.SetNumberField("totalLocalPayloadMB", float64(TotalLocalPayloadBytes) / (1024.0 * 1024.0));
Report.SetNumberField("trailerErrorCount", TrailerErrors.Num());
Report.SetNumberField("unvirtualizedCandidateCount", UnvirtualizedHeavyPackages.Num());
Report.SetArrayField("trailerErrors", TrailerErrors);
Report.SetArrayField("unvirtualizedCandidates", UnvirtualizedHeavyPackages);

if (TrailerErrors.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Virtualization trailer audit found {} invalid package trailers and {} large unvirtualized packages.", TrailerErrors.Num(), UnvirtualizedHeavyPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} packages: {} virtualized ({} MB offloaded).", SeenPackages.Num(), VirtualizedPackageCount, TotalVirtualizedBytes / (1024 * 1024));
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
