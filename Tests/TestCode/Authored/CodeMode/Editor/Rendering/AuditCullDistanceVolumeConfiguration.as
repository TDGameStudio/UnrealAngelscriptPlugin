/**
 * @version v1
 * @summary Audits CullDistanceVolume actors for disabled states or empty CullDistances pair tables.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Cap:FPropertyBridge
 *
 * audit-cull-distance-volume-configuration
 */
/**
 * @begin audit-cull-distance-volume-configuration
 * @summary Inspects CullDistanceVolume bEnabled and CullDistances table text via FPropertyBridge to detect inert culling volumes.
 * @topic CodeMode
 */
TArray<ACullDistanceVolume> CullVolumes;
GetAllActorsOfClass(CullVolumes);

int32 DisabledCount = 0;
int32 EmptyTableCount = 0;
FJsonArray VolumeSummaries;

for (int32 Index = 0; Index < CullVolumes.Num(); ++Index)
{
	ACullDistanceVolume Vol = CullVolumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}

	FString EnabledText = Reflection::GetEditorPropertyText(Vol, "bEnabled");
	FString PairsText = Reflection::GetEditorPropertyText(Vol, "CullDistances");

	bool bDisabled = EnabledText == "False";
	bool bEmptyTable = PairsText.IsEmpty() || PairsText == "()";

	if (bDisabled)
	{
		DisabledCount += 1;
	}
	if (bEmptyTable)
	{
		EmptyTableCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Vol.GetActorNameOrLabel());
	Entry.SetStringField("enabled", EnabledText);
	Entry.SetBoolField("emptyCullTable", bEmptyTable);
	Entry.SetStringField("cullDistancesRaw", PairsText);
	VolumeSummaries.AddObject(Entry);
}

Log(f"Audited {CullVolumes.Num()} CullDistanceVolumes: disabled={DisabledCount}, emptyTables={EmptyTableCount}.");

FJsonObject Report;
Report.SetNumberField("totalCullDistanceVolumes", CullVolumes.Num());
Report.SetNumberField("disabledCount", DisabledCount);
Report.SetNumberField("emptyTableCount", EmptyTableCount);
Report.SetArrayField("volumes", VolumeSummaries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
