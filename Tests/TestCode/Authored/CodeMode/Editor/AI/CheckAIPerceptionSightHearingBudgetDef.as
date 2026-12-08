/**
 * @version v1
 * @summary Audits UAISenseConfig_Sight and UAISenseConfig_Hearing defaults on Blueprint templates for inverted lose-sight radii, extreme ranges, and unbounded MaxAge.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AIPerceptionInspect
 *
 * check-ai-perception-sight-hearing-budget-def
 */
/**
 * @begin check-ai-perception-sight-hearing-budget-def
 * @summary Inspects SightRadius, LoseSightRadius, PeripheralVisionAngleDegrees, HearingRange, and MaxAge on all Blueprint UAIPerceptionComponent templates under /Game.
 * @topic CodeMode
 */
float32 MaxAllowedSightRadiusCm = 12000.0f;
float32 MaxAllowedHearingRangeCm = 15000.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Violations;
int32 InspectedComponents = 0;
int32 InvertedSightRadiiCount = 0;
int32 OverBudgetRangeCount = 0;
int32 InfiniteMaxAgeCount = 0;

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
		float32 SightRadius = 0.0f;
		float32 LoseSightRadius = 0.0f;
		float32 VisionAngleDeg = 0.0f;
		float32 SightMaxAge = 0.0f;
		if (AIPerceptionAudit::GetSightConfigDefaults(Comp, SightRadius, LoseSightRadius, VisionAngleDeg, SightMaxAge))
		{
			bool bInverted = LoseSightRadius < SightRadius;
			bool bTooFar = SightRadius > MaxAllowedSightRadiusCm || LoseSightRadius > MaxAllowedSightRadiusCm;
			bool bInfiniteAge = SightMaxAge <= 0.0f;

			if (bInverted || bTooFar || bInfiniteAge)
			{
				if (bInverted)
				{
					InvertedSightRadiiCount += 1;
				}
				if (bTooFar)
				{
					OverBudgetRangeCount += 1;
				}
				if (bInfiniteAge)
				{
					InfiniteMaxAgeCount += 1;
				}

				FJsonObject Item;
				Item.SetStringField("blueprintPath", BP.GetPathName());
				Item.SetStringField("senseType", "Sight");
				Item.SetNumberField("sightRadiusCm", SightRadius);
				Item.SetNumberField("loseSightRadiusCm", LoseSightRadius);
				Item.SetNumberField("visionAngleDeg", VisionAngleDeg);
				Item.SetNumberField("maxAgeSec", SightMaxAge);
				Item.SetBoolField("invertedLoseSightRadius", bInverted);
				Item.SetBoolField("exceedsRangeBudget", bTooFar);
				Item.SetBoolField("unboundedMaxAge", bInfiniteAge);
				Violations.AddObject(Item);
			}
		}

		float32 HearingRange = 0.0f;
		float32 HearingMaxAge = 0.0f;
		if (AIPerceptionAudit::GetHearingConfigDefaults(Comp, HearingRange, HearingMaxAge))
		{
			bool bTooFar = HearingRange > MaxAllowedHearingRangeCm;
			bool bInfiniteAge = HearingMaxAge <= 0.0f;
			if (bTooFar || bInfiniteAge)
			{
				if (bTooFar)
				{
					OverBudgetRangeCount += 1;
				}
				if (bInfiniteAge)
				{
					InfiniteMaxAgeCount += 1;
				}

				FJsonObject Item;
				Item.SetStringField("blueprintPath", BP.GetPathName());
				Item.SetStringField("senseType", "Hearing");
				Item.SetNumberField("hearingRangeCm", HearingRange);
				Item.SetNumberField("maxAgeSec", HearingMaxAge);
				Item.SetBoolField("exceedsRangeBudget", bTooFar);
				Item.SetBoolField("unboundedMaxAge", bInfiniteAge);
				Violations.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedPerceptionComponents", InspectedComponents);
Report.SetNumberField("invertedSightRadiiCount", InvertedSightRadiiCount);
Report.SetNumberField("overBudgetRangeCount", OverBudgetRangeCount);
Report.SetNumberField("infiniteMaxAgeCount", InfiniteMaxAgeCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} Sight/Hearing sense config issues across {} perception templates.", Violations.Num(), InspectedComponents);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} perception templates comply with Sight and Hearing radius and MaxAge budgets.", InspectedComponents);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
