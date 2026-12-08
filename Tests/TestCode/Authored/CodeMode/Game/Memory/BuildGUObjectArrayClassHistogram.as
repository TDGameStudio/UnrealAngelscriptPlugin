/**
 * @version v1
 * @summary Build a live UObject instance count histogram from GUObjectArray grouped by UClass to surface dominant runtime allocations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * build-gu-object-array-class-histogram
 */
/**
 * @begin build-gu-object-array-class-histogram
 * @summary Iterates GUObjectArray entries via engine-internal bindings, tallies live non-unreachable UObjects by UClass, and flags outlier classes.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
TMap<FString, int32> CountByClass;
int32 LiveObjects = 0;
int32 UnreachableObjects = 0;

for (int32 SlotIdx = 0; SlotIdx < ArrayNum; ++SlotIdx)
{
	UObject Obj = GUObjectArray::IndexToObject(SlotIdx);
	if (Obj == nullptr)
	{
		continue;
	}

	if (GUObjectArray::IsUnreachable(SlotIdx))
	{
		UnreachableObjects += 1;
		continue;
	}

	LiveObjects += 1;
	UClass ObjClass = Obj.GetClass();
	FString ClassName = ObjClass != nullptr ? ObjClass.GetName() : "Unknown";
	if (CountByClass.Contains(ClassName))
	{
		CountByClass[ClassName] = CountByClass[ClassName] + 1;
	}
	else
	{
		CountByClass.Add(ClassName, 1);
	}
}

TArray<FString> ClassNames;
TArray<int32> ClassCounts;
for (auto& __Pair : CountByClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	ClassNames.Add(Key);
	ClassCounts.Add(Value);
}

for (int32 i = 0; i < ClassCounts.Num(); ++i)
{
	for (int32 j = i + 1; j < ClassCounts.Num(); ++j)
	{
		if (ClassCounts[j] > ClassCounts[i])
		{
			int32 TmpCount = ClassCounts[i];
			ClassCounts[i] = ClassCounts[j];
			ClassCounts[j] = TmpCount;

			FString TmpName = ClassNames[i];
			ClassNames[i] = ClassNames[j];
			ClassNames[j] = TmpName;
		}
	}
}

FJsonArray TopClasses;
int32 Limit = FMath::Min(ClassNames.Num(), 25);
for (int32 Idx = 0; Idx < Limit; ++Idx)
{
	FJsonObject Row;
	Row.SetStringField("className", ClassNames[Idx]);
	Row.SetNumberField("liveCount", ClassCounts[Idx]);
	TopClasses.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("arraySlots", ArrayNum);
Report.SetNumberField("liveObjects", LiveObjects);
Report.SetNumberField("unreachableObjects", UnreachableObjects);
Report.SetNumberField("uniqueClasses", CountByClass.Num());
Report.SetArrayField("topClasses", TopClasses);

UE_LOGFMT(LogAngelscript, Log, "GUObjectArray histogram: {} live objects across {} classes ({} unreachable).", LiveObjects, CountByClass.Num(), UnreachableObjects);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
