/**
 * @version v1
 * @summary Audits AngelScript AActor classes by module to identify which lifecycle hooks are implemented in script.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-script-implemented-functions-by-module
 */
/**
 * @begin check-script-implemented-functions-by-module
 * @summary Inspects AngelScript actor classes for ReceiveBeginPlay, ReceiveTick, ReceiveEndPlay, and ReceiveAnyDamage implementations.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses = UClass::GetAllSubclassesOf(AActor::StaticClass());

FJsonArray ScriptHookEntries;
int32 TickImplementedCount = 0;
int32 DamageImplementedCount = 0;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ModuleName = Cls.GetScriptModuleName();
	if (ModuleName.IsEmpty())
	{
		continue;
	}

	bool bBeginPlay = Cls.IsFunctionImplementedInScript(FName("ReceiveBeginPlay"));
	bool bTick = Cls.IsFunctionImplementedInScript(FName("ReceiveTick"));
	bool bEndPlay = Cls.IsFunctionImplementedInScript(FName("ReceiveEndPlay"));
	bool bAnyDamage = Cls.IsFunctionImplementedInScript(FName("ReceiveAnyDamage"));

	if (bTick)
	{
		TickImplementedCount += 1;
	}
	if (bAnyDamage)
	{
		DamageImplementedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("className", Cls.GetName().ToString());
	Entry.SetStringField("moduleName", ModuleName);
	Entry.SetBoolField("implementsBeginPlay", bBeginPlay);
	Entry.SetBoolField("implementsTick", bTick);
	Entry.SetBoolField("implementsEndPlay", bEndPlay);
	Entry.SetBoolField("implementsAnyDamage", bAnyDamage);
	ScriptHookEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("angelScriptActorClasses", ScriptHookEntries.Num());
Report.SetNumberField("classesImplementingTick", TickImplementedCount);
Report.SetNumberField("classesImplementingAnyDamage", DamageImplementedCount);
Report.SetArrayField("scriptHooks", ScriptHookEntries);

UE_LOGFMT(LogAngelscript, Log, "Audited {} AS actor classes: {} implement ReceiveTick, {} implement ReceiveAnyDamage.", ScriptHookEntries.Num(), TickImplementedCount, DamageImplementedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
