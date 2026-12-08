/**
 * @version v1
 * @summary Diagnoses AngelScript hot-reload module revision drift and reports modules with pending compile errors or stale bytecode generations.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * diagnose-hot-reload-module-revision-drift
 */
/**
 * @begin diagnose-hot-reload-module-revision-drift
 * @summary Inspects loaded AngelScript module reload generations and last compile status via AngelscriptToolset to surface hot-reload drift.
 * @topic CodeMode
 */
TArray<FAngelscriptModuleDiagnostic> Modules;
AngelscriptToolset::GetLoadedModuleDiagnostics(Modules);

int32 MaxGeneration = 0;
for (int32 Index = 0; Index < Modules.Num(); ++Index)
{
	if (Modules[Index].ReloadGeneration > MaxGeneration)
	{
		MaxGeneration = Modules[Index].ReloadGeneration;
	}
}

int32 ErrorModuleCount = 0;
int32 DriftedModuleCount = 0;
FJsonArray FlaggedModules;

for (int32 Index = 0; Index < Modules.Num(); ++Index)
{
	FAngelscriptModuleDiagnostic Mod = Modules[Index];
	bool bHasCompileError = !Mod.LastErrorMessage.IsEmpty();
	bool bHasDrift = Mod.bModifiedOnDisk && Mod.ReloadGeneration < MaxGeneration;

	if (bHasCompileError)
	{
		ErrorModuleCount += 1;
	}
	if (bHasDrift)
	{
		DriftedModuleCount += 1;
	}

	if ((bHasCompileError || bHasDrift) && FlaggedModules.Num() < 100)
	{
		FJsonObject Entry;
		Entry.SetStringField("moduleName", Mod.ModuleName);
		Entry.SetNumberField("reloadGeneration", Mod.ReloadGeneration);
		Entry.SetBoolField("modifiedOnDisk", Mod.bModifiedOnDisk);
		Entry.SetStringField("lastError", Mod.LastErrorMessage);
		FlaggedModules.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Module {} hot-reload issue (gen={}, modified={}).", Mod.ModuleName, Mod.ReloadGeneration, Mod.bModifiedOnDisk);
	}
}

FJsonObject Report;
Report.SetNumberField("loadedModules", Modules.Num());
Report.SetNumberField("maxReloadGeneration", MaxGeneration);
Report.SetNumberField("errorModules", ErrorModuleCount);
Report.SetNumberField("driftedModules", DriftedModuleCount);
Report.SetArrayField("flaggedModules", FlaggedModules);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} AngelScript modules (maxGen={}, errors={}, drifted={}).", Modules.Num(), MaxGeneration, ErrorModuleCount, DriftedModuleCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
