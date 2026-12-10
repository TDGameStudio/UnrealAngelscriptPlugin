/**
 * @summary BlueprintEvent host API observes merged from Bindings leftovers.
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin evt-execute-delegate
 * @summary Ownership: delegates borrow Owner.
 * @topic Deferred
 */
//

bool ObserveEvtExecuteDelegateNominal()
{
	UTSBlueprintEventBehaviorOwner Owner;
	if (Owner == nullptr)
	{
		throw("TS_BlueprintEvent_Behavior_01 setup: required Owner is null");
	}
	FTSBlueprintEventBehaviorDelegate SingleCast;
	SingleCast.BindUFunction(Owner, FName("Store"));
	__Evt_PushArgument__int(21);
	__Evt_ExecuteDelegate(SingleCast);
	int SingleCastResult = Owner.LastValue;

	FTSBlueprintEventBehaviorMulticast Multicast;
	Multicast.AddUFunction(Owner, FName("Store"));
	__Evt_PushArgument__int(7);
	__Evt_ExecuteDelegate(Multicast);
	int MulticastResult = Owner.LastValue;

	return SingleCastResult == 21 && MulticastResult == 7;
}
/** @end */

/**
 * @begin event-name
 * @summary Observe the container API.
 * @topic Deferred
 */
// Inputs: Compute(21) then Compute(0).
// Oracle: 21 returns 42 with LastValue 21; 0 returns 21.
// Ownership: instance call mutates Owner; no new receiver is spawned.
bool ObserveEventNameNominal()
{
	UTSBlueprintEventBehaviorOwner Owner;
	if (Owner == nullptr)
	{
		throw("TS_BlueprintEvent_Behavior_01 setup: required Owner is null");
	}
	int InstanceResult = Owner.Compute(21);
	int MixinStyleResult = Owner.Compute(0);
	return InstanceResult == 42 && Owner.LastValue == 0 && MixinStyleResult == 21;
}
/** @end */

/**
 * @begin broadcast
 * @summary mutated integer.
 * @topic Deferred
 */
// event

bool ObserveBroadcastNominal()
{
	ATSBlueprintEventMutationReceiver Receiver;
	if (Receiver == nullptr)
	{
		throw("TS_BlueprintEvent_MutationAndLifecycle_01 setup: required Receiver is null");
	}
	Receiver.ReceivedValue = -1;
	Receiver.InvocationCount = 0;
	Receiver.MutationEvent.AddUFunction(Receiver, FName("OnMutation"));

	Receiver.MutationEvent.Broadcast(41);
	bool bFirstDelivered = Receiver.ReceivedValue == 41 && Receiver.InvocationCount == 1;

	Receiver.MutationEvent.Broadcast(7);
	bool bRepeatedCallUpdated = Receiver.ReceivedValue == 7 && Receiver.InvocationCount == 2;

	Receiver.MutationEvent.Clear();
	int UnboundBefore = Receiver.ReceivedValue;
	Receiver.MutationEvent.Broadcast(99);
	int UnboundAfter = Receiver.ReceivedValue;
	bool bUnboundBroadcastIsNoOp = UnboundBefore == UnboundAfter;

	return bFirstDelivered && bRepeatedCallUpdated && bUnboundBroadcastIsNoOp;
}
/** @end */

/**
 * @begin execute
 * @summary mutated integer.
 * @topic Deferred
 */
// event

bool ObserveExecuteNominal()
{
	ATSBlueprintEventMutationReceiver Receiver;
	if (Receiver == nullptr)
	{
		throw("TS_BlueprintEvent_MutationAndLifecycle_01 setup: required Receiver is null");
	}
	Receiver.ReceivedValue = 0;
	FTSBlueprintEventMutationDelegate Bound;
	Bound.BindUFunction(Receiver, FName("OnMutation"));

	Bound.Execute(41);
	bool bBoundExecuteDelivered = Receiver.ReceivedValue == 41;

	Bound.Execute(7);
	bool bRepeatedExecuteDelivered = Receiver.ReceivedValue == 7;

	return bBoundExecuteDelivered && bRepeatedExecuteDelivered;
}
/** @end */

/**
 * @begin execute-if-bound
 * @summary mutated integer.
 * @topic Deferred
 */
// event

bool ObserveExecuteIfBoundNominal()
{
	ATSBlueprintEventMutationReceiver Receiver;
	if (Receiver == nullptr)
	{
		throw("TS_BlueprintEvent_MutationAndLifecycle_01 setup: required Receiver is null");
	}
	Receiver.ReceivedValue = 3;
	FTSBlueprintEventMutationDelegate Bound;
	Bound.BindUFunction(Receiver, FName("OnMutation"));

	Bound.ExecuteIfBound(41);
	bool bBoundPathInvoked = Receiver.ReceivedValue == 41;

	FTSBlueprintEventMutationDelegate Unbound;
	int UnboundBefore = Receiver.ReceivedValue;
	Unbound.ExecuteIfBound(99);
	int UnboundAfter = Receiver.ReceivedValue;
	bool bUnboundPathIsNoOp = UnboundBefore == UnboundAfter;

	return bBoundPathInvoked && bUnboundPathIsNoOp;
}
/** @end */

/**
 * @begin BlueprintEvent-NamespaceAndGlobalFunctions_01-event-name
 * @summary as a script-owned instance.
 * @topic Deferred
 */
UCLASS()
class UTSBlueprintEventNamespaceOwner : UObject
{
	UFUNCTION(BlueprintEvent)

bool ObserveEventNameNominal()
{
	int ExplicitResult = UTSBlueprintEventNamespaceOwner::Compute(21);
	int EmptyStateResult = UTSBlueprintEventNamespaceOwner::Compute(0);
	return ExplicitResult == 42 && EmptyStateResult == 21;
}
/** @end */
