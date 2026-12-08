/**
 * @version v1
 * @summary Detects duplicate short UClass names across different packages using flat parallel arrays to prevent ambiguous class resolution.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * find-duplicate-short-class-names
 */
/**
 * @begin find-duplicate-short-class-names
 * @summary Scans UClass::GetAllClasses to identify short class names shared by multiple packages without using nested container types.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TMap<FString, int32> ShortNameCounts;
TArray<FString> RecordedNames;
TArray<FString> RecordedPaths;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ShortName = Cls.GetName().ToString();
	int32 Prev = ShortNameCounts.Contains(ShortName) ? ShortNameCounts[ShortName] : 0;
	ShortNameCounts.Add(ShortName, Prev + 1);
	RecordedNames.Add(ShortName);
	RecordedPaths.Add(Cls.GetPathName());
}

int32 CollisionGroupCount = 0;
FJsonArray Collisions;

TArray<FString> ShortNameCounts_Keys;
ShortNameCounts.GetKeys(ShortNameCounts_Keys);
for (int32 ShortNameCounts_Idx = 0; ShortNameCounts_Idx < ShortNameCounts_Keys.Num(); ++ShortNameCounts_Idx)
{
	FString ShortName = ShortNameCounts_Keys[ShortNameCounts_Idx];
	int32 OccurrenceCount = ShortNameCounts[ShortName];
	if (OccurrenceCount > 1)
	{
		CollisionGroupCount += 1;
		if (Collisions.Num() < 30)
		{
			FJsonObject Entry;
			Entry.SetStringField("shortName", ShortName);
			Entry.SetNumberField("occurrences", OccurrenceCount);

			FJsonArray Paths;
			for (int32 ScanIdx = 0; ScanIdx < RecordedNames.Num(); ++ScanIdx)
			{
				if (RecordedNames[ScanIdx] == ShortName && Paths.Num() < 6)
				{
					Paths.AddString(RecordedPaths[ScanIdx]);
				}
			}
			Entry.SetArrayField("paths", Paths);
			Collisions.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalClassesScanned", RecordedNames.Num());
Report.SetNumberField("uniqueShortNames", ShortNameCounts.Num());
Report.SetNumberField("collisionGroupCount", CollisionGroupCount);
Report.SetArrayField("collisions", Collisions);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} UClasses: found {} duplicate short class name groups.", RecordedNames.Num(), CollisionGroupCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
