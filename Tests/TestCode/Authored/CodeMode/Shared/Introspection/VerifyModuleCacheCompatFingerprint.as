/**
 * @version v1
 * @summary Inspects ModuleCache.aspack artifact headers to detect format version drift, compression mismatches, and compat fingerprint invalidations.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ModuleCache
 * @topic Cap:ClangAutoBind
 *
 * verify-module-cache-compat-fingerprint
 */
/**
 * @begin verify-module-cache-compat-fingerprint
 * @summary Compares each cached module header's Compat fingerprint and FormatVersion against the active engine compat digest.
 * @topic CodeMode
 */
FString ExpectedCompatHex = UAngelscriptCompileToolset::GetActiveCompatFingerprintHex();
int32 ExpectedFormatVersion = UAngelscriptCompileToolset::GetExpectedModuleCacheFormatVersion();

TArray<FAngelscriptModuleCacheHeaderSummary> Headers;
UAngelscriptCompileToolset::GetModuleCacheHeaderSummaries(Headers);

int32 ValidCount = 0;
int32 CompatMismatchCount = 0;
int32 VersionMismatchCount = 0;
int32 TotalPayloadBytes = 0;
FJsonArray InvalidEntries;

for (int32 Index = 0; Index < Headers.Num(); ++Index)
{
	FAngelscriptModuleCacheHeaderSummary Hdr = Headers[Index];
	TotalPayloadBytes += Hdr.PayloadSize;

	bool bCompatOk = Hdr.CompatFingerprintHex == ExpectedCompatHex;
	bool bVersionOk = Hdr.FormatVersion == ExpectedFormatVersion;

	if (bCompatOk && bVersionOk)
	{
		ValidCount += 1;
	}
	else
	{
		if (!bCompatOk)
		{
			CompatMismatchCount += 1;
		}
		if (!bVersionOk)
		{
			VersionMismatchCount += 1;
		}
		if (InvalidEntries.Num() < 50)
		{
			FJsonObject Bad;
			Bad.SetStringField("moduleName", Hdr.ModuleName);
			Bad.SetNumberField("formatVersion", Hdr.FormatVersion);
			Bad.SetStringField("compatHex", Hdr.CompatFingerprintHex);
			Bad.SetNumberField("payloadBytes", Hdr.PayloadSize);
			Bad.SetStringField("compression", Hdr.CompressionKind);
			InvalidEntries.AddObject(Bad);
		}
	}
}

FJsonObject Report;
Report.SetStringField("expectedCompatHex", ExpectedCompatHex);
Report.SetNumberField("expectedFormatVersion", ExpectedFormatVersion);
Report.SetNumberField("inspectedHeaders", Headers.Num());
Report.SetNumberField("validHeaders", ValidCount);
Report.SetNumberField("compatMismatches", CompatMismatchCount);
Report.SetNumberField("versionMismatches", VersionMismatchCount);
Report.SetNumberField("totalPayloadBytes", TotalPayloadBytes);
Report.SetArrayField("invalidEntries", InvalidEntries);

UE_LOGFMT(LogAngelscript, Log, "Checked {} ModuleCache headers: {} valid, {} compat mismatches, {} version mismatches.", Headers.Num(), ValidCount, CompatMismatchCount, VersionMismatchCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
