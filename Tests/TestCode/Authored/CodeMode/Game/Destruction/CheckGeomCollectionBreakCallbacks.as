/**
 * @version v1
 * @summary Audits GeometryCollection break, collision, removal, and crumbling notification flags to eliminate unnecessary event dispatch overhead.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * check-geom-collection-break-callbacks
 */
/**
 * @begin check-geom-collection-break-callbacks
 * @summary Checks UGeometryCollectionComponent chaos event notification flags against actual delegate bindings to find wasted physics event dispatch.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection notification callback audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCount = 0;
int32 UnboundDispatchCount = 0;
FJsonArray WastedNotifiers;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UGeometryCollectionComponent> GeoComps;
	Actor.GetComponentsByClass(GeoComps);
	for (int32 CompIdx = 0; CompIdx < GeoComps.Num(); ++CompIdx)
	{
		UGeometryCollectionComponent Geo = GeoComps[CompIdx];
		if (Geo == nullptr)
		{
			continue;
		}

		AuditedCount++;
		FChaosEventDispatchStats Dispatch = ChaosDestructionDebug::GetEventDispatchStats(Geo);
		bool bWastedCollision = Dispatch.bNotifyCollisions && !Dispatch.bHasCollisionListeners;
		bool bWastedBreak = Dispatch.bNotifyBreaks && !Dispatch.bHasBreakListeners;
		bool bWastedRemoval = Dispatch.bNotifyRemovals && !Dispatch.bHasRemovalListeners;
		bool bWastedCrumble = Dispatch.bNotifyCrumblings && !Dispatch.bHasCrumbleListeners;

		if (bWastedCollision || bWastedBreak || bWastedRemoval || bWastedCrumble)
		{
			UnboundDispatchCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", f"{Geo.GetName()}");
			Item.SetBoolField("wastedCollisionNotify", bWastedCollision);
			Item.SetBoolField("wastedBreakNotify", bWastedBreak);
			Item.SetBoolField("wastedRemovalNotify", bWastedRemoval);
			Item.SetBoolField("wastedCrumbleNotify", bWastedCrumble);
			WastedNotifiers.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("auditedCollections", AuditedCount);
Report.SetNumberField("unboundDispatchCount", UnboundDispatchCount);
Report.SetArrayField("wastedNotifiers", WastedNotifiers);

if (UnboundDispatchCount > 0)
{
	Warning(f"Found {UnboundDispatchCount} GeometryCollections dispatching Chaos notifications with zero bound listeners.");
}
else
{
	Log(f"All {AuditedCount} GeometryCollections have clean Chaos notification flag alignment.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
