/**
 * @version v1
 * @summary Audits FPackageFileSummary package flags via FPackageReader to detect cooked, unversioned, or editor-stripped packages accidentally committed to /Game/.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * check-unversioned-package-header-flags
 */
/**
 * @begin check-unversioned-package-header-flags
 * @summary Checks PackageFlags on every /Game/ package header for PKG_Cooked, PKG_UnversionedProperties, and PKG_FilterEditorOnly anomalies that break editor workflows.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> CheckedPackages;
FJsonArray FlagViolations;
int32 CookedCount = 0;
int32 UnversionedCount = 0;
int32 EditorFilteredCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName PackageName = Assets[Index].PackageName;
	if (CheckedPackages.Contains(PackageName))
	{
		continue;
	}
	CheckedPackages.Add(PackageName);

	FPackageReader Reader;
	if (!Reader.OpenPackageFile(PackageName))
	{
		continue;
	}

	FPackageFileSummary Summary = Reader.GetPackageFileSummary();
	uint32 Flags = Summary.GetPackageFlags();

	bool bIsCooked = (Flags & PKG_Cooked) != 0;
	bool bIsUnversioned = (Flags & PKG_UnversionedProperties) != 0;
	bool bIsFilterEditorOnly = (Flags & PKG_FilterEditorOnly) != 0;

	if (bIsCooked)
	{
		CookedCount += 1;
	}
	if (bIsUnversioned)
	{
		UnversionedCount += 1;
	}
	if (bIsFilterEditorOnly)
	{
		EditorFilteredCount += 1;
	}

	if (bIsCooked || bIsUnversioned || bIsFilterEditorOnly)
	{
		FJsonObject Violation;
		Violation.SetStringField("packageName", FString::Format("{}", PackageName));
		Violation.SetBoolField("pkgCooked", bIsCooked);
		Violation.SetBoolField("pkgUnversionedProperties", bIsUnversioned);
		Violation.SetBoolField("pkgFilterEditorOnly", bIsFilterEditorOnly);
		Violation.SetNumberField("rawPackageFlags", float64(Flags));
		FlagViolations.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", CheckedPackages.Num());
Report.SetNumberField("cookedInSourceCount", CookedCount);
Report.SetNumberField("unversionedPropertyCount", UnversionedCount);
Report.SetNumberField("filterEditorOnlyCount", EditorFilteredCount);
Report.SetNumberField("violationCount", FlagViolations.Num());
Report.SetArrayField("violations", FlagViolations);

if (FlagViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Package flag audit flagged {} source packages with cooked, unversioned, or editor-filtered header flags.", FlagViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} source packages have valid editor-authorable package header flags.", CheckedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
