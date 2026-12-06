/**
 * @version v1
 * @summary Inventories all native and Blueprint UBlueprintFunctionLibrary subclasses and detects duplicate short library names.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:BPGraph
 *
 * audit-blueprint-function-library-inventory
 */
/**
 * @begin audit-blueprint-function-library-inventory
 * @summary Enumerates UBlueprintFunctionLibrary subclasses via UClass::GetAllSubclassesOf and flags duplicate short names across modules.
 * @topic CodeMode
 */
TArray<UClass> LibraryClasses;
UClass::GetAllSubclassesOf(UBlueprintFunctionLibrary::StaticClass(), LibraryClasses);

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

	FString ShortName = LibClass.GetName();
	int32 Existing = 0;
	NameCounts.Find(ShortName, Existing);
	NameCounts.Add(ShortName, Existing + 1);
}

for (auto NameKey, auto CountVal : NameCounts)
{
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
	Warning(f"Inventoried {LibraryClasses.Num()} BlueprintFunctionLibraries ({NativeCount} native, {BlueprintCount} BP) with {DuplicateNames.Num()} duplicate names.");
}
else
{
	Log(f"Inventoried {LibraryClasses.Num()} BlueprintFunctionLibraries ({NativeCount} native, {BlueprintCount} BP) with zero name collisions.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
