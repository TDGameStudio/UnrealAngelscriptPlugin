/**
 * @version v1
 * @summary Classifies every AActor subclass by implementation origin across AngelScript, Blueprint, and native C++.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * classify-actor-origin-as-vs-bp-vs-cpp
 */
/**
 * @begin classify-actor-origin-as-vs-bp-vs-cpp
 * @summary Categorizes AActor subclasses into AngelScript, Blueprint, or C++ origins and reports per-module counts.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses = UClass::GetAllSubclassesOf(AActor::StaticClass());

int32 AngelScriptCount = 0;
int32 BlueprintCount = 0;
int32 NativeCppCount = 0;

TMap<FString, int32> ModuleCounts;
FJsonArray AngelScriptActors;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ModuleName = Cls.GetScriptModuleName();
	FString SourcePath = Cls.GetSourceFilePath();

	if (!ModuleName.IsEmpty())
	{
		AngelScriptCount += 1;
		int32 Count = 0;
		ModuleCounts.Find(ModuleName, Count);
		ModuleCounts.Add(ModuleName, Count + 1);

		FJsonObject Entry;
		Entry.SetStringField("className", Cls.GetName().ToString());
		Entry.SetStringField("moduleName", ModuleName);
		Entry.SetStringField("sourceFile", SourcePath);
		AngelScriptActors.AddObject(Entry);
	}
	else if (Cls.GetName().ToString().EndsWith("_C"))
	{
		BlueprintCount += 1;
	}
	else
	{
		NativeCppCount += 1;
	}
}

FJsonObject ModuleSummary;
TArray<FString> ModuleCounts_Keys;
ModuleCounts.GetKeys(ModuleCounts_Keys);
for (int32 ModuleCounts_Idx = 0; ModuleCounts_Idx < ModuleCounts_Keys.Num(); ++ModuleCounts_Idx)
{
	FString MapKey = ModuleCounts_Keys[ModuleCounts_Idx];
	int32 MapValue = 0;
	ModuleCounts.Find(MapKey, MapValue);
	ModuleSummary.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("totalActorClasses", ActorClasses.Num());
Report.SetNumberField("angelScriptCount", AngelScriptCount);
Report.SetNumberField("blueprintCount", BlueprintCount);
Report.SetNumberField("nativeCppCount", NativeCppCount);
Report.SetObjectField("angelScriptModuleBreakdown", ModuleSummary);
Report.SetArrayField("angelScriptActors", AngelScriptActors);

UE_LOGFMT(LogAngelscript, Log, "Actor class origins: AS={}, BP={}, C++={} (Total={}).", AngelScriptCount, BlueprintCount, NativeCppCount, ActorClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
