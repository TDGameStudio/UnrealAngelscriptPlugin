/**
 * @version v1
 * @summary Verifies remote backend availability and probe latency for virtualized bulk-data payloads before artist sync or cook jobs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BulkData
 *
 * check-virtualized-payload-rehydration
 */
/**
 * @begin check-virtualized-payload-rehydration
 * @summary Collects virtualized FIoHash payload identifiers under /Game/Art and queries IVirtualizationSystem::DoPayloadsExist to detect missing or slow-rehydrating remote chunks.
 * @topic CodeMode
 */
TArray<FAssetData> ArtAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), ArtAssets, true);

TSet<FName> SeenPackages;
TArray<FString> SamplePayloadHashes;
TArray<FString> SampleOwnerPackages;

for (int32 Index = 0; Index < ArtAssets.Num(); ++Index)
{
	FName PackageName = ArtAssets[Index].PackageName;
	if (SeenPackages.Contains(PackageName))
	{
		continue;
	}
	SeenPackages.Add(PackageName);

	TArray<FString> PkgHashes;
	if (!VirtualizationAudit::GetVirtualizedPayloadHashes(PackageName, PkgHashes))
	{
		continue;
	}

	for (int32 h = 0; h < PkgHashes.Num(); ++h)
	{
		if (SamplePayloadHashes.Num() < 512)
		{
			SamplePayloadHashes.Add(PkgHashes[h]);
			SampleOwnerPackages.Add(FString::Format("{}", PackageName));
		}
	}
}

TArray<bool> ExistsResults;
float64 ProbeElapsedMs = 0.0;
bool bProbeOk = VirtualizationAudit::DoPayloadsExist(SamplePayloadHashes, ExistsResults, ProbeElapsedMs);

FJsonArray MissingPayloads;
int32 PresentCount = 0;
for (int32 i = 0; i < ExistsResults.Num(); ++i)
{
	if (ExistsResults[i])
	{
		PresentCount += 1;
	}
	else
	{
		FJsonObject Missing;
		Missing.SetStringField("packageName", SampleOwnerPackages[i]);
		Missing.SetStringField("payloadHash", SamplePayloadHashes[i]);
		MissingPayloads.AddObject(Missing);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("probedPayloadCount", SamplePayloadHashes.Num());
Report.SetBoolField("backendProbeSucceeded", bProbeOk);
Report.SetNumberField("probeElapsedMs", ProbeElapsedMs);
Report.SetNumberField("presentPayloadCount", PresentCount);
Report.SetNumberField("missingPayloadCount", MissingPayloads.Num());
Report.SetArrayField("missingPayloads", MissingPayloads);

if (!bProbeOk || MissingPayloads.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Virtualized payload check reported {} missing remote payloads (probe latency: {} ms).", MissingPayloads.Num(), ProbeElapsedMs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} sampled virtualized payloads are reachable in {} ms.", PresentCount, ProbeElapsedMs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
