/**
 * @version v1
 * @summary Inventories all native and Blueprint UBlueprintFunctionLibrary subclasses and detects duplicate short library names.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-blueprint-function-library-inventory
 */
/**
 * @begin check-blueprint-function-library-inventory
 * @summary Enumerates UBlueprintFunctionLibrary subclasses via UClass::GetAllSubclassesOf and flags duplicate short names across modules.
 * @topic CodeMode
 */
TArray<UClass> LibraryClasses = UClass::GetAllSubclassesOf(UBlueprintFunctionLibrary::StaticClass());

TMap<FString, int32> NameCounts;
FJsonArray DuplicateNames;
int32 NativeCount = 0;
int32 BlueprintCount = 0;

for (int32 Index = 0; Index < LibraryClasses.Num(); ++Index)
{
	UClass LibClass = LibraryClasses[Index];
	if (LibClass == nullptr)
	{
		continue;
	}

	FString Path = LibClass.GetPathName();
	if (Path.StartsWith("/Script/"))
	{
		NativeCount += 1;
	}
	else
	{
		BlueprintCount += 1;
	}

	FString ShortName = LibClass.GetName().ToString();
	int32 Existing = 0;
	NameCounts.Find(ShortName, Existing);
	NameCounts.Add(ShortName, Existing + 1);
}

TArray<FString> NameCounts_Keys;
NameCounts.GetKeys(NameCounts_Keys);
for (int32 NameCounts_Idx = 0; NameCounts_Idx < NameCounts_Keys.Num(); ++NameCounts_Idx)
{
	FString NameKey = NameCounts_Keys[NameCounts_Idx];
	int32 CountVal = 0;
	NameCounts.Find(NameKey, CountVal);
	if (CountVal > 1)
	{
		FJsonObject Dup;
		Dup.SetStringField("libraryName", NameKey);
		Dup.SetNumberField("occurrences", CountVal);
		DuplicateNames.AddObject(Dup);
	}
}

FJsonObject Report;
Report.SetNumberField("totalLibraries", LibraryClasses.Num());
Report.SetNumberField("nativeLibraryCount", NativeCount);
Report.SetNumberField("blueprintLibraryCount", BlueprintCount);
Report.SetNumberField("duplicateNameCount", DuplicateNames.Num());
Report.SetArrayField("duplicateNames", DuplicateNames);

if (DuplicateNames.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Inventoried {} BlueprintFunctionLibraries ({} native, {} BP) with {} duplicate names.", LibraryClasses.Num(), NativeCount, BlueprintCount, DuplicateNames.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Inventoried {} BlueprintFunctionLibraries ({} native, {} BP) with zero name collisions.", LibraryClasses.Num(), NativeCount, BlueprintCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
