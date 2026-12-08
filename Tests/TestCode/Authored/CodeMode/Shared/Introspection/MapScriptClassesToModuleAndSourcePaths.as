/**
 * @version v1
 * @summary Maps AngelScript-backed UClasses to their owning script module and source file paths using GetScriptModuleName and GetClassSourceFilePath.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * map-script-classes-to-module-and-source-paths
 */
/**
 * @begin map-script-classes-to-module-and-source-paths
 * @summary Scans UClass::GetAllClasses, extracts script module and source file provenance, and flags script classes missing source paths.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 ScriptClassCount = 0;
int32 MissingSourcePathCount = 0;
TMap<FString, int32> ModuleClassCounts;
FJsonArray SampleMappings;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ModuleName = AngelscriptReflection::GetScriptModuleName(Cls);
	if (ModuleName.IsEmpty())
	{
		continue;
	}

	ScriptClassCount += 1;
	FString SourcePath = AngelscriptReflection::GetClassSourceFilePath(Cls);
	if (SourcePath.IsEmpty())
	{
		MissingSourcePathCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Script class {} in module {} has no recorded source file path.", Cls.GetName(), ModuleName);
	}

	int32 Prev = ModuleClassCounts.Contains(ModuleName) ? ModuleClassCounts[ModuleName] : 0;
	ModuleClassCounts.Add(ModuleName, Prev + 1);

	if (SampleMappings.Num() < 40)
	{
		FJsonObject Item;
		Item.SetStringField("className", Cls.GetName());
		Item.SetStringField("moduleName", ModuleName);
		Item.SetStringField("sourceFilePath", SourcePath);
		SampleMappings.AddObject(Item);
	}
}

FJsonArray ModuleSummary;
for (auto& __Pair : ModuleClassCounts)
{
	auto ModName = __Pair.Key;
	auto Count = __Pair.Value;
	if (ModuleSummary.Num() < 50)
	{
		FJsonObject Bucket;
		Bucket.SetStringField("moduleName", ModName);
		Bucket.SetNumberField("classCount", Count);
		ModuleSummary.AddObject(Bucket);
	}
}

FJsonObject Report;
Report.SetNumberField("totalClassesScanned", AllClasses.Num());
Report.SetNumberField("scriptClassCount", ScriptClassCount);
Report.SetNumberField("uniqueScriptModules", ModuleClassCounts.Num());
Report.SetNumberField("missingSourcePathCount", MissingSourcePathCount);
Report.SetArrayField("moduleSummary", ModuleSummary);
Report.SetArrayField("sampleMappings", SampleMappings);

UE_LOGFMT(LogAngelscript, Log, "Mapped {} AngelScript classes across {} modules ({} missing source paths).", ScriptClassCount, ModuleClassCounts.Num(), MissingSourcePathCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
