/**
 * @version v1
 * @summary Audits deprecated and hidden UClass definitions that still have active Blueprint subclasses in the project.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-deprecated-and-hidden-classes
 */
/**
 * @begin check-deprecated-and-hidden-classes
 * @summary Finds deprecated or HideDropDown UClasses and checks AssetRegistry for derived Blueprint classes still referencing them.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

FJsonArray OffendingBases;
int32 DeprecatedBaseCount = 0;
int32 TotalActiveDescendants = 0;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ClsName = Cls.GetName().ToString();
	bool bDeprecated = ClsName.StartsWith("DEPRECATED_");
	bool bHidden = Cls.IsAbstract() && ClsName.Contains("Legacy");
	if (!bDeprecated && !bHidden)
	{
		continue;
	}

	DeprecatedBaseCount += 1;

	TArray<FTopLevelAssetPath> BasePaths;
	BasePaths.Add(FTopLevelAssetPath(Cls));
	TSet<FTopLevelAssetPath> ExcludedPaths;
	TSet<FTopLevelAssetPath> DerivedPaths;
	IAssetRegistry::GetDerivedClassNames(BasePaths, ExcludedPaths, DerivedPaths);

	FJsonArray GameDescendants;
	for (FTopLevelAssetPath Derived : DerivedPaths)
	{
		FString DerivedStr = Derived.ToString();
		if (DerivedStr.StartsWith("/Game/"))
		{
			GameDescendants.AddString(DerivedStr);
		}
	}

	if (GameDescendants.Num() > 0)
	{
		TotalActiveDescendants += GameDescendants.Num();
		FJsonObject Entry;
		Entry.SetStringField("baseClass", Cls.GetName().ToString());
		Entry.SetStringField("basePath", Cls.GetPathName());
		Entry.SetBoolField("isDeprecated", bDeprecated);
		Entry.SetBoolField("isHideDropDown", bHidden);
		Entry.SetNumberField("gameDescendantCount", GameDescendants.Num());
		Entry.SetArrayField("gameDescendants", GameDescendants);
		OffendingBases.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("deprecatedOrHiddenClassesScanned", DeprecatedBaseCount);
Report.SetNumberField("offendingBaseCount", OffendingBases.Num());
Report.SetNumberField("totalActiveGameDescendants", TotalActiveDescendants);
Report.SetArrayField("offendingBases", OffendingBases);

if (TotalActiveDescendants > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} project classes deriving from {} deprecated or hidden base classes.", TotalActiveDescendants, OffendingBases.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No project classes derive from the {} deprecated or hidden classes scanned.", DeprecatedBaseCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
