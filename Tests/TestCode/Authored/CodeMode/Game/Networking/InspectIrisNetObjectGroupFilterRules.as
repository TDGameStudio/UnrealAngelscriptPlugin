/**
 * @version v1
 * @summary Audit Iris FNetObjectGroupHandle filter group rules for leaked empty groups and conflicting inclusion masks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-iris-net-object-group-filter-rules
 */
/**
 * @begin inspect-iris-net-object-group-filter-rules
 * @summary Enumerate Iris net-object filter and exclusion groups to detect orphaned empty groups or conflicting connection filter rules.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris group filter rule inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	Throw("Iris UReplicationSystem is not active on this world.");
}

TArray<FIrisGroupFilterRule> GroupRules = IrisDebug::GetNetObjectGroupFilterRules(RepSystem);

int32 EmptyLeakedGroups = 0;
int32 ExclusionGroups = 0;
int32 InclusionGroups = 0;
FJsonArray AnomalousGroups;

for (int32 Idx = 0; Idx < GroupRules.Num(); ++Idx)
{
	FIrisGroupFilterRule Rule = GroupRules[Idx];
	if (Rule.bIsExclusionGroup)
	{
		ExclusionGroups += 1;
	}
	else if (Rule.bIsInclusionGroup)
	{
		InclusionGroups += 1;
	}

	bool bLeakedEmpty = (Rule.MemberCount == 0 && Rule.AgeSeconds > 60.0f);
	if (bLeakedEmpty)
	{
		EmptyLeakedGroups += 1;
	}

	if (bLeakedEmpty || Rule.bHasConflictingFilterStatus || Rule.MemberCount > 512)
	{
		FJsonObject Item;
		Item.SetNumberField("groupIndex", Rule.GroupIndex);
		Item.SetStringField("groupName", Rule.GroupName);
		Item.SetNumberField("memberCount", Rule.MemberCount);
		Item.SetNumberField("ageSeconds", Rule.AgeSeconds);
		Item.SetBoolField("isExclusion", Rule.bIsExclusionGroup);
		Item.SetBoolField("hasConflict", Rule.bHasConflictingFilterStatus);
		AnomalousGroups.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalGroups", GroupRules.Num());
Report.SetNumberField("inclusionGroups", InclusionGroups);
Report.SetNumberField("exclusionGroups", ExclusionGroups);
Report.SetNumberField("emptyLeakedGroups", EmptyLeakedGroups);
Report.SetArrayField("anomalousGroups", AnomalousGroups);

UE_LOGFMT(LogAngelscript, Log, "Iris group rules: {} total ({} inclusion, {} exclusion), {} leaked empty, {} anomalous.", GroupRules.Num(), InclusionGroups, ExclusionGroups, EmptyLeakedGroups, AnomalousGroups.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
