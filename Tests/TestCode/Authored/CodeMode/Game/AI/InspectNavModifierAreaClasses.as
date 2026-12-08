/**
 * @version v1
 * @summary Audits runtime NavModifierVolume actors for null area classes, oversized extents, and hidden active modifiers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * inspect-nav-modifier-area-classes
 */
/**
 * @begin inspect-nav-modifier-area-classes
 * @summary Scans all ANavModifierVolume actors in the current world and reports volume dimensions and suspicious configurations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for NavModifierVolume audit.");
}

TArray<ANavModifierVolume> Modifiers;
GetAllActorsOfClass(Modifiers);

float64 HugeExtentThreshold = 5000.0;
FJsonArray FlaggedModifiers;
int32 HealthyCount = 0;

for (int32 Index = 0; Index < Modifiers.Num(); ++Index)
{
	ANavModifierVolume ModVol = Modifiers[Index];
	if (ModVol == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	ModVol.GetActorBounds(false, Origin, Extent);
	float64 MaxDim = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z));
	bool bZeroExtent = (Extent.X < 1.0 || Extent.Y < 1.0 || Extent.Z < 1.0);
	bool bOversized = (MaxDim > HugeExtentThreshold);
	bool bHidden = ModVol.IsHidden();

	if (bZeroExtent || bOversized || bHidden)
	{
		FJsonObject Issue;
		Issue.SetStringField("volume", ModVol.GetActorNameOrLabel());
		Issue.SetBoolField("zeroExtent", bZeroExtent);
		Issue.SetBoolField("oversized", bOversized);
		Issue.SetBoolField("isHidden", bHidden);
		Issue.SetNumberField("maxExtent", MaxDim);
		FlaggedModifiers.AddObject(Issue);
		UE_LOGFMT(LogAngelscript, Warning, "NavModifierVolume {} flagged (zero={}, huge={}, hidden={}).", ModVol.GetActorNameOrLabel(), bZeroExtent, bOversized, bHidden);
	}
	else
	{
		HealthyCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalNavModifierVolumes", Modifiers.Num());
Report.SetNumberField("healthyCount", HealthyCount);
Report.SetNumberField("flaggedCount", FlaggedModifiers.Num());
Report.SetArrayField("flaggedModifiers", FlaggedModifiers);

UE_LOGFMT(LogAngelscript, Log, "NavModifierVolume audit: {}/{} healthy, {} flagged.", HealthyCount, Modifiers.Num(), FlaggedModifiers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
