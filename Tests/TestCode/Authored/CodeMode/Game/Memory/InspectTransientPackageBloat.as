/**
 * @version v1
 * @summary Audit objects residing in the Transient package via GUObjectArray to detect unbounded runtime scratch object bloat.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-transient-package-bloat
 */
/**
 * @begin inspect-transient-package-bloat
 * @summary Scans GUObjectArray for objects whose outermost package is GetTransientPackage(), tallying counts by UClass to isolate bloat.
 * @topic CodeMode
 */
UPackage TransientPkg = CoreUObject::GetTransientPackage();
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
TMap<FString, int32> TransientByClass;
int32 TotalTransientObjects = 0;
int32 RootedTransientObjects = 0;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	if (Obj.GetOutermost() != TransientPkg)
	{
		continue;
	}

	TotalTransientObjects += 1;
	if (Obj.GetIsRooted())
	{
		RootedTransientObjects += 1;
	}

	FString ClassName = Obj.GetClass().GetName();
	if (TransientByClass.Contains(ClassName))
	{
		TransientByClass[ClassName] = TransientByClass[ClassName] + 1;
	}
	else
	{
		TransientByClass.Add(ClassName, 1);
	}
}

FJsonArray HotClasses;
for (auto& __Pair : TransientByClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	if (Value >= 16)
	{
		FJsonObject Row;
		Row.SetStringField("className", Key);
		Row.SetNumberField("transientCount", Value);
		HotClasses.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("totalTransientObjects", TotalTransientObjects);
Report.SetNumberField("rootedTransientObjects", RootedTransientObjects);
Report.SetNumberField("uniqueTransientClasses", TransientByClass.Num());
Report.SetNumberField("hotClassCount", HotClasses.Num());
Report.SetArrayField("hotClasses", HotClasses);

if (TotalTransientObjects > 5000)
{
	UE_LOGFMT(LogAngelscript, Warning, "Transient package bloat warning: {} objects ({} rooted) across {} classes.", TotalTransientObjects, RootedTransientObjects, TransientByClass.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Transient package audit: {} objects ({} rooted) across {} classes.", TotalTransientObjects, RootedTransientObjects, TransientByClass.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
