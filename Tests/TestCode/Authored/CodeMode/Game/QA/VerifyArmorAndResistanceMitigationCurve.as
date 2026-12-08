/**
 * @version v1
 * @summary Audit live armor and elemental resistance mitigation math across characters to ensure effective reduction stays within valid diminishing-returns bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-armor-and-resistance-mitigation-curve
 */
/**
 * @begin verify-armor-and-resistance-mitigation-curve
 * @summary Computes effective physical and elemental damage multipliers for every live character and flags negative mitigation or healing-inversion bugs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for armor and resistance mitigation audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

const double ProbeIncomingDamage = 100.0;
const double MaxAllowedMitigation = 0.95;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Target = Characters[Idx];
	if (Target == nullptr)
	{
		continue;
	}

	double ArmorRating = GASDebug::GetAttributeValue(Target, FName("Combat.Armor"));
	double FireResist = GASDebug::GetAttributeValue(Target, FName("Combat.FireResistance"));
	double EffectivePhys = CombatDebug::SimulateMitigatedDamage(Target, ProbeIncomingDamage, FName("Damage.Physical"));
	double EffectiveFire = CombatDebug::SimulateMitigatedDamage(Target, ProbeIncomingDamage, FName("Damage.Fire"));

	double PhysReduction = 1.0 - (EffectivePhys / ProbeIncomingDamage);
	double FireReduction = 1.0 - (EffectiveFire / ProbeIncomingDamage);

	bool bPhysHealingInversion = EffectivePhys < 0.0;
	bool bFireHealingInversion = EffectiveFire < 0.0;
	bool bExceedsMitigationCap = PhysReduction > MaxAllowedMitigation || FireReduction > MaxAllowedMitigation;
	bool bArmorAmplifiesDamage = ArmorRating > 0.0 && EffectivePhys > ProbeIncomingDamage + 0.01;

	if (bPhysHealingInversion || bFireHealingInversion || bExceedsMitigationCap || bArmorAmplifiesDamage)
	{
		FJsonObject Entry;
		Entry.SetStringField("character", Target.GetActorNameOrLabel());
		Entry.SetNumberField("armorRating", ArmorRating);
		Entry.SetNumberField("fireResistance", FireResist);
		Entry.SetNumberField("effectivePhysicalDamage", EffectivePhys);
		Entry.SetNumberField("effectiveFireDamage", EffectiveFire);
		Entry.SetBoolField("healingInversion", bPhysHealingInversion || bFireHealingInversion);
		Entry.SetBoolField("exceedsMitigationCap", bExceedsMitigationCap);
		Entry.SetBoolField("armorAmplifiesDamage", bArmorAmplifiesDamage);
		Anomalies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetBoolField("passed", Anomalies.Num() == 0);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Armor and resistance audit checked {} characters ({} mitigation anomalies).", Characters.Num(), Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
