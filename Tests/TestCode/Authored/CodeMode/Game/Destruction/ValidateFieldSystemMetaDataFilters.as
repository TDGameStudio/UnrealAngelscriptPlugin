/**
 * @version v1
 * @summary Audits Chaos FieldSystem metadata filters to catch broad Field_Object_All targets that needlessly evaluate static world geometry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosFieldSystem
 *
 * validate-field-system-meta-data-filters
 */
/**
 * @begin validate-field-system-meta-data-filters
 * @summary Inspects UFieldSystemMetaDataFilter settings on active field commands to flag overly broad state and object type masks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FieldSystem metadata filter audit.");
}

TArray<FChaosFieldFilterAuditEntry> FilterEntries;
ChaosFieldDebug::InspectActiveFieldMetadataFilters(World, FilterEntries);

int32 BroadFilterCount = 0;
int32 MissingFilterCount = 0;
FJsonArray FlaggedFilters;

for (int32 Idx = 0; Idx < FilterEntries.Num(); ++Idx)
{
	FChaosFieldFilterAuditEntry Entry = FilterEntries[Idx];
	bool bMissingFilter = !Entry.bHasMetadataFilter;
	bool bOverlyBroad = Entry.ObjectTypeName == "Field_Object_All" && Entry.StateTypeName == "Field_State_All";

	if (bMissingFilter)
	{
		MissingFilterCount++;
	}
	if (bOverlyBroad)
	{
		BroadFilterCount++;
	}

	if (bMissingFilter || bOverlyBroad)
	{
		FJsonObject Item;
		Item.SetStringField("ownerActor", Entry.OwnerActorLabel);
		Item.SetStringField("commandName", Entry.CommandName);
		Item.SetStringField("objectFilter", Entry.ObjectTypeName);
		Item.SetStringField("stateFilter", Entry.StateTypeName);
		Item.SetBoolField("missingMetadataFilter", bMissingFilter);
		FlaggedFilters.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("inspectedCommands", FilterEntries.Num());
Report.SetNumberField("missingFilterCount", MissingFilterCount);
Report.SetNumberField("broadFilterCount", BroadFilterCount);
Report.SetArrayField("flaggedFilters", FlaggedFilters);

if (FlaggedFilters.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos FieldSystem commands with missing or overly broad metadata filters.", FlaggedFilters.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} active FieldSystem commands use targeted metadata filters.", FilterEntries.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
