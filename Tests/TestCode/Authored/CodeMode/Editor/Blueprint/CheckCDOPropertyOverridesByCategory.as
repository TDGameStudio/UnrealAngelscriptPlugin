/**
 * @version v1
 * @summary Audits Blueprint CDO FProperty dumps filtered to Replication, Rendering, and Physics editor categories.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-cdo-property-overrides-by-category
 */
/**
 * @begin check-cdo-property-overrides-by-category
 * @summary Dumps Blueprint CDO properties to JSON and summarizes overrides grouped under Replication, Rendering, and Physics categories.
 * @topic CodeMode
 */
TArray<FString> AuditedCategories;
AuditedCategories.Add("Replication");
AuditedCategories.Add("Rendering");
AuditedCategories.Add("Physics");

TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray CategoryReports;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	UObject CDO = ActorCDOs[Index];
	if (CDO == nullptr)
	{
		continue;
	}

	FString ClassPath = CDO.GetClass().GetPathName();
	if (!ClassPath.StartsWith("/Game/Characters/"))
	{
		continue;
	}

	FString DumpJson;
	if (!Reflection::DumpObjectPropertiesToJson(CDO, AuditedCategories, true, DumpJson))
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("classPath", ClassPath);
	Entry.SetStringField("filteredDumpJson", DumpJson);
	CategoryReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("characterBlueprintsAudited", CategoryReports.Num());
Report.SetArrayField("categoryReports", CategoryReports);

UE_LOGFMT(LogAngelscript, Log, "Collected Replication, Rendering, and Physics CDO property dumps for {} character Blueprints.", CategoryReports.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
