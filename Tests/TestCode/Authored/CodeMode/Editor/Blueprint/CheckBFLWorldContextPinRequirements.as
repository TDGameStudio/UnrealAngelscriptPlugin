/**
 * @version v1
 * @summary Audits UBlueprintFunctionLibrary functions taking a UObject WorldContextObject parameter without WorldContext UFUNCTION metadata.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BPGraph
 *
 * check-bfl-world-context-pin-requirements
 */
/**
 * @begin check-bfl-world-context-pin-requirements
 * @summary Inspects UBlueprintFunctionLibrary function signatures and metadata to detect exposed WorldContextObject pins missing auto-hide metadata.
 * @topic CodeMode
 */
TArray<UClass> LibraryClasses;
UClass::GetAllSubclassesOf(UBlueprintFunctionLibrary::StaticClass(), LibraryClasses);

FJsonArray MissingWorldContextMeta;
int32 AuditedLibraries = 0;
int32 WorldContextFunctions = 0;

for (int32 CIdx = 0; CIdx < LibraryClasses.Num(); ++CIdx)
{
	UClass LibClass = LibraryClasses[CIdx];
	if (LibClass == nullptr || LibClass.GetPathName().StartsWith("/Script/Engine"))
	{
		continue;
	}

	AuditedLibraries += 1;
	TArray<FFunctionMetaInfo> Functions;
	Reflection::GetClassFunctionsMeta(LibClass, Functions);

	for (int32 FIdx = 0; FIdx < Functions.Num(); ++FIdx)
	{
		FFunctionMetaInfo Func = Functions[FIdx];
		if (!Func.bHasWorldContextParam)
		{
			continue;
		}

		WorldContextFunctions += 1;
		if (Func.WorldContextMetaValue.IsEmpty())
		{
			FJsonObject Entry;
			Entry.SetStringField("libraryClass", LibClass.GetName());
			Entry.SetStringField("libraryPath", LibClass.GetPathName());
			Entry.SetStringField("functionName", Func.FunctionName);
			Entry.SetStringField("worldContextParamName", Func.WorldContextParamName);
			MissingWorldContextMeta.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedLibraries", AuditedLibraries);
Report.SetNumberField("worldContextFunctions", WorldContextFunctions);
Report.SetNumberField("missingMetaCount", MissingWorldContextMeta.Num());
Report.SetArrayField("missingWorldContextMeta", MissingWorldContextMeta);

if (MissingWorldContextMeta.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} library functions with unannotated WorldContextObject parameters.", MissingWorldContextMeta.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} world-context library functions declare proper WorldContext metadata.", WorldContextFunctions);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
