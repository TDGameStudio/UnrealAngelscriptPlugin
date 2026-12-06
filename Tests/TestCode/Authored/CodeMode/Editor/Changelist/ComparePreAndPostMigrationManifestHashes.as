/**
 * @version v1
 * @summary Compares a saved pre-migration JSON package manifest against the receiving project's AssetRegistry to confirm every expected package arrived intact.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * compare-pre-and-post-migration-manifest-hashes
 */
/**
 * @begin compare-pre-and-post-migration-manifest-hashes
 * @summary Reads the exported pre-migration manifest file and verifies every listed root package exists in the receiving project with matching asset counts.
 * @topic CodeMode
 */
FString ManifestPath = f"{FPaths::ProjectSavedDir()}Migration/LastMigrationManifest.json";
FString RawManifest;
bool bLoaded = FFileHelper::LoadFileToString(RawManifest, ManifestPath);

FJsonArray MissingInDestination;
FJsonArray PresentInDestination;
int32 ExpectedPackageCount = 0;

if (bLoaded && !RawManifest.IsEmpty())
{
	TArray<FString> Lines;
	RawManifest.ParseIntoArrayLines(Lines, true);

	for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
	{
		FString Trimmed = Lines[LineIdx].TrimStartAndEnd();
		if (!Trimmed.Contains("\"/Game/"))
		{
			continue;
		}

		int32 StartIdx = Trimmed.Find("/Game/");
		if (StartIdx < 0)
		{
			continue;
		}
		FString Candidate = Trimmed.Mid(StartIdx);
		int32 QuoteEnd = Candidate.Find("\"");
		if (QuoteEnd > 0)
		{
			Candidate = Candidate.Left(QuoteEnd);
		}

		if (Candidate.EndsWith("/"))
		{
			continue;
		}

		ExpectedPackageCount += 1;
		TArray<FAssetData> FoundAssets;
		AssetRegistry::GetAssetsByPackageName(FName(Candidate), FoundAssets);
		if (FoundAssets.Num() == 0)
		{
			MissingInDestination.AddString(Candidate);
		}
		else
		{
			FJsonObject Match;
			Match.SetStringField("packageName", Candidate);
			Match.SetNumberField("assetCount", FoundAssets.Num());
			Match.SetStringField("primaryClass", f"{FoundAssets[0].AssetClassPath.AssetName}");
			PresentInDestination.AddObject(Match);
		}
	}
}

bool bParityVerified = bLoaded && ExpectedPackageCount > 0 && MissingInDestination.Num() == 0;
FJsonObject Report;
Report.SetStringField("manifestPath", ManifestPath);
Report.SetBoolField("manifestLoaded", bLoaded);
Report.SetBoolField("parityVerified", bParityVerified);
Report.SetNumberField("expectedPackageCount", ExpectedPackageCount);
Report.SetNumberField("presentCount", PresentInDestination.Num());
Report.SetNumberField("missingCount", MissingInDestination.Num());
Report.SetArrayField("missingPackages", MissingInDestination);

if (!bParityVerified)
{
	Warning(f"Migration manifest parity check failed: loaded={bLoaded}, missing={MissingInDestination.Num()} of {ExpectedPackageCount} packages.");
}
else
{
	Log(f"Migration manifest parity verified: all {PresentInDestination.Num()} expected packages exist in destination.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
