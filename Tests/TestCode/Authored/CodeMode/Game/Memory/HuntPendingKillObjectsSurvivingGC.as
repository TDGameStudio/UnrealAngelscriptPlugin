/**
 * @version v1
 * @summary Trigger a full garbage collection pass and hunt objects still stuck in BeginDestroyed or Garbage states inside GUObjectArray.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * hunt-pending-kill-objects-surviving-gc
 */
/**
 * @begin hunt-pending-kill-objects-surviving-gc
 * @summary Invokes GCDebug::CollectGarbage(true) and inspects GUObjectArray for objects stalled in RF_BeginDestroyed or Garbage flags.
 * @topic CodeMode
 */
GCDebug::CollectGarbage(true);

int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 StuckGarbageCount = 0;
int32 StuckBeginDestroyedCount = 0;
TMap<FString, int32> StuckByClass;
FJsonArray StuckSamples;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr)
	{
		continue;
	}

	bool bIsGarbage = GUObjectArray::IsGarbage(Idx);
	bool bBeginDestroyed = Obj.HasAnyFlags(EObjectFlags::RF_BeginDestroyed);

	if (bIsGarbage || bBeginDestroyed)
	{
		if (bIsGarbage)
		{
			StuckGarbageCount += 1;
		}
		if (bBeginDestroyed)
		{
			StuckBeginDestroyedCount += 1;
		}

		FString ClassName = Obj.GetClass().GetName();
		if (StuckByClass.Contains(ClassName))
		{
			StuckByClass[ClassName] = StuckByClass[ClassName] + 1;
		}
		else
		{
			StuckByClass.Add(ClassName, 1);
		}

		if (StuckSamples.Num() < 30)
		{
			FJsonObject Sample;
			Sample.SetStringField("name", Obj.GetName());
			Sample.SetStringField("class", ClassName);
			Sample.SetBoolField("isGarbage", bIsGarbage);
			Sample.SetBoolField("beginDestroyed", bBeginDestroyed);
			Sample.SetStringField("path", Obj.GetPathName());
			StuckSamples.AddObject(Sample);
		}
	}
}

FJsonArray ClassSummary;
for (auto& __Pair : StuckByClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	FJsonObject Row;
	Row.SetStringField("className", Key);
	Row.SetNumberField("stuckCount", Value);
	ClassSummary.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("scannedSlots", ArrayNum);
Report.SetNumberField("stuckGarbageCount", StuckGarbageCount);
Report.SetNumberField("stuckBeginDestroyedCount", StuckBeginDestroyedCount);
Report.SetArrayField("stuckByClass", ClassSummary);
Report.SetArrayField("samples", StuckSamples);

if (StuckGarbageCount > 0 || StuckBeginDestroyedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Post-GC audit found {} garbage and {} BeginDestroyed objects still alive.", StuckGarbageCount, StuckBeginDestroyedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Post-GC audit clean: zero stalled garbage or BeginDestroyed objects across {} GUObjectArray slots.", ArrayNum);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
