/**
 * @version v1
 * @summary Audits UMassLODSubsystem crowd entity counts across High, Medium, Low, and Off LOD tiers against frame budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassCrowd
 *
 * inspect-mass-lod-tier-distribution
 */
/**
 * @begin inspect-mass-lod-tier-distribution
 * @summary Queries UMassLODSubsystem tier populations and flags worlds exceeding High or Medium crowd LOD caps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass LOD tier distribution audit.");
}

UMassLODSubsystem LODSubsystem = MassCrowdDebug::GetLODSubsystem(World);
if (LODSubsystem == nullptr)
{
	Throw("UMassLODSubsystem is not initialized in the current world.");
}

FMassLODDistributionStats Dist = MassCrowdDebug::GetLODDistribution(LODSubsystem);

const int32 HighTierBudget = 120;
const int32 MediumTierBudget = 400;
int32 TotalCrowd = Dist.HighCount + Dist.MediumCount + Dist.LowCount + Dist.OffCount;

bool bHighOverBudget = Dist.HighCount > HighTierBudget;
bool bMediumOverBudget = Dist.MediumCount > MediumTierBudget;

if (bHighOverBudget)
{
	Warning(f"Mass LOD High tier has {Dist.HighCount} entities (budget {HighTierBudget}).");
}
if (bMediumOverBudget)
{
	Warning(f"Mass LOD Medium tier has {Dist.MediumCount} entities (budget {MediumTierBudget}).");
}

FJsonObject Report;
Report.SetNumberField("highLODCount", Dist.HighCount);
Report.SetNumberField("mediumLODCount", Dist.MediumCount);
Report.SetNumberField("lowLODCount", Dist.LowCount);
Report.SetNumberField("offLODCount", Dist.OffCount);
Report.SetNumberField("totalEntities", TotalCrowd);
Report.SetBoolField("highOverBudget", bHighOverBudget);
Report.SetBoolField("mediumOverBudget", bMediumOverBudget);

Log(f"Mass LOD distribution: High={Dist.HighCount}, Med={Dist.MediumCount}, Low={Dist.LowCount}, Off={Dist.OffCount}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
