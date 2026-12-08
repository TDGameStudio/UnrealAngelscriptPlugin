/**
 * @version v1
 * @summary Compares active rendering and effects console variable values across Low through Cinematic scalability tiers and restores the baseline tier.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * compare-cvar-snapshots-across-scalability-tiers
 */
/**
 * @begin compare-cvar-snapshots-across-scalability-tiers
 * @summary Sweeps sg.* scalability tiers 0 through 4, records watched CVar values at each tier, and restores the original quality level.
 * @topic CodeMode
 */
TArray<FString> WatchedCVars;
WatchedCVars.Add("r.ShadowQuality");
WatchedCVars.Add("r.PostProcessAAQuality");
WatchedCVars.Add("r.ViewDistanceScale");
WatchedCVars.Add("r.Foliage.DensityScale");
WatchedCVars.Add("fx.Niagara.QualityLevel");
WatchedCVars.Add("r.GlobalIllumination.Quality");
WatchedCVars.Add("r.ReflectionMethod");

TArray<FString> TierNames;
TierNames.Add("Low");
TierNames.Add("Medium");
TierNames.Add("High");
TierNames.Add("Epic");
TierNames.Add("Cinematic");

FConsoleVariable ShadowGroup("sg.ShadowQuality");
FConsoleVariable EffectsGroup("sg.EffectsQuality");
FConsoleVariable ViewDistGroup("sg.ViewDistanceQuality");
int32 OriginalShadowTier = ShadowGroup.IsValid() ? ShadowGroup.GetInt() : 3;
int32 OriginalEffectsTier = EffectsGroup.IsValid() ? EffectsGroup.GetInt() : 3;
int32 OriginalViewDistTier = ViewDistGroup.IsValid() ? ViewDistGroup.GetInt() : 3;

FJsonArray TierSnapshots;
for (int32 Tier = 0; Tier < TierNames.Num(); ++Tier)
{
	if (ShadowGroup.IsValid()) { ShadowGroup.SetInt(Tier); }
	if (EffectsGroup.IsValid()) { EffectsGroup.SetInt(Tier); }
	if (ViewDistGroup.IsValid()) { ViewDistGroup.SetInt(Tier); }

	FJsonObject TierValues;
	for (int32 VarIdx = 0; VarIdx < WatchedCVars.Num(); ++VarIdx)
	{
		FConsoleVariableInfo Info;
		if (Console::FindCVar(WatchedCVars[VarIdx], Info))
		{
			TierValues.SetStringField(Info.Name, Info.StringValue);
		}
	}

	FJsonObject TierEntry;
	TierEntry.SetNumberField("tierIndex", Tier);
	TierEntry.SetStringField("tierName", TierNames[Tier]);
	TierEntry.SetObjectField("values", TierValues);
	TierSnapshots.AddObject(TierEntry);
}

if (ShadowGroup.IsValid()) { ShadowGroup.SetInt(OriginalShadowTier); }
if (EffectsGroup.IsValid()) { EffectsGroup.SetInt(OriginalEffectsTier); }
if (ViewDistGroup.IsValid()) { ViewDistGroup.SetInt(OriginalViewDistTier); }

FJsonObject Report;
Report.SetNumberField("tierCount", TierSnapshots.Num());
Report.SetNumberField("watchedCVarCount", WatchedCVars.Num());
Report.SetNumberField("restoredShadowTier", OriginalShadowTier);
Report.SetArrayField("tiers", TierSnapshots);

UE_LOGFMT(LogAngelscript, Log, "Compared {} CVars across {} scalability tiers and restored original tiers.", WatchedCVars.Num(), TierSnapshots.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
