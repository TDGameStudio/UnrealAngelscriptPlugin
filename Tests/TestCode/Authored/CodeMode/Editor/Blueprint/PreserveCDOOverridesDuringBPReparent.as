/**
 * @version v1
 * @summary Captures all non-default Blueprint CDO property overrides before reparenting and verifies value parity after replaying them onto the new parent CDO.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * preserve-cdo-overrides-during-bp-reparent
 */
/**
 * @begin preserve-cdo-overrides-during-bp-reparent
 * @summary Diffs Blueprint CDO properties against their archetype prior to reparenting, replays compatible overrides afterward, and flags dropped fields.
 * @topic CodeMode
 */
FString BlueprintPath = "/Game/Weapons/BP_RifleBase.BP_RifleBase";
FString NewParentPath = "/Script/AngelscriptCode.ASWeaponActorBase";

UBlueprint BP = Cast<UBlueprint>(StaticLoadObject(UBlueprint::StaticClass(), nullptr, BlueprintPath));
UClass NewParentClass = FindObject<UClass>(nullptr, NewParentPath);

FJsonArray RestoredList;
FJsonArray DroppedList;
bool bSuccess = false;

if (BP != nullptr && BP.GeneratedClass != nullptr && NewParentClass != nullptr)
{
	UObject PreCDO = BP.GeneratedClass.GetDefaultObject(false);
	TArray<FPropertyDiffEntry> PreDiffs;
	if (PreCDO != nullptr)
	{
		Reflection::DiffAgainstArchetype(PreCDO, PreDiffs);
	}

	TArray<FString> CapturedNames;
	TArray<FString> CapturedValues;
	for (int32 Idx = 0; Idx < PreDiffs.Num(); ++Idx)
	{
		CapturedNames.Add(PreDiffs[Idx].PropertyName);
		CapturedValues.Add(PreDiffs[Idx].CurrentValueText);
	}

	BP.Modify();
	BP.ParentClass = NewParentClass;
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	FKismetEditorUtilities::CompileBlueprint(BP);

	UObject PostCDO = BP.GeneratedClass != nullptr ? BP.GeneratedClass.GetDefaultObject(false) : nullptr;
	if (PostCDO != nullptr)
	{
		PostCDO.Modify();
		for (int32 CIdx = 0; CIdx < CapturedNames.Num(); ++CIdx)
		{
			FString PropName = CapturedNames[CIdx];
			FString PropVal = CapturedValues[CIdx];
			if (CodeMode::Reflection::SetPropertyText(PostCDO, PropName, PropVal))
			{
				FString VerifyVal;
				CodeMode::Reflection::GetPropertyText(PostCDO, PropName, VerifyVal);
				FJsonObject Item;
				Item.SetStringField("property", PropName);
				Item.SetBoolField("parityMatched", VerifyVal == PropVal);
				RestoredList.AddObject(Item);
			}
			else
			{
				FJsonObject Miss;
				Miss.SetStringField("property", PropName);
				Miss.SetStringField("lostValue", PropVal);
				DroppedList.AddObject(Miss);
			}
		}
		bSuccess = BP.Status != BS_Error;
	}
}

FJsonObject Report;
Report.SetStringField("blueprint", BlueprintPath);
Report.SetStringField("newParent", NewParentPath);
Report.SetBoolField("reparentSuccess", bSuccess);
Report.SetNumberField("restoredCount", RestoredList.Num());
Report.SetNumberField("droppedCount", DroppedList.Num());
Report.SetArrayField("restoredProperties", RestoredList);
Report.SetArrayField("droppedProperties", DroppedList);

UE_LOGFMT(LogAngelscript, Log, "Reparented {}: restored {} CDO overrides, {} incompatible properties dropped.", BlueprintPath, RestoredList.Num(), DroppedList.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
