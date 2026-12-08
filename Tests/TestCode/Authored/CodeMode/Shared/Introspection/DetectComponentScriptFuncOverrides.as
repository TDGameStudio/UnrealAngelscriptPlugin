/**
 * @version v1
 * @summary Detects UActorComponent subclasses that override ReceiveTick or ReceiveBeginPlay in AngelScript for tick-budget auditing.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * detect-component-script-func-overrides
 */
/**
 * @begin detect-component-script-func-overrides
 * @summary Scans UActorComponent subclasses using IsFunctionImplementedInScript to flag script-side tick and begin-play overrides.
 * @topic CodeMode
 */
TArray<UClass> ComponentClasses;
UClass::GetAllSubclassesOf(UActorComponent::StaticClass(), ComponentClasses);

int32 ScriptTickCount = 0;
int32 ScriptBeginPlayCount = 0;
int32 BothOverrideCount = 0;
FJsonArray TickComponents;

for (int32 Index = 0; Index < ComponentClasses.Num(); ++Index)
{
	UClass Cls = ComponentClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	bool bHasTick = AngelscriptReflection::IsFunctionImplementedInScript(Cls, FName("ReceiveTick"));
	bool bHasBeginPlay = AngelscriptReflection::IsFunctionImplementedInScript(Cls, FName("ReceiveBeginPlay"));

	if (bHasTick)
	{
		ScriptTickCount += 1;
	}
	if (bHasBeginPlay)
	{
		ScriptBeginPlayCount += 1;
	}
	if (bHasTick && bHasBeginPlay)
	{
		BothOverrideCount += 1;
	}

	if (bHasTick && TickComponents.Num() < 150)
	{
		FJsonObject Entry;
		Entry.SetStringField("className", Cls.GetName());
		Entry.SetStringField("moduleName", AngelscriptReflection::GetScriptModuleName(Cls));
		Entry.SetBoolField("implementsReceiveTick", bHasTick);
		Entry.SetBoolField("implementsReceiveBeginPlay", bHasBeginPlay);
		TickComponents.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedComponentClasses", ComponentClasses.Num());
Report.SetNumberField("scriptTickOverrides", ScriptTickCount);
Report.SetNumberField("scriptBeginPlayOverrides", ScriptBeginPlayCount);
Report.SetNumberField("bothOverrides", BothOverrideCount);
Report.SetArrayField("tickingScriptComponents", TickComponents);

UE_LOGFMT(LogAngelscript, Log, "Found {} component classes implementing ReceiveTick in script out of {} scanned.", ScriptTickCount, ComponentClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
