/**
 * @version v1
 * @summary Inventories all AngelScript-authored AActor subclasses and groups them by script module and source file path.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * list-script-backed-actor-subclasses
 */
/**
 * @begin list-script-backed-actor-subclasses
 * @summary Queries UClass::GetAllSubclassesOf for AActor and inspects script module names and source paths to summarize script-owned actors.
 * @topic CodeMode
 */
TArray<UClass> Subclasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), Subclasses);

TMap<FString, int32> ModuleCounts;
FJsonArray ScriptActors;
int32 NativeCount = 0;
int32 ScriptCount = 0;

for (int32 Index = 0; Index < Subclasses.Num(); ++Index)
{
	UClass Cls = Subclasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ModuleName = AngelscriptReflection::GetScriptModuleName(Cls);
	if (ModuleName.IsEmpty())
	{
		NativeCount += 1;
		continue;
	}

	ScriptCount += 1;
	int32 ExistingCount = 0;
	if (ModuleCounts.Contains(ModuleName))
	{
		ExistingCount = ModuleCounts[ModuleName];
	}
	ModuleCounts.Add(ModuleName, ExistingCount + 1);

	FString SourcePath = AngelscriptReflection::GetClassSourceFilePath(Cls);
	if (ScriptActors.Num() < 200)
	{
		FJsonObject Entry;
		Entry.SetStringField("className", Cls.GetName());
		Entry.SetStringField("moduleName", ModuleName);
		Entry.SetStringField("sourceFile", SourcePath);
		ScriptActors.AddObject(Entry);
	}
}

FJsonArray ModuleBreakdown;
for (auto& __Pair : ModuleCounts)
{
	auto ModuleName = __Pair.Key;
	auto Count = __Pair.Value;
	FJsonObject ModEntry;
	ModEntry.SetStringField("module", ModuleName);
	ModEntry.SetNumberField("actorClassCount", Count);
	ModuleBreakdown.AddObject(ModEntry);
}

FJsonObject Report;
Report.SetNumberField("totalActorSubclasses", Subclasses.Num());
Report.SetNumberField("scriptActorClasses", ScriptCount);
Report.SetNumberField("nativeOrBpActorClasses", NativeCount);
Report.SetArrayField("modules", ModuleBreakdown);
Report.SetArrayField("sampleScriptActors", ScriptActors);

UE_LOGFMT(LogAngelscript, Log, "Inventoried {} AngelScript actor subclasses across {} modules.", ScriptCount, ModuleCounts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
