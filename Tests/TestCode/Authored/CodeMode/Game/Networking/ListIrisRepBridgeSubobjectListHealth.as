/**
 * @version v1
 * @summary Audit Iris UObjectReplicationBridge subobject bindings for orphaned subobjects or disabled registered subobject lists.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * list-iris-rep-bridge-subobject-list-health
 */
/**
 * @begin list-iris-rep-bridge-subobject-list-health
 * @summary Inspect Iris bridge subobject registrations to detect orphaned subobjects whose root actor is invalid or no longer replicated.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris bridge subobject health audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr || NetDriver.GetReplicationSystem() == nullptr)
{
	Throw("Requires an active UNetDriver with Iris UReplicationSystem enabled.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
TArray<FIrisBridgeSubobjectBinding> Bindings;
IrisDebug::InspectBridgeSubobjectBindings(RepSystem, Bindings);

int32 OrphanedCount = 0;
int32 MissingFlagCount = 0;
FJsonArray Anomalies;

for (int32 Index = 0; Index < Bindings.Num(); ++Index)
{
	FIrisBridgeSubobjectBinding Binding = Bindings[Index];
	if (Binding.bRootObjectMissingOrEnded)
	{
		OrphanedCount += 1;
		FJsonObject Item;
		Item.SetStringField("subobject", Binding.SubobjectName);
		Item.SetStringField("rootObject", Binding.RootObjectName);
		Item.SetStringField("issue", "Root actor no longer replicated in Iris bridge");
		Anomalies.AddObject(Item);
	}
	else if (!Binding.bRootUsesRegisteredSubObjectList)
	{
		MissingFlagCount += 1;
		FJsonObject Item;
		Item.SetStringField("subobject", Binding.SubobjectName);
		Item.SetStringField("rootObject", Binding.RootObjectName);
		Item.SetStringField("issue", "Root actor has bReplicateUsingRegisteredSubObjectList disabled");
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalSubobjectBindings", Bindings.Num());
Report.SetNumberField("orphanedSubobjectCount", OrphanedCount);
Report.SetNumberField("missingRegisteredListFlagCount", MissingFlagCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Iris bridge subobject audit: {} bindings, {} orphaned, {} missing registered subobject list flag.", Bindings.Num(), OrphanedCount, MissingFlagCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
