/**
 * @version v1
 * @summary Audits USmartObjectDefinition assets for slots missing USmartObjectBehaviorDefinition entries and null default behavior definitions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjectInspect
 *
 * check-so-missing-behavior-definitions
 */
/**
 * @begin check-so-missing-behavior-definitions
 * @summary Verifies that every enabled slot in all USmartObjectDefinition assets under /Game resolves at least one valid USmartObjectBehaviorDefinition via slot overrides or DefaultBehaviorDefinitions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedDefs = 0;
int32 MissingBehaviorSlotCount = 0;
int32 NullBehaviorEntryCount = 0;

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
	int32 ValidDefaultBehaviors = 0;
	int32 NullDefaultBehaviors = 0;
	SmartObjectAudit::CountDefaultBehaviorDefinitions(Def, ValidDefaultBehaviors, NullDefaultBehaviors);

	if (NullDefaultBehaviors > 0)
	{
		NullBehaviorEntryCount += NullDefaultBehaviors;
		FJsonObject Item;
		Item.SetStringField("definitionPath", Def.GetPathName());
		Item.SetNumberField("slotIndex", -1);
		Item.SetNumberField("nullEntryCount", NullDefaultBehaviors);
		Item.SetStringField("issue", "NullDefaultBehaviorDefinition");
		Issues.AddObject(Item);
	}

	int32 SlotCount = SmartObjectAudit::GetSlotCount(Def);
	for (int32 SIdx = 0; SIdx < SlotCount; ++SIdx)
	{
		int32 ValidSlotBehaviors = 0;
		int32 NullSlotBehaviors = 0;
		SmartObjectAudit::CountSlotBehaviorDefinitions(Def, SIdx, ValidSlotBehaviors, NullSlotBehaviors);

		if (NullSlotBehaviors > 0)
		{
			NullBehaviorEntryCount += NullSlotBehaviors;
			FJsonObject Item;
			Item.SetStringField("definitionPath", Def.GetPathName());
			Item.SetNumberField("slotIndex", SIdx);
			Item.SetNumberField("nullEntryCount", NullSlotBehaviors);
			Item.SetStringField("issue", "NullSlotBehaviorDefinition");
			Issues.AddObject(Item);
		}

		if (ValidSlotBehaviors == 0 && ValidDefaultBehaviors == 0)
		{
			MissingBehaviorSlotCount += 1;
			FJsonObject Item;
			Item.SetStringField("definitionPath", Def.GetPathName());
			Item.SetNumberField("slotIndex", SIdx);
			Item.SetStringField("issue", "SlotHasNoBehaviorDefinition");
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDefinitions", ScannedDefs);
Report.SetNumberField("missingBehaviorSlotCount", MissingBehaviorSlotCount);
Report.SetNumberField("nullBehaviorEntryCount", NullBehaviorEntryCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} SmartObject slots with no behavior definition and {} null behavior entries across {} definitions.", MissingBehaviorSlotCount, NullBehaviorEntryCount, ScannedDefs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} USmartObjectDefinition assets provide valid USmartObjectBehaviorDefinition entries for every slot.", ScannedDefs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
