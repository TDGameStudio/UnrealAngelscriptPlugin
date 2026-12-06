/**
 * @version v1
 * @summary Audits UActorComponent subclasses using FindFunctionByName to report lifecycle function presence across registered component classes.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:EngineIntrospection
 *
 * verify-required-functions-on-component-subclasses
 */
/**
 * @begin verify-required-functions-on-component-subclasses
 * @summary Enumerates UActorComponent subclasses and checks FindFunctionByName for ReceiveBeginPlay, ReceiveTick, and ReceiveEndPlay bindings.
 * @topic CodeMode
 */
TArray<UClass> ComponentClasses;
UClass::GetAllSubclassesOf(UActorComponent::StaticClass(), ComponentClasses);

int32 WithBeginPlay = 0;
int32 WithTick = 0;
int32 WithEndPlay = 0;
int32 WithAllThree = 0;
FJsonArray SampleFullLifecycle;

for (int32 Index = 0; Index < ComponentClasses.Num(); ++Index)
{
	UClass Cls = ComponentClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	bool bHasBegin = Cls.FindFunctionByName(n"ReceiveBeginPlay") != nullptr;
	bool bHasTick = Cls.FindFunctionByName(n"ReceiveTick") != nullptr;
	bool bHasEnd = Cls.FindFunctionByName(n"ReceiveEndPlay") != nullptr;

	if (bHasBegin)
	{
		WithBeginPlay += 1;
	}
	if (bHasTick)
	{
		WithTick += 1;
	}
	if (bHasEnd)
	{
		WithEndPlay += 1;
	}
	if (bHasBegin && bHasTick && bHasEnd)
	{
		WithAllThree += 1;
		if (SampleFullLifecycle.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("className", Cls.GetName());
			Item.SetStringField("pathName", Cls.GetPathName());
			SampleFullLifecycle.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("componentSubclassCount", ComponentClasses.Num());
Report.SetNumberField("withReceiveBeginPlay", WithBeginPlay);
Report.SetNumberField("withReceiveTick", WithTick);
Report.SetNumberField("withReceiveEndPlay", WithEndPlay);
Report.SetNumberField("withAllThreeLifecycleHooks", WithAllThree);
Report.SetArrayField("sampleFullLifecycle", SampleFullLifecycle);

Log(f"Checked {ComponentClasses.Num()} UActorComponent subclasses: {WithBeginPlay} BeginPlay, {WithTick} Tick, {WithEndPlay} EndPlay.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
