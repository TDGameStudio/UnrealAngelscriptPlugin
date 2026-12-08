/**
 * @version v1
 * @summary Audits spawned UAttributeSet instances per UAbilitySystemComponent for duplicate set registrations and runaway aggregator modifier chains.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:GAS
 *
 * check-gas-attr-set-duplicate-registration-mods
 */
/**
 * @begin check-gas-attr-set-duplicate-registration-mods
 * @summary Checks UAbilitySystemComponent::GetSpawnedAttributes() for duplicate UAttributeSet classes and flags attributes with extreme modifier counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GAS AttributeSet audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray DuplicateSets;
FJsonArray HeavyAggregatorChains;
int32 InspectedASCs = 0;
int32 HeavyModifierThreshold = 25;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAbilitySystemComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 c = 0; c < Comps.Num(); ++c)
	{
		UAbilitySystemComponent ASC = Comps[c];
		if (ASC == nullptr)
		{
			continue;
		}

		InspectedASCs++;
		TArray<FString> SetClassNames;
		GASDebug::GetSpawnedAttributeSetClasses(ASC, SetClassNames);
		TMap<FString, int32> ClassCounts;
		for (int32 s = 0; s < SetClassNames.Num(); ++s)
		{
			FString Cls = SetClassNames[s];
			if (ClassCounts.Contains(Cls))
			{
				ClassCounts[Cls] = ClassCounts[Cls] + 1;
			}
			else
			{
				ClassCounts.Add(Cls, 1);
			}
		}

		for (auto& __Pair : ClassCounts)
		{
			auto ClsName = __Pair.Key;
			auto Count = __Pair.Value;
			if (Count > 1)
			{
				FJsonObject Dup;
				Dup.SetStringField("actor", Actor.GetActorNameOrLabel());
				Dup.SetStringField("attributeSetClass", ClsName);
				Dup.SetNumberField("instanceCount", Count);
				DuplicateSets.AddObject(Dup);
			}
		}

		TArray<FString> AggAttrNames;
		TArray<int32> ActiveModCounts;
		GASDebug::DumpAttributeAggregatorCounts(ASC, AggAttrNames, ActiveModCounts);
		for (int32 m = 0; m < AggAttrNames.Num(); ++m)
		{
			if (ActiveModCounts[m] >= HeavyModifierThreshold)
			{
				FJsonObject Heavy;
				Heavy.SetStringField("actor", Actor.GetActorNameOrLabel());
				Heavy.SetStringField("attribute", AggAttrNames[m]);
				Heavy.SetNumberField("activeModifierCount", ActiveModCounts[m]);
				HeavyAggregatorChains.AddObject(Heavy);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedASCs", InspectedASCs);
Report.SetNumberField("duplicateAttributeSetCount", DuplicateSets.Num());
Report.SetNumberField("heavyAggregatorChainCount", HeavyAggregatorChains.Num());
Report.SetArrayField("duplicateAttributeSets", DuplicateSets);
Report.SetArrayField("heavyAggregatorChains", HeavyAggregatorChains);

UE_LOGFMT(LogAngelscript, Log, "GAS AttributeSet audit in {}: {} ASCs; {} duplicate AttributeSet registrations, {} attributes with >= {} modifiers.", World.GetName(), InspectedASCs, DuplicateSets.Num(), HeavyAggregatorChains.Num(), HeavyModifierThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
