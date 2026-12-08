/**
 * @version v1
 * @summary Audits UAIPerceptionStimuliSourceComponent Blueprint templates for bAutoRegisterAsSource enabled with empty or duplicate sense arrays.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AIPerceptionInspect
 *
 * check-ai-percept-stimuli-auto-reg
 */
/**
 * @begin check-ai-percept-stimuli-auto-reg
 * @summary Scans all Actor Blueprints under /Game containing UAIPerceptionStimuliSourceComponent templates to flag empty RegisterAsSourceForSenses arrays, null entries, or duplicate senses.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 InspectedSources = 0;
int32 EmptySenseListCount = 0;
int32 NullOrDuplicateCount = 0;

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

	TArray<UAIPerceptionStimuliSourceComponent> SourceTemplates;
	AIPerceptionAudit::GetBlueprintStimuliSourceTemplates(BP, SourceTemplates);

	for (int32 SIdx = 0; SIdx < SourceTemplates.Num(); ++SIdx)
	{
		UAIPerceptionStimuliSourceComponent Source = SourceTemplates[SIdx];
		if (Source == nullptr)
		{
			continue;
		}

		InspectedSources += 1;
		bool bAutoRegister = false;
		TArray<FString> RegisteredSenseClasses;
		AIPerceptionAudit::InspectStimuliSourceTemplate(Source, bAutoRegister, RegisteredSenseClasses);

		int32 NullEntries = 0;
		int32 DuplicateEntries = 0;
		TMap<FString, int32> SenseCounts;

		for (int32 CIdx = 0; CIdx < RegisteredSenseClasses.Num(); ++CIdx)
		{
			FString SenseName = RegisteredSenseClasses[CIdx];
			if (SenseName.IsEmpty() || SenseName == "None")
			{
				NullEntries += 1;
				continue;
			}

			int32 Prev = 0;
			SenseCounts.Find(SenseName, Prev);
			if (Prev >= 1)
			{
				DuplicateEntries += 1;
			}
			SenseCounts.Add(SenseName, Prev + 1);
		}

		bool bEmptyAutoRegister = bAutoRegister && (RegisteredSenseClasses.Num() == 0);
		if (bEmptyAutoRegister)
		{
			EmptySenseListCount += 1;
		}
		if (NullEntries > 0 || DuplicateEntries > 0)
		{
			NullOrDuplicateCount += (NullEntries + DuplicateEntries);
		}

		if (bEmptyAutoRegister || NullEntries > 0 || DuplicateEntries > 0)
		{
			FJsonObject Item;
			Item.SetStringField("blueprintPath", BP.GetPathName());
			Item.SetStringField("componentName", Source.GetName());
			Item.SetBoolField("autoRegisterAsSource", bAutoRegister);
			Item.SetNumberField("registeredSenseCount", RegisteredSenseClasses.Num());
			Item.SetNumberField("nullEntries", NullEntries);
			Item.SetNumberField("duplicateEntries", DuplicateEntries);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedStimuliSources", InspectedSources);
Report.SetNumberField("emptyAutoRegisterCount", EmptySenseListCount);
Report.SetNumberField("nullOrDuplicateSenseCount", NullOrDuplicateCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} of {} UAIPerceptionStimuliSourceComponent templates with empty, null, or duplicate sense registrations.", Issues.Num(), InspectedSources);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UAIPerceptionStimuliSourceComponent templates have clean, deduplicated sense registration lists.", InspectedSources);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
