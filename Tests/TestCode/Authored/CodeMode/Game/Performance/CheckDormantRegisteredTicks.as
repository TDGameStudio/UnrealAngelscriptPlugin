/**
 * @version v1
 * @summary Measure FTickTaskManager registry bloat from registered tick functions that remain disabled or permanently cooling down.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-dormant-registered-ticks
 */
/**
 * @begin check-dormant-registered-ticks
 * @summary Aggregates disabled registered FTickFunction counts per owner class to highlight unnecessary bCanEverTick registrations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dormant tick function registry bloat audit.");
}

auto TickFunctions = TickGraph::GetRegisteredTickFunctions(World);
TMap<FString, int32> DisabledByClass;
int32 DisabledRegisteredCount = 0;
int32 CoolingDownCount = 0;

for (int32 Idx = 0; Idx < TickFunctions.Num(); ++Idx)
{
	auto Fn = TickFunctions[Idx];
	if (!Fn.bTickEnabled)
	{
		DisabledRegisteredCount += 1;
		FString ClassName = Fn.OwnerClassName;
		if (DisabledByClass.Contains(ClassName))
		{
			DisabledByClass[ClassName] = DisabledByClass[ClassName] + 1;
		}
		else
		{
			DisabledByClass.Add(ClassName, 1);
		}
	}
	else if (Fn.TickInterval > 0.0f && Fn.CoolDownRemaining > 0.0f)
	{
		CoolingDownCount += 1;
	}
}

FJsonArray TopDisabledClasses;
for (auto& __Pair : DisabledByClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	if (Value >= 20)
	{
		FJsonObject Entry;
		Entry.SetStringField("ownerClass", Key);
		Entry.SetNumberField("disabledRegisteredCount", Value);
		TopDisabledClasses.AddObject(Entry);
	}
}

float64 DormantShare = TickFunctions.Num() > 0 ? float64(DisabledRegisteredCount) / float64(TickFunctions.Num()) : 0.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalRegisteredTickFunctions", TickFunctions.Num());
Report.SetNumberField("disabledRegisteredCount", DisabledRegisteredCount);
Report.SetNumberField("coolingDownCount", CoolingDownCount);
Report.SetNumberField("dormantRegistryShare", DormantShare);
Report.SetArrayField("topDisabledClasses", TopDisabledClasses);

UE_LOGFMT(LogAngelscript, Log, "Tick registry bloat: {}/{} disabled registered entries ({} cooling down).", DisabledRegisteredCount, TickFunctions.Num(), CoolingDownCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
