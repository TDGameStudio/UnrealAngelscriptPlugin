/**
 * @version v1
 * @summary Enumerate Iris FNetObjectGroupHandle groups and member counts to detect leaked group handles or oversized filter groups.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-iris-net-object-groups-member-bloat
 */
/**
 * @begin inspect-iris-net-object-groups-member-bloat
 * @summary Query active Iris net object groups, count empty versus oversized groups, and report groups exceeding 256 members.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris net object group inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr || NetDriver.GetReplicationSystem() == nullptr)
{
	Throw("Requires an active UNetDriver with Iris UReplicationSystem enabled.");
}

const int32 OversizedMemberThreshold = 256;
UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
TArray<FIrisNetObjectGroupInfo> Groups;
IrisDebug::ListNetObjectGroups(RepSystem, Groups);

int32 EmptyGroupCount = 0;
int32 OversizedGroupCount = 0;
int32 TotalMemberships = 0;
FJsonArray OversizedGroups;

for (int32 Index = 0; Index < Groups.Num(); ++Index)
{
	FIrisNetObjectGroupInfo Group = Groups[Index];
	TotalMemberships += Group.MemberCount;

	if (Group.MemberCount == 0)
	{
		EmptyGroupCount += 1;
	}
	else if (Group.MemberCount >= OversizedMemberThreshold)
	{
		OversizedGroupCount += 1;
		FJsonObject Item;
		Item.SetNumberField("groupIndex", Group.GroupIndex);
		Item.SetStringField("groupName", Group.GroupName);
		Item.SetBoolField("isFilterGroup", Group.bIsFilterGroup);
		Item.SetBoolField("isSubObjectGroup", Group.bIsSubObjectGroup);
		Item.SetNumberField("memberCount", Group.MemberCount);
		OversizedGroups.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("activeGroupCount", Groups.Num());
Report.SetNumberField("emptyGroupCount", EmptyGroupCount);
Report.SetNumberField("oversizedGroupCount", OversizedGroupCount);
Report.SetNumberField("totalMemberships", TotalMemberships);
Report.SetArrayField("oversizedGroups", OversizedGroups);

UE_LOGFMT(LogAngelscript, Log, "Iris NetObjectGroups audit: {} groups ({} empty, {} >= {} members).", Groups.Num(), EmptyGroupCount, OversizedGroupCount, OversizedMemberThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
