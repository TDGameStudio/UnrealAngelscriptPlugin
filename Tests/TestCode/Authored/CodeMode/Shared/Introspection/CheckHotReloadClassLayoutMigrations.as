/**
 * @version v1
 * @summary Audits HotReload class layout patch outcomes via UAngelscriptCompileToolset to surface classes blocked from in-place instance migration.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 * @topic Cap:ClangAutoBind
 *
 * check-hot-reload-class-layout-migrations
 */
/**
 * @begin check-hot-reload-class-layout-migrations
 * @summary Inspects UAngelscriptCompileToolset::GetHotReloadLayoutPatches to distinguish clean in-place patches from incompatible property layout changes.
 * @topic CodeMode
 */
TArray<FAngelscriptHotReloadLayoutPatch> Patches;
UAngelscriptCompileToolset::GetHotReloadLayoutPatches(Patches);

int32 InPlaceCount = 0;
int32 ReinstancedCount = 0;
int32 FailedCount = 0;
int32 TotalMigratedInstances = 0;
FJsonArray ProblemClasses;

for (int32 Index = 0; Index < Patches.Num(); ++Index)
{
	FAngelscriptHotReloadLayoutPatch Patch = Patches[Index];
	TotalMigratedInstances += Patch.MigratedInstanceCount;

	if (Patch.MigrationMode == "InPlace")
	{
		InPlaceCount += 1;
	}
	else if (Patch.MigrationMode == "Reinstanced")
	{
		ReinstancedCount += 1;
	}
	else
	{
		FailedCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "HotReload layout migration failed for {}: {}.", Patch.ClassName, Patch.Reason);
		if (ProblemClasses.Num() < 40)
		{
			FJsonObject Item;
			Item.SetStringField("className", Patch.ClassName);
			Item.SetStringField("moduleName", Patch.ModuleName);
			Item.SetStringField("migrationMode", Patch.MigrationMode);
			Item.SetStringField("reason", Patch.Reason);
			Item.SetNumberField("affectedInstances", Patch.MigratedInstanceCount);
			ProblemClasses.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalPatchedClasses", Patches.Num());
Report.SetNumberField("inPlaceCount", InPlaceCount);
Report.SetNumberField("reinstancedCount", ReinstancedCount);
Report.SetNumberField("failedCount", FailedCount);
Report.SetNumberField("totalMigratedInstances", TotalMigratedInstances);
Report.SetArrayField("problemClasses", ProblemClasses);

UE_LOGFMT(LogAngelscript, Log, "HotReload layout audit: {} in-place, {} reinstanced, {} failed ({} instances migrated).", InPlaceCount, ReinstancedCount, FailedCount, TotalMigratedInstances);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
