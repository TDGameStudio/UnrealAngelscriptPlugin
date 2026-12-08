/**
 * @version v1
 * @summary Audits UAIPerceptionComponent templates across AIController and Pawn Blueprints for empty SensesConfig, null sense configs, and blind affiliation filters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AIPerceptionInspect
 *
 * check-ai-perception-config-sense-asset-check
 */
/**
 * @begin check-ai-perception-config-sense-asset-check
 * @summary Scans SCS and CDO UAIPerceptionComponent templates on all Blueprints under /Game to detect empty sense lists, null UAISenseConfig slots, missing DominantSense, and all-false affiliation masks.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 InspectedComponents = 0;
int32 EmptySenseConfigCount = 0;
int32 NullSenseEntryCount = 0;
int32 BlindAffiliationCount = 0;
int32 MissingDominantSenseCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Assets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<UAIPerceptionComponent> PerceptionTemplates;
	AIPerceptionAudit::GetBlueprintPerceptionTemplates(BP, PerceptionTemplates);

	for (int32 PIdx = 0; PIdx < PerceptionTemplates.Num(); ++PIdx)
	{
		UAIPerceptionComponent Comp = PerceptionTemplates[PIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		InspectedComponents += 1;
		int32 ValidSenseCount = 0;
		int32 NullEntries = 0;
		int32 BlindAffiliations = 0;
		bool bHasDominantSense = false;
		AIPerceptionAudit::ValidateSenseConfigs(Comp, ValidSenseCount, NullEntries, BlindAffiliations, bHasDominantSense);

		if (ValidSenseCount == 0)
		{
			EmptySenseConfigCount += 1;
		}
		NullSenseEntryCount += NullEntries;
		BlindAffiliationCount += BlindAffiliations;
		if (ValidSenseCount > 0 && !bHasDominantSense)
		{
			MissingDominantSenseCount += 1;
		}

		if (ValidSenseCount == 0 || NullEntries > 0 || BlindAffiliations > 0 || (ValidSenseCount > 0 && !bHasDominantSense))
		{
			FJsonObject Item;
			Item.SetStringField("blueprintPath", BP.GetPathName());
			Item.SetStringField("componentName", Comp.GetName());
			Item.SetNumberField("validSenseCount", ValidSenseCount);
			Item.SetNumberField("nullSenseEntries", NullEntries);
			Item.SetNumberField("blindAffiliationSenses", BlindAffiliations);
			Item.SetBoolField("hasDominantSense", bHasDominantSense);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedPerceptionComponents", InspectedComponents);
Report.SetNumberField("emptySenseConfigCount", EmptySenseConfigCount);
Report.SetNumberField("nullSenseEntryCount", NullSenseEntryCount);
Report.SetNumberField("blindAffiliationCount", BlindAffiliationCount);
Report.SetNumberField("missingDominantSenseCount", MissingDominantSenseCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} of {} UAIPerceptionComponent templates with sense configuration defects.", Issues.Num(), InspectedComponents);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UAIPerceptionComponent templates across /Game Blueprints have valid sense configs.", InspectedComponents);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
