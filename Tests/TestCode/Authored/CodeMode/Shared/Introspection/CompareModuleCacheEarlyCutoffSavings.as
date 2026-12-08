/**
 * @version v1
 * @summary Measures ModuleCache early-cutoff savings by inspecting ExportedInterfaceHash stability across cached AngelScript modules.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ModuleCache
 *
 * compare-module-cache-early-cutoff-savings
 */
/**
 * @begin compare-module-cache-early-cutoff-savings
 * @summary Iterates ModuleCache per-module entries from UAngelscriptCompileToolset to quantify early-cutoff hits versus full invalidations.
 * @topic CodeMode
 */
TArray<FAngelscriptModuleCacheEntryStatus> Entries;
UAngelscriptCompileToolset::GetModuleCacheEntries(Entries);

int32 DirectHitCount = 0;
int32 EarlyCutoffCount = 0;
int32 RecompiledCount = 0;
int32 InterfaceChangedCount = 0;
FJsonArray InterfaceBreakingModules;

for (int32 Index = 0; Index < Entries.Num(); ++Index)
{
	FAngelscriptModuleCacheEntryStatus Entry = Entries[Index];
	if (Entry.Disposition == "Hit")
	{
		DirectHitCount += 1;
	}
	else if (Entry.Disposition == "EarlyCutoffHit")
	{
		EarlyCutoffCount += 1;
	}
	else
	{
		RecompiledCount += 1;
		if (Entry.bExportedInterfaceChanged)
		{
			InterfaceChangedCount += 1;
			if (InterfaceBreakingModules.Num() < 30)
			{
				FJsonObject ModObj;
				ModObj.SetStringField("moduleName", Entry.ModuleName);
				ModObj.SetStringField("interfaceHashHex", Entry.ExportedInterfaceHashHex);
				ModObj.SetNumberField("dependentCount", Entry.DependentModuleCount);
				InterfaceBreakingModules.AddObject(ModObj);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalModules", Entries.Num());
Report.SetNumberField("directHits", DirectHitCount);
Report.SetNumberField("earlyCutoffHits", EarlyCutoffCount);
Report.SetNumberField("recompiledModules", RecompiledCount);
Report.SetNumberField("interfaceChangedModules", InterfaceChangedCount);
Report.SetArrayField("interfaceBreakingModules", InterfaceBreakingModules);

UE_LOGFMT(LogAngelscript, Log, "ModuleCache early-cutoff analysis: {} direct hits, {} early-cutoff hits, {} recompiled ({} interface changes).", DirectHitCount, EarlyCutoffCount, RecompiledCount, InterfaceChangedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
