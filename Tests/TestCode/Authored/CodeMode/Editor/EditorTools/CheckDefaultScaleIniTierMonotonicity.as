/**
 * @version v1
 * @summary Audits DefaultScalability.ini quality tiers from Low to Epic to verify numeric CVar budgets increase monotonically without tier inversions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-default-scale-ini-tier-monotonicity
 */
/**
 * @begin check-default-scale-ini-tier-monotonicity
 * @summary Compares scalar CVar thresholds across scalability tiers 0 through 3 in DefaultScalability.ini and reports inverted quality steps.
 * @topic CodeMode
 */
TArray<FString> Groups;
Groups.Add("ViewDistanceQuality");
Groups.Add("ShadowQuality");
Groups.Add("GlobalIlluminationQuality");
Groups.Add("FoliageQuality");
Groups.Add("EffectsQuality");

TArray<FString> KeyCVars;
KeyCVars.Add("r.ViewDistanceScale");
KeyCVars.Add("r.Shadow.MaxResolution");
KeyCVars.Add("r.Lumen.DiffuseIndirect.Allow");
KeyCVars.Add("foliage.DensityScale");
KeyCVars.Add("fx.MaxCPUParticlesPerEmitter");

FJsonArray Inversions;
FJsonArray GroupSummaries;
int32 CheckedPairs = 0;

for (int32 GroupIdx = 0; GroupIdx < Groups.Num(); ++GroupIdx)
{
	FString GroupName = Groups[GroupIdx];
	FString CVarName = KeyCVars[GroupIdx];
	float32 PrevVal = -1.0f;
	bool bHasPrev = false;
	int32 PopulatedTiers = 0;

	for (int32 Tier = 0; Tier <= 3; ++Tier)
	{
		FString Section = FString::Format("{}@{}", GroupName, Tier);
		float32 TierVal = 0.0f;
		if (Config::GetFloat(Section, CVarName, TierVal, "DefaultScalability.ini"))
		{
			PopulatedTiers += 1;
			if (bHasPrev)
			{
				CheckedPairs += 1;
				if (TierVal < PrevVal)
				{
					FJsonObject Inv;
					Inv.SetStringField("group", GroupName);
					Inv.SetStringField("cvar", CVarName);
					Inv.SetNumberField("lowerTier", Tier - 1);
					Inv.SetNumberField("higherTier", Tier);
					Inv.SetNumberField("lowerValue", PrevVal);
					Inv.SetNumberField("higherValue", TierVal);
					Inversions.AddObject(Inv);
				}
			}
			PrevVal = TierVal;
			bHasPrev = true;
		}
	}

	FJsonObject Summary;
	Summary.SetStringField("group", GroupName);
	Summary.SetStringField("cvar", CVarName);
	Summary.SetNumberField("populatedTiers", PopulatedTiers);
	GroupSummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetBoolField("passed", Inversions.Num() == 0);
Report.SetNumberField("checkedTierTransitions", CheckedPairs);
Report.SetNumberField("inversionCount", Inversions.Num());
Report.SetArrayField("inversions", Inversions);
Report.SetArrayField("groups", GroupSummaries);

UE_LOGFMT(LogAngelscript, Log, "Audited DefaultScalability.ini monotonicity across {} groups: {} inversions.", Groups.Num(), Inversions.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
