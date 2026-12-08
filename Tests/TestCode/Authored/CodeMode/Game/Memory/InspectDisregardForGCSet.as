/**
 * @version v1
 * @summary Audit the GUObjectArray DisregardForGC permanent object region to verify startup pool sizing and permanent class composition.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-disregard-for-gc-set
 */
/**
 * @begin inspect-disregard-for-gc-set
 * @summary Inspects ObjLastNonGCIndex and permanent GUObjectArray entries, grouping DisregardForGC objects by class and checking pool closure.
 * @topic CodeMode
 */
bool bOpenForDisregard = GUObjectArray::IsOpenForDisregardForGC();
int32 LastNonGCIndex = GUObjectArray::GetObjLastNonGCIndex();
int32 PermanentLimit = GUObjectArray::GetObjectArrayNumPermanent();

TMap<FString, int32> PermanentByClass;
int32 ValidPermanentCount = 0;

for (int32 Idx = 0; Idx <= LastNonGCIndex; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr)
	{
		continue;
	}

	ValidPermanentCount += 1;
	FString ClassName = Obj.GetClass().GetName();
	if (PermanentByClass.Contains(ClassName))
	{
		PermanentByClass[ClassName] = PermanentByClass[ClassName] + 1;
	}
	else
	{
		PermanentByClass.Add(ClassName, 1);
	}
}

FJsonArray MajorClasses;
for (auto& __Pair : PermanentByClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	if (Value >= 50)
	{
		FJsonObject Row;
		Row.SetStringField("className", Key);
		Row.SetNumberField("permanentCount", Value);
		MajorClasses.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetBoolField("isOpenForDisregardForGC", bOpenForDisregard);
Report.SetNumberField("objLastNonGCIndex", LastNonGCIndex);
Report.SetNumberField("permanentLimit", PermanentLimit);
Report.SetNumberField("validPermanentObjects", ValidPermanentCount);
Report.SetNumberField("uniquePermanentClasses", PermanentByClass.Num());
Report.SetArrayField("majorClasses", MajorClasses);

if (bOpenForDisregard)
{
	UE_LOGFMT(LogAngelscript, Warning, "GUObjectArray is still open for DisregardForGC during active gameplay; permanent pool was never closed.");
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "DisregardForGC audit: {} permanent objects (last index {}) across {} classes.", ValidPermanentCount, LastNonGCIndex, PermanentByClass.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
