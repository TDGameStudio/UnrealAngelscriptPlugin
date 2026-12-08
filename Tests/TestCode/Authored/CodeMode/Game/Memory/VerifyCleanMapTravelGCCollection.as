/**
 * @version v1
 * @summary Force two consecutive full GC passes and verify zero surviving UObjects still belong to a previous map package.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-clean-map-travel-gc-collection
 */
/**
 * @begin verify-clean-map-travel-gc-collection
 * @summary Runs dual GCDebug::CollectGarbage(true) cycles, searches GUObjectArray for objects under the prior map package, and reports any leaks.
 * @topic CodeMode
 */
FString PreviousMapPkg = CodeMode::SessionHas("MapTravel.PreviousPackage")
	? CodeMode::SessionGet("MapTravel.PreviousPackage")
	: "/Game/Maps/PreviousLevel";

GCDebug::CollectGarbage(true);
GCDebug::CollectGarbage(true);

int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 LingeringCount = 0;
TMap<FString, int32> LingeringByClass;
FJsonArray LingeringSamples;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	UPackage Pkg = Obj.GetOutermost();
	if (Pkg == nullptr || Pkg.GetName() != PreviousMapPkg)
	{
		continue;
	}

	LingeringCount += 1;
	FString ClassName = Obj.GetClass().GetName();
	if (LingeringByClass.Contains(ClassName))
	{
		LingeringByClass[ClassName] = LingeringByClass[ClassName] + 1;
	}
	else
	{
		LingeringByClass.Add(ClassName, 1);
	}

	if (LingeringSamples.Num() < 20)
	{
		TArray<FString> Chains;
		GCDebug::FindReferenceChains(Obj, EReferenceChainSearchMode::Shortest, Chains);

		FJsonObject Sample;
		Sample.SetStringField("objectPath", Obj.GetPathName());
		Sample.SetStringField("className", ClassName);
		Sample.SetStringField("shortestChain", Chains.Num() > 0 ? Chains[0] : "None");
		LingeringSamples.AddObject(Sample);
	}
}

FJsonArray ClassBreakdown;
for (auto& __Pair : LingeringByClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	FJsonObject Row;
	Row.SetStringField("className", Key);
	Row.SetNumberField("lingeringCount", Value);
	ClassBreakdown.AddObject(Row);
}

FJsonObject Report;
Report.SetStringField("previousMapPackage", PreviousMapPkg);
Report.SetNumberField("lingeringObjectCount", LingeringCount);
Report.SetBoolField("cleanCollection", LingeringCount == 0);
Report.SetArrayField("lingeringByClass", ClassBreakdown);
Report.SetArrayField("samples", LingeringSamples);

if (LingeringCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Map travel GC verification failed: {} objects from {} survived two full GC passes.", LingeringCount, PreviousMapPkg);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Map travel GC verification passed: zero objects remain from {}.", PreviousMapPkg);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
