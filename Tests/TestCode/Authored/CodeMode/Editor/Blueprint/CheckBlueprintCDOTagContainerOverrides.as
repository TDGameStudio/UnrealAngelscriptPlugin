/**
 * @version v1
 * @summary Audits enemy Blueprint CDOs to verify that GameplayTagContainer properties specify valid faction and archetype tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-blueprint-cdo-tag-container-overrides
 */
/**
 * @begin check-blueprint-cdo-tag-container-overrides
 * @summary Inspects DefaultGameplayTags CDO text on /Game/Enemies Blueprints to flag missing faction or archetype GameplayTag assignments.
 * @topic CodeMode
 */
TArray<UObject> PawnCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(APawn::StaticClass(), PawnCDOs);

FJsonArray MissingTags;
int32 AuditedEnemies = 0;

for (int32 Index = 0; Index < PawnCDOs.Num(); ++Index)
{
	UObject CDO = PawnCDOs[Index];
	if (CDO == nullptr)
	{
		continue;
	}

	FString ClassPath = CDO.GetClass().GetPathName();
	if (!ClassPath.StartsWith("/Game/Enemies/"))
	{
		continue;
	}

	AuditedEnemies += 1;
	FString TagText;
	bool bFoundProp = CodeMode::Reflection::GetPropertyText(CDO, FName("DefaultGameplayTags"), TagText);
	bool bHasFactionTag = bFoundProp && TagText.Contains("Faction.");
	bool bHasArchetypeTag = bFoundProp && TagText.Contains("Archetype.");

	if (!bFoundProp || !bHasFactionTag || !bHasArchetypeTag)
	{
		FJsonObject Item;
		Item.SetStringField("classPath", ClassPath);
		Item.SetBoolField("propertyExists", bFoundProp);
		Item.SetBoolField("hasFactionTag", bHasFactionTag);
		Item.SetBoolField("hasArchetypeTag", bHasArchetypeTag);
		Item.SetStringField("rawTagText", TagText);
		MissingTags.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedEnemyBlueprints", AuditedEnemies);
Report.SetNumberField("missingTagCount", MissingTags.Num());
Report.SetArrayField("missingTags", MissingTags);

UE_LOGFMT(LogAngelscript, Log, "Audited {} enemy Blueprint CDOs; {} are missing required Faction or Archetype GameplayTags.", AuditedEnemies, MissingTags.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
