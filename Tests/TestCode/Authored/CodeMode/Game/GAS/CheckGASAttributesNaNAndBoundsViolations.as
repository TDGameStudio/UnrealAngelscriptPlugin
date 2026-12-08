/**
 * @version v1
 * @summary Audits all GAS attributes across live UAbilitySystemComponent instances for NaN, infinity, negative vital stats, and Current exceeding Max.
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
 * check-gas-attributes-na-n-and-bounds-violations
 */
/**
 * @begin check-gas-attributes-na-n-and-bounds-violations
 * @summary Uses GASDebug::DumpAllAttributes across every UAbilitySystemComponent in the world to catch non-finite values, negative vitals, and unclamped current-vs-max pairs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GAS attribute bounds audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray NonFiniteAttrs;
FJsonArray NegativeVitals;
FJsonArray ClampingViolations;
int32 InspectedASCs = 0;
int32 InspectedAttributes = 0;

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
		TArray<FString> AttrNames;
		TArray<float32> BaseValues;
		TArray<float32> CurrentValues;
		GASDebug::DumpAllAttributes(ASC, AttrNames, BaseValues, CurrentValues);

		TMap<FString, float32> CurrentByName;
		for (int32 a = 0; a < AttrNames.Num(); ++a)
		{
			InspectedAttributes++;
			FString Name = AttrNames[a];
			float32 BaseVal = BaseValues[a];
			float32 CurVal = CurrentValues[a];

			if (!FMath::IsFinite(BaseVal) || !FMath::IsFinite(CurVal))
			{
				FJsonObject Bad;
				Bad.SetStringField("actor", Actor.GetActorNameOrLabel());
				Bad.SetStringField("attribute", Name);
				NonFiniteAttrs.AddObject(Bad);
				continue;
			}

			CurrentByName.Add(Name, CurVal);
			FString Lower = Name.ToLower();
			bool bIsVital = Lower.EndsWith(".health") || Lower.EndsWith(".mana") || Lower.EndsWith(".stamina") || Lower.EndsWith(".shield");
			if (bIsVital && CurVal < -0.001f)
			{
				FJsonObject Neg;
				Neg.SetStringField("actor", Actor.GetActorNameOrLabel());
				Neg.SetStringField("attribute", Name);
				Neg.SetNumberField("currentValue", CurVal);
				Neg.SetNumberField("baseValue", BaseVal);
				NegativeVitals.AddObject(Neg);
			}
		}

		for (auto& __Pair : CurrentByName)
		{
			auto AttrName = __Pair.Key;
			auto CurVal = __Pair.Value;
			int32 DotPos = AttrName.Find(".");
			if (DotPos <= 0)
			{
				continue;
			}

			FString SetPrefix = AttrName.Left(DotPos + 1);
			FString FieldOnly = AttrName.Mid(DotPos + 1);
			FString MaxAttrKey = FString::Format("{}Max{}", SetPrefix, FieldOnly);
			if (CurrentByName.Contains(MaxAttrKey))
			{
				float32 MaxVal = CurrentByName[MaxAttrKey];
				if (CurVal > MaxVal + 0.01f)
				{
					FJsonObject ClampIssue;
					ClampIssue.SetStringField("actor", Actor.GetActorNameOrLabel());
					ClampIssue.SetStringField("attribute", AttrName);
					ClampIssue.SetNumberField("currentValue", CurVal);
					ClampIssue.SetNumberField("maxValue", MaxVal);
					ClampingViolations.AddObject(ClampIssue);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedASCs", InspectedASCs);
Report.SetNumberField("inspectedAttributes", InspectedAttributes);
Report.SetNumberField("nonFiniteCount", NonFiniteAttrs.Num());
Report.SetNumberField("negativeVitalCount", NegativeVitals.Num());
Report.SetNumberField("clampingViolationCount", ClampingViolations.Num());
Report.SetArrayField("nonFiniteAttributes", NonFiniteAttrs);
Report.SetArrayField("negativeVitals", NegativeVitals);
Report.SetArrayField("clampingViolations", ClampingViolations);

UE_LOGFMT(LogAngelscript, Log, "GAS attribute audit in {}: {} attributes across {} ASCs; {} NaN/Inf, {} negative vitals, {} Current>Max.", World.GetName(), InspectedAttributes, InspectedASCs, NonFiniteAttrs.Num(), NegativeVitals.Num(), ClampingViolations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
