/**
 * @version v1
 * @summary Audits USmartObjectDefinition slot entrance and exit annotations for missing entry points or excessive entrance offset distances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjectInspect
 *
 * check-so-slot-annotation-entrance-clearance
 */
/**
 * @begin check-so-slot-annotation-entrance-clearance
 * @summary Inspects FSmartObjectSlotEntranceAnnotation entries across all USmartObjectDefinition slots to flag missing entry/exit annotations or offsets exceeding 300cm.
 * @topic CodeMode
 */
float32 MaxEntranceOffsetCm = 300.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedDefs = 0;
int32 SlotsWithoutEntranceCount = 0;
int32 ExcessiveOffsetCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("SmartObjectDefinition"))
	{
		continue;
	}

	USmartObjectDefinition Def = Cast<USmartObjectDefinition>(Assets[Index].GetAsset());
	if (Def == nullptr)
	{
		continue;
	}

	ScannedDefs += 1;
	int32 SlotCount = SmartObjectAudit::GetSlotCount(Def);
	for (int32 SIdx = 0; SIdx < SlotCount; ++SIdx)
	{
		int32 EntranceCount = 0;
		int32 ExitCount = 0;
		float32 MaxOffsetFoundCm = 0.0f;
		SmartObjectAudit::InspectSlotEntranceAnnotations(Def, SIdx, EntranceCount, ExitCount, MaxOffsetFoundCm);

		if (EntranceCount == 0 || ExitCount == 0)
		{
			SlotsWithoutEntranceCount += 1;
			FJsonObject Item;
			Item.SetStringField("definitionPath", Def.GetPathName());
			Item.SetNumberField("slotIndex", SIdx);
			Item.SetNumberField("entranceCount", EntranceCount);
			Item.SetNumberField("exitCount", ExitCount);
			Item.SetStringField("issue", "MissingEntryOrExitAnnotation");
			Issues.AddObject(Item);
		}

		if (MaxOffsetFoundCm > MaxEntranceOffsetCm)
		{
			ExcessiveOffsetCount += 1;
			FJsonObject Item;
			Item.SetStringField("definitionPath", Def.GetPathName());
			Item.SetNumberField("slotIndex", SIdx);
			Item.SetNumberField("maxEntranceOffsetCm", MaxOffsetFoundCm);
			Item.SetStringField("issue", "ExcessiveEntranceOffsetDistance");
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDefinitions", ScannedDefs);
Report.SetNumberField("maxEntranceOffsetCm", MaxEntranceOffsetCm);
Report.SetNumberField("slotsWithoutEntranceOrExitCount", SlotsWithoutEntranceCount);
Report.SetNumberField("excessiveOffsetCount", ExcessiveOffsetCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} SmartObject slot annotation issues ({} missing entry/exit, {} > {}cm offset).", Issues.Num(), SlotsWithoutEntranceCount, ExcessiveOffsetCount, MaxEntranceOffsetCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All slots across {} USmartObjectDefinition assets have valid entry/exit annotations within {}cm.", ScannedDefs, MaxEntranceOffsetCm);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
