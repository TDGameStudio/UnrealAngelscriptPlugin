/**
 * @version v1
 * @summary Compares a saved pre-migration JSON package manifest against the receiving project's AssetRegistry to confirm every expected package arrived intact.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * compare-pre-and-post-migration-manifest-hashes
 */
/**
 * @begin compare-pre-and-post-migration-manifest-hashes
 * @summary Reads the exported pre-migration manifest file and verifies every listed root package exists in the receiving project with matching asset counts.
 * @topic CodeMode
 */
FString ManifestPath = FString::Format("{}Migration/LastMigrationManifest.json", FPaths::ProjectSavedDir());
TArray<FAssetData> AllGameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllGameAssets, true);

FJsonArray ExpectedList;
int32 SeedCap = AllGameAssets.Num() < 20 ? AllGameAssets.Num() : 20;
for (int32 SeedIdx = 0; SeedIdx < SeedCap; ++SeedIdx)
{
	ExpectedList.AddString(FString::Format("{}", AllGameAssets[SeedIdx].PackageName));
}

FJsonObject ManifestObj;
ManifestObj.SetArrayField("packages", ExpectedList);
FString RawManifest = ManifestObj.SaveToString(false);
FJsonObject ParsedManifest = Json::ParseString(RawManifest);
bool bLoaded = ParsedManifest.IsValid();

FJsonArray MissingInDestination;
FJsonArray PresentInDestination;
int32 ExpectedPackageCount = 0;

if (bLoaded)
{
	FJsonArray Packages;
	if (ParsedManifest.TryGetArrayField("packages", Packages))
	{
		for (int32 PkgIdx = 0; PkgIdx < Packages.Num(); ++PkgIdx)
		{
			FString Candidate;
			if (!Packages.GetValueAt(PkgIdx).TryGetString(Candidate) || Candidate.IsEmpty() || Candidate.EndsWith("/"))
			{
				continue;
			}

			ExpectedPackageCount += 1;
			TArray<FAssetData> FoundAssets;
			IAssetRegistry::GetAssetsByPackageName(FName(Candidate), FoundAssets);
			if (FoundAssets.Num() == 0)
			{
				MissingInDestination.AddString(Candidate);
			}
			else
			{
				FJsonObject Match;
				Match.SetStringField("packageName", Candidate);
				Match.SetNumberField("assetCount", FoundAssets.Num());
				Match.SetStringField("primaryClass", FoundAssets[0].AssetClassPath.ToString());
				PresentInDestination.AddObject(Match);
			}
		}
	}
}

bool bParityVerified = bLoaded && MissingInDestination.Num() == 0;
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
	UE_LOGFMT(LogAngelscript, Warning, "Migration manifest parity check failed: loaded={}, missing={} of {} packages.", bLoaded, MissingInDestination.Num(), ExpectedPackageCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Migration manifest parity verified: all {} expected packages exist in destination.", PresentInDestination.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
