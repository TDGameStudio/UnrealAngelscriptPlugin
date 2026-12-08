/**
 * @version v1
 * @summary Detects Runtime plugin modules that declare build or load dependencies on Editor, UncookedOnly, or DeveloperTool modules.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * detect-runtime-module-dependency-on-editor-modules
 */
/**
 * @begin detect-runtime-module-dependency-on-editor-modules
 * @summary Inspects plugin module dependency edges via PluginManager and flags illegal Runtime-to-Editor module references that break shipping builds.
 * @topic CodeMode
 */
TArray<FPluginModuleDescriptor> Modules;
PluginManager::GetAllEnabledModuleDescriptors(Modules);

TMap<FString, FString> ModuleTypes;
for (int32 i = 0; i < Modules.Num(); ++i)
{
	ModuleTypes.Add(Modules[i].ModuleName, Modules[i].ModuleType);
}

FJsonArray Violations;
int32 RuntimeModulesChecked = 0;

for (int32 i = 0; i < Modules.Num(); ++i)
{
	FPluginModuleDescriptor Mod = Modules[i];
	if (Mod.ModuleType != "Runtime" && Mod.ModuleType != "RuntimeNoCommandlet")
	{
		continue;
	}

	RuntimeModulesChecked += 1;
	TArray<FString> Deps;
	PluginManager::GetModuleDependencies(Mod.ModuleName, Deps);

	for (int32 d = 0; d < Deps.Num(); ++d)
	{
		FString DepName = Deps[d];
		if (!ModuleTypes.Contains(DepName))
		{
			continue;
		}
		FString DepType = ModuleTypes[DepName];
		if (DepType == "Editor" || DepType == "EditorNoCommandlet" || DepType == "UncookedOnly" || DepType == "DeveloperTool")
		{
			FJsonObject Viol;
			Viol.SetStringField("plugin", Mod.PluginName);
			Viol.SetStringField("runtimeModule", Mod.ModuleName);
			Viol.SetStringField("forbiddenDependency", DepName);
			Viol.SetStringField("dependencyType", DepType);
			Violations.AddObject(Viol);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Violations.Num() == 0);
Report.SetNumberField("runtimeModulesChecked", RuntimeModulesChecked);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Runtime modules depending on Editor/UncookedOnly modules.", Violations.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Checked {} Runtime modules for Editor module leaks: {} violations.", RuntimeModulesChecked, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
