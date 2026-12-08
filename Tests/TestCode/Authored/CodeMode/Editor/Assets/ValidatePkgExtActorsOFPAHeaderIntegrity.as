/**
 * @version v1
 * @summary Uses FPackageReader on One-File-Per-Actor (__ExternalActors__) packages to verify PKG_ContainsMapData flags and detect orphaned external actor files whose owning map is missing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * validate-pkg-ext-actors-ofpa-header-integrity
 */
/**
 * @begin validate-pkg-ext-actors-ofpa-header-integrity
 * @summary Scans __ExternalActors__ package files under Content/ via FPackageReader to verify outer world imports exist on disk and package headers carry valid OFPA flags.
 * @topic CodeMode
 */
FString ExternalActorsDir = FPaths::ProjectContentDir() + "__ExternalActors__";
TArray<FString> ExternalFiles;
FileSystemAudit::FindFilesRecursive(ExternalActorsDir, "*.uasset", ExternalFiles);

FJsonArray OrphanedExternalActors;
FJsonArray InvalidHeaderActors;
int32 ValidExternalActors = 0;

for (int32 i = 0; i < ExternalFiles.Num(); ++i)
{
	FString FilePath = ExternalFiles[i];
	FPackageReader Reader;
	if (!Reader.OpenPackageFileByFilename(FilePath))
	{
		FJsonObject BadOpen;
		BadOpen.SetStringField("filePath", FilePath);
		BadOpen.SetStringField("reason", "FailedToOpenOFPAHeader");
		InvalidHeaderActors.AddObject(BadOpen);
		continue;
	}

	FPackageFileSummary Summary = Reader.GetPackageFileSummary();
	bool bHasMapFlag = (Summary.GetPackageFlags() & PKG_ContainsMapData) != 0;

	TArray<FObjectImport> Imports;
	Reader.GetImportMap(Imports);

	FString OwningMapPackage;
	for (int32 imp = 0; imp < Imports.Num(); ++imp)
	{
		if (Imports[imp].OuterIndex.IsNull())
		{
			FString ImpName = FString::Format("{}", Imports[imp].ObjectName);
			if (ImpName.StartsWith("/Game/") && Imports[imp].ClassName == FName("Package"))
			{
				if (FPackageName::DoesPackageExist(ImpName))
				{
					OwningMapPackage = ImpName;
					break;
				}
				else if (OwningMapPackage.IsEmpty())
				{
					OwningMapPackage = ImpName;
				}
			}
		}
	}

	if (!bHasMapFlag)
	{
		FJsonObject BadFlag;
		BadFlag.SetStringField("filePath", FilePath);
		BadFlag.SetStringField("owningMapCandidate", OwningMapPackage);
		BadFlag.SetStringField("reason", "MissingPKG_ContainsMapData");
		InvalidHeaderActors.AddObject(BadFlag);
		continue;
	}

	if (OwningMapPackage.IsEmpty() || !FPackageName::DoesPackageExist(OwningMapPackage))
	{
		FJsonObject Orphan;
		Orphan.SetStringField("filePath", FilePath);
		Orphan.SetStringField("missingOwningMap", OwningMapPackage);
		OrphanedExternalActors.AddObject(Orphan);
	}
	else
	{
		ValidExternalActors += 1;
	}
}

FJsonObject Report;
Report.SetStringField("externalActorsRoot", ExternalActorsDir);
Report.SetNumberField("scannedExternalActorFiles", ExternalFiles.Num());
Report.SetNumberField("validExternalActors", ValidExternalActors);
Report.SetNumberField("orphanedExternalActorCount", OrphanedExternalActors.Num());
Report.SetNumberField("invalidHeaderCount", InvalidHeaderActors.Num());
Report.SetArrayField("orphanedExternalActors", OrphanedExternalActors);
Report.SetArrayField("invalidHeaderActors", InvalidHeaderActors);

if (OrphanedExternalActors.Num() > 0 || InvalidHeaderActors.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "OFPA header audit found {} orphaned __ExternalActors__ files and {} invalid headers.", OrphanedExternalActors.Num(), InvalidHeaderActors.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} __ExternalActors__ OFPA package files have valid map headers and existing owning worlds.", ValidExternalActors);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
