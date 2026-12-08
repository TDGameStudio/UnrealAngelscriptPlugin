/**
 * @version v1
 * @summary Audits UActorComponent subclasses using FindFunctionByName to report lifecycle function presence across registered component classes.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * verify-component-lifecycle-functions
 */
/**
 * @begin verify-component-lifecycle-functions
 * @summary Enumerates UActorComponent subclasses and checks FindFunctionByName for ReceiveBeginPlay, ReceiveTick, and ReceiveEndPlay bindings.
 * @topic CodeMode
 */
TArray<UClass> AllRegistered_ComponentClasses;
UClass::GetAllClasses(AllRegistered_ComponentClasses);
TArray<UClass> ComponentClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_ComponentClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_ComponentClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(UActorComponent::StaticClass()))
	{
		ComponentClasses.Add(Candidate);
	}
}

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

	bool bHasBegin = Cls.FindFunctionByName(FName("ReceiveBeginPlay")) != nullptr;
	bool bHasTick = Cls.FindFunctionByName(FName("ReceiveTick")) != nullptr;
	bool bHasEnd = Cls.FindFunctionByName(FName("ReceiveEndPlay")) != nullptr;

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
			Item.SetStringField("className", Cls.GetName().ToString());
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

UE_LOGFMT(LogAngelscript, Log, "Checked {} UActorComponent subclasses: {} BeginPlay, {} Tick, {} EndPlay.", ComponentClasses.Num(), WithBeginPlay, WithTick, WithEndPlay);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
