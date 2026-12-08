/**
 * @version v1
 * @summary Audits BlueprintCallable UBlueprintFunctionLibrary functions for missing Category or ToolTip metadata via UField::GetMetaData.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BPGraph
 *
 * check-bfl-missing-category-and-tooltip-meta
 */
/**
 * @begin check-bfl-missing-category-and-tooltip-meta
 * @summary Checks Category and ToolTip metadata on project UBlueprintFunctionLibrary UFunctions to enforce Blueprint node discoverability.
 * @topic CodeMode
 */
TArray<UClass> LibraryClasses;
UClass::GetAllSubclassesOf(UBlueprintFunctionLibrary::StaticClass(), LibraryClasses);

FJsonArray MissingMeta;
int32 AuditedLibraries = 0;
int32 AuditedFunctions = 0;

for (int32 CIdx = 0; CIdx < LibraryClasses.Num(); ++CIdx)
{
	UClass LibClass = LibraryClasses[CIdx];
	if (LibClass == nullptr || !LibClass.GetPathName().StartsWith("/Game/"))
	{
		continue;
	}

	AuditedLibraries += 1;
	TArray<FFunctionMetaInfo> Functions;
	Reflection::GetClassFunctionsMeta(LibClass, Functions);

	for (int32 FIdx = 0; FIdx < Functions.Num(); ++FIdx)
	{
		FFunctionMetaInfo Func = Functions[FIdx];
		if (!Func.bBlueprintCallable && !Func.bBlueprintPure)
		{
			continue;
		}

		AuditedFunctions += 1;
		bool bMissingCategory = Func.Category.IsEmpty() || Func.Category == "Default";
		bool bMissingTooltip = Func.ToolTip.TrimStartAndEnd().Len() < 12;

		if (bMissingCategory || bMissingTooltip)
		{
			FJsonObject Entry;
			Entry.SetStringField("libraryClass", LibClass.GetName());
			Entry.SetStringField("functionName", Func.FunctionName);
			Entry.SetBoolField("missingCategory", bMissingCategory);
			Entry.SetBoolField("missingTooltip", bMissingTooltip);
			MissingMeta.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedLibraries", AuditedLibraries);
Report.SetNumberField("auditedFunctions", AuditedFunctions);
Report.SetNumberField("violationCount", MissingMeta.Num());
Report.SetArrayField("missingMetadata", MissingMeta);

if (MissingMeta.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Blueprint library functions missing proper Category or ToolTip metadata.", MissingMeta.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} functions across {} project BlueprintFunctionLibraries have complete metadata.", AuditedFunctions, AuditedLibraries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
