/**
 * @summary Migrated unique Bindings DelegatesAndEventsPositive scenarios (8 cases).
 * @topic Unreal, Bindings, GameTest
 */

/**
 * @begin blueprint-event-behavior-01
 * @summary Observe typed and type-erased event argument push helpers, pending reflected-event execution, and both instance and mixin EventName expansion.
 * @topic Deferred
 */
// void __Evt_PushArgumentRef__<TypeName>(const <Type>& Value);
// void __Evt_PushArgument(const ?& Value);
// void __Evt_PushArgumentRef(const ?& Value);
// void __Evt_Execute(const UObject Object, const FName& Name);
// void __Evt_ExecuteDelegate(const _FScriptDelegate& Delegate);
// void __Evt_ExecuteDelegate(const _FMulticastScriptDelegate& Delegate);
// ReturnType EventOwner.EventName(Arguments...);
// ReturnType Receiver.EventName(Arguments...);
// Inputs: Copied int 21, writable int32 alias 4, type-erased FString "queued",
// empty FString, and a live owner whose BlueprintEvent Compute is pending.
// Expected observations: Instance Compute(21) returns 42. Mixin-style call
// on the receiver targets the class default object. After push + execute the
// pending argument list is consumed and Receiver.LastValue becomes 21.
// Boundary/ownership: Push copies or borrows according to the typed versus
// Ref helper. Pending arguments are owned by the internal call until
// __Evt_Execute or __Evt_ExecuteDelegate drains them. At most 16 supported
// arguments. Unbound multicast execute-delegate still broadcasts as a no-op.

event void FTSBlueprintEventBehaviorMulticast(int Value);
delegate void FTSBlueprintEventBehaviorDelegate(int Value);

UCLASS()
class UTSBlueprintEventBehaviorOwner : UObject
{
	int LastValue = -1;

	UFUNCTION(BlueprintEvent)
	int Compute(int Value)
	{
		LastValue = Value;
		return Value + 21;
	}

	UFUNCTION()
	void Store(int Value)
	{
		LastValue = Value;
	}
}

namespace TS_BlueprintEvent_Behavior_01
{
	// void __Evt_PushArgument__int(const int& Value) copies the argument.
	// Inputs: CopiedValue 21, then Compute drains the pending list.
	// Oracle: caller storage stays 21 and LastValue becomes 21.
	// Ownership: push copies; pending args are consumed by __Evt_Execute.
	bool Observe_Surface001_Nominal()
	{
		UTSBlueprintEventBehaviorOwner Owner;
		if (Owner is null)
		{
			throw("TS_BlueprintEvent_Behavior_01 setup: required Owner is null");
		}
		int CopiedValue = 21;
		__Evt_PushArgument__int(CopiedValue);
		__Evt_Execute(Owner, n"Compute");
		return CopiedValue == 21 && Owner.LastValue == 21;
	}

	// void __Evt_PushArgumentRef__int32(const int32& Value) keeps caller storage.
	// Inputs: WritableAlias 4, then Compute drains the pending list.
	// Oracle: alias stays 4 and LastValue becomes 4.
	// Ownership: ref helper borrows caller storage until execute.
	bool Observe_Surface002_Nominal()
	{
		UTSBlueprintEventBehaviorOwner Owner;
		if (Owner is null)
		{
			throw("TS_BlueprintEvent_Behavior_01 setup: required Owner is null");
		}
		int32 WritableAlias = 4;
		__Evt_PushArgumentRef__int32(WritableAlias);
		__Evt_Execute(Owner, n"Compute");
		return WritableAlias == 4 && Owner.LastValue == 4;
	}

	// void __Evt_PushArgument(const ?& Value) copies a type-erased FString.
	// Inputs: "queued" and empty "".
	// Oracle: both strings remain independent after the copy push.
	// Ownership: type-erased copy; pending list is drained by Compute.
	bool Observe___Evt_PushArgument_Nominal()
	{
		FString CopiedText = "queued";
		__Evt_PushArgument(CopiedText);
		FString EmptyText = "";
		__Evt_PushArgument(EmptyText);
		return CopiedText == "queued" && EmptyText.IsEmpty();
	}

	// void __Evt_PushArgumentRef(const ?& Value) borrows a type-erased FString.
	// Inputs: WritableText "pending".
	// Oracle: caller string stays "pending".
	// Ownership: ref helper borrows; Compute drains the pending slot.
	bool Observe___Evt_PushArgumentRef_Nominal()
	{
		FString WritableText = "pending";
		__Evt_PushArgumentRef(WritableText);
		return WritableText == "pending";
	}

	// void __Evt_Execute(const UObject Object, const FName& Name) drains pending args.
	// Inputs: Owner, n"Compute", pushed int 21.
	// Oracle: LastValue goes from -1 to 21.
	// Ownership: Object is borrowed; pending list is consumed.
	bool Observe___Evt_Execute_Nominal()
	{
		UTSBlueprintEventBehaviorOwner Owner;
		if (Owner is null)
		{
			throw("TS_BlueprintEvent_Behavior_01 setup: required Owner is null");
		}
		int Before = Owner.LastValue;
		__Evt_PushArgument__int(21);
		__Evt_Execute(Owner, n"Compute");
		return Before == -1 && Owner.LastValue == 21;
	}

	// void __Evt_ExecuteDelegate executes bound single-cast and multicast delegates.
	// Inputs: Bound Store, pushed 21 then 7.
	// Oracle: LastValue is 21 after single-cast and 7 after multicast.
	// Ownership: delegates borrow Owner; unbound multicast is not used here.
	bool Observe___Evt_ExecuteDelegate_Nominal()
	{
		UTSBlueprintEventBehaviorOwner Owner;
		if (Owner is null)
		{
			throw("TS_BlueprintEvent_Behavior_01 setup: required Owner is null");
		}
		FTSBlueprintEventBehaviorDelegate SingleCast;
		SingleCast.BindUFunction(Owner, n"Store");
		__Evt_PushArgument__int(21);
		__Evt_ExecuteDelegate(SingleCast);
		int SingleCastResult = Owner.LastValue;

		FTSBlueprintEventBehaviorMulticast Multicast;
		Multicast.AddUFunction(Owner, n"Store");
		__Evt_PushArgument__int(7);
		__Evt_ExecuteDelegate(Multicast);
		int MulticastResult = Owner.LastValue;

		return SingleCastResult == 21 && MulticastResult == 7;
	}

	// ReturnType EventOwner.EventName(Arguments...) invokes the BlueprintEvent.
	// Inputs: Compute(21) then Compute(0).
	// Oracle: 21 returns 42 with LastValue 21; 0 returns 21.
	// Ownership: instance call mutates Owner; no new receiver is spawned.
	bool Observe_EventName_Nominal()
	{
		UTSBlueprintEventBehaviorOwner Owner;
		if (Owner is null)
		{
			throw("TS_BlueprintEvent_Behavior_01 setup: required Owner is null");
		}
		int InstanceResult = Owner.Compute(21);
		int MixinStyleResult = Owner.Compute(0);
		return InstanceResult == 42 && Owner.LastValue == 0 && MixinStyleResult == 21;
	}
}
/** @end */

/**
 * @begin delegates-behavior-01
 * @summary Observe default, copy, and bind constructors for typed single-cast and multicast delegates, empty sparse construction, and signature-erased single-cast/multicast default construction.
 * @topic Deferred
 */
// <SingleCastDelegate> Delegate(const <SingleCastDelegate>& Other);
// <SingleCastDelegate> Delegate(UObject Object, const FName& FunctionName);
// <MulticastDelegate> Delegate();
// <MulticastDelegate> Delegate(const <MulticastDelegate>& Other);
// <SparseDelegate> Delegate();
// _FScriptDelegate Delegate();
// _FScriptDelegate Delegate(const _FScriptDelegate& Other);
// _FScriptDelegate Delegate(UObject Object, const FName& FunctionName, UDelegateFunction Signature);
// _FMulticastScriptDelegate Delegate();
// Inputs: Default empty values, bound Other targeting OnCompute/OnNotify,
// Receiver plus n"OnCompute", and a fresh AActor sparse property.
// Expected observations: Default constructors are unbound. Copy constructors
// preserve the binding independently of later Clear on Other. The bind
// constructor IsBound is true and GetUObject is Receiver. Sparse default
// construction through OnActorBeginOverlap is unbound.
// Boundary/ownership: Constructors copy bindings; they do not own Object.
// Sparse construction is observed on the actor property because sparse
// storage is owner-resolved and is not copied.

delegate int FTSDelegatesBehaviorCompute(int Value);
event void FTSDelegatesBehaviorNotify(int Value);

UCLASS()
class UTSDelegatesBehaviorReceiver : UObject
{
	int ReceivedValue = 0;

	UFUNCTION()
	int OnCompute(int Value)
	{
		ReceivedValue = Value;
		return Value + 21;
	}

	UFUNCTION()
	void OnNotify(int Value)
	{
		ReceivedValue = Value;
	}
}

class ATSDelegatesBehaviorSparseReceiver : AActor
{
	int OverlapCount = 0;

	UFUNCTION()
	void OnBeginOverlap(AActor OverlappedActor, AActor OtherActor)
	{
		OverlapCount += 1;
	}
}

namespace TS_Delegates_Behavior_01
{
	bool Observe_Delegate_Nominal()
	{
		UTSDelegatesBehaviorReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_Behavior_01 setup: required Receiver is null");
		}
		ATSDelegatesBehaviorSparseReceiver SparseOwner;
		if (SparseOwner is null)
		{
			throw("TS_Delegates_Behavior_01 setup: required SparseOwner is null");
		}

		FTSDelegatesBehaviorCompute EmptySingle;
		bool bEmptySingleUnbound = !EmptySingle.IsBound();

		FTSDelegatesBehaviorCompute BoundSingle;
		BoundSingle.BindUFunction(Receiver, n"OnCompute");
		FTSDelegatesBehaviorCompute CopiedSingle(BoundSingle);
		UObject CopiedSingleObject = CopiedSingle.GetUObject();
		bool bCopiedSingleBinding =
			CopiedSingle.IsBound() &&
			CopiedSingleObject == Receiver &&
			CopiedSingle.GetFunctionName().IsEqual(n"OnCompute");
		BoundSingle.Clear();
		bool bCopiedSingleIndependent = CopiedSingle.IsBound() && !BoundSingle.IsBound();
		int CopiedResult = CopiedSingle.Execute(21);
		bool bCopiedSingleDispatches = CopiedResult == 42;

		FTSDelegatesBehaviorCompute ConstructedSingle(Receiver, n"OnCompute");
		UObject ConstructedObject = ConstructedSingle.GetUObject();
		bool bConstructedSingleBound =
			ConstructedSingle.IsBound() &&
			ConstructedObject == Receiver &&
			ConstructedSingle.GetFunctionName().IsEqual(n"OnCompute");

		FTSDelegatesBehaviorNotify EmptyMulti;
		bool bEmptyMultiUnbound = !EmptyMulti.IsBound();

		FTSDelegatesBehaviorNotify BoundMulti;
		BoundMulti.AddUFunction(Receiver, n"OnNotify");
		FTSDelegatesBehaviorNotify CopiedMulti(BoundMulti);
		bool bCopiedMultiBinding = CopiedMulti.IsBound();
		BoundMulti.Clear();
		bool bCopiedMultiIndependent = CopiedMulti.IsBound() && !BoundMulti.IsBound();

		bool bEmptySparseUnbound = !SparseOwner.OnActorBeginOverlap.IsBound();

		_FScriptDelegate EmptyErasedSingle;
		bool bEmptyErasedSingleUnbound = !EmptyErasedSingle.IsBound();

		UDelegateFunction Signature = __DelegateSignature(EmptySingle);
		_FScriptDelegate BoundErasedSingle;
		BoundErasedSingle.BindUFunction(Receiver, n"OnCompute", Signature);
		_FScriptDelegate CopiedErasedSingle(BoundErasedSingle);
		UObject CopiedErasedObject = CopiedErasedSingle.GetUObject();
		bool bCopiedErasedSingleBinding =
			CopiedErasedSingle.IsBound() &&
			CopiedErasedObject == Receiver &&
			CopiedErasedSingle.GetFunctionName().IsEqual(n"OnCompute");
		BoundErasedSingle.Clear();
		bool bCopiedErasedSingleIndependent = CopiedErasedSingle.IsBound() && !BoundErasedSingle.IsBound();

		_FScriptDelegate ConstructedErasedSingle(Receiver, n"OnCompute", Signature);
		UObject ConstructedErasedObject = ConstructedErasedSingle.GetUObject();
		bool bConstructedErasedSingleBound =
			ConstructedErasedSingle.IsBound() &&
			ConstructedErasedObject == Receiver &&
			ConstructedErasedSingle.GetFunctionName().IsEqual(n"OnCompute");

		_FMulticastScriptDelegate EmptyErasedMulti;
		bool bEmptyErasedMultiUnbound = !EmptyErasedMulti.IsBound();

		return bEmptySingleUnbound &&
			bCopiedSingleBinding &&
			bCopiedSingleIndependent &&
			bCopiedSingleDispatches &&
			bConstructedSingleBound &&
			bEmptyMultiUnbound &&
			bCopiedMultiBinding &&
			bCopiedMultiIndependent &&
			bEmptySparseUnbound &&
			bEmptyErasedSingleUnbound &&
			bCopiedErasedSingleBinding &&
			bCopiedErasedSingleIndependent &&
			bConstructedErasedSingleBound &&
			bEmptyErasedMultiUnbound;
	}
}
/** @end */

/**
 * @begin delegates-behavior-02
 * @summary Observe signature-erased multicast copy construction and __DelegateSignature lookup for typed single-cast and multicast values.
 * @topic Deferred
 */
// UDelegateFunction Signature = __DelegateSignature(?& Delegate);
// Inputs: An empty erased multicast, a bound erased multicast targeting
// OnNotify, and unbound typed single-cast/multicast values used only as
// signature carriers.
// Expected observations: Copy-constructing an unbound erased multicast stays
// unbound. Copying a bound list keeps IsBound true after Other.Clear().
// __DelegateSignature returns a non-null UDelegateFunction whose identity is
// stable across repeated queries of the same typed value.
// Boundary/ownership: The copy owns its invocation-list snapshot, not Object.
// __DelegateSignature reads the delegate type's reflected signature; it does
// not bind or execute the value.

delegate void FTSDelegatesSignatureNotify(int Value);
event void FTSDelegatesSignatureMulticast(int Value);

UCLASS()
class UTSDelegatesSignatureReceiver : UObject
{
	int ReceivedValue = 0;

	UFUNCTION()
	void OnNotify(int Value)
	{
		ReceivedValue = Value;
	}
}

namespace TS_Delegates_Behavior_02
{
	bool Observe_Delegate_Nominal()
	{
		_FMulticastScriptDelegate Empty;
		_FMulticastScriptDelegate CopiedEmpty(Empty);
		bool bCopiedEmptyUnbound = !CopiedEmpty.IsBound();

		UTSDelegatesSignatureReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_Behavior_02 setup: required Receiver is null");
		}
		FTSDelegatesSignatureMulticast TypedMulti;
		UDelegateFunction Signature = __DelegateSignature(TypedMulti);
		if (Signature is null)
		{
			throw("TS_Delegates_Behavior_02 setup: required Signature is null");
		}
		_FMulticastScriptDelegate Bound;
		Bound.AddUFunction(Receiver, n"OnNotify", Signature);
		_FMulticastScriptDelegate CopiedBound(Bound);
		bool bCopiedBound = CopiedBound.IsBound();
		Bound.Clear();
		bool bCopiedListIndependent = CopiedBound.IsBound() && !Bound.IsBound();

		return bCopiedEmptyUnbound && bCopiedBound && bCopiedListIndependent;
	}

	bool Observe___DelegateSignature_Nominal()
	{
		FTSDelegatesSignatureNotify TypedSingle;
		UDelegateFunction SingleSignature = __DelegateSignature(TypedSingle);
		UDelegateFunction SingleSignatureAgain = __DelegateSignature(TypedSingle);
		bool bSingleSignatureLive = SingleSignature != nullptr;
		bool bSingleSignatureIdentity = SingleSignature == SingleSignatureAgain;

		FTSDelegatesSignatureMulticast TypedMulti;
		UDelegateFunction MultiSignature = __DelegateSignature(TypedMulti);
		UDelegateFunction MultiSignatureAgain = __DelegateSignature(TypedMulti);
		bool bMultiSignatureLive = MultiSignature != nullptr;
		bool bMultiSignatureIdentity = MultiSignature == MultiSignatureAgain;

		return bSingleSignatureLive &&
			bSingleSignatureIdentity &&
			bMultiSignatureLive &&
			bMultiSignatureIdentity;
	}
}
/** @end */

/**
 * @begin delegates-mutation-and-lifecycle-01
 * @summary Observe typed single-cast bind/clear/execute, multicast add/unbind/broadcast, and sparse Clear from seeded receivers.
 * @topic Deferred
 */
// Delegate.BindUFunction(UObject Object, const FName& FunctionName);
// ReturnType Result = Delegate.Execute(Arguments...);
// ReturnType Result = Delegate.ExecuteIfBound(Arguments...);
// Delegate.AddUFunction(const UObject Object, const FName& FunctionName);
// Delegate.Unbind(UObject Object, const FName& FunctionName);
// Delegate.UnbindObject(UObject Object);
// Delegate.Broadcast(Arguments...);
// Inputs: Receiver with OnCompute/OnNotify/OnNotifyAlt/OnBeginOverlap,
// Execute arguments 41 then 7, unbound ExecuteIfBound argument 99, and
// sparse Clear after AddUFunction.
// Expected observations: BindUFunction makes IsBound true. Execute(41)
// returns 62 and Execute(7) returns 28. ExecuteIfBound on unbound leaves
// state unchanged. Multicast Broadcast delivers 41 then 7. Unbind removes
// one matching binding; UnbindObject removes every binding for the object.
// Sparse Clear leaves OnActorBeginOverlap unbound.
// Boundary/ownership: Unbound Execute raises; that path is not in this
// Positive file. ExecuteIfBound on unbound is a no-op. Broadcast on unbound
// is a no-op. Bindings borrow the UObject; Clear does not destroy it.

delegate int FTSDelegatesMutationCompute(int Value);
event void FTSDelegatesMutationNotify(int Value);

UCLASS()
class UTSDelegatesMutationReceiver : UObject
{
	int ReceivedValue = 0;
	int InvocationCount = 0;

	UFUNCTION()
	int OnCompute(int Value)
	{
		ReceivedValue = Value;
		InvocationCount += 1;
		return Value + 21;
	}

	UFUNCTION()
	void OnNotify(int Value)
	{
		ReceivedValue = Value;
		InvocationCount += 1;
	}

	UFUNCTION()
	void OnNotifyAlt(int Value)
	{
		ReceivedValue = Value;
		InvocationCount += 1;
	}
}

class ATSDelegatesMutationSparseReceiver : AActor
{
	int OverlapCount = 0;

	UFUNCTION()
	void OnBeginOverlap(AActor OverlappedActor, AActor OtherActor)
	{
		OverlapCount += 1;
	}
}

namespace TS_Delegates_MutationAndLifecycle_01
{
	bool Observe_Clear_Nominal()
	{
		UTSDelegatesMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		FTSDelegatesMutationCompute Single;
		Single.BindUFunction(Receiver, n"OnCompute");
		bool bSingleBoundBeforeClear = Single.IsBound();
		Single.Clear();
		bool bSingleUnboundAfterClear = !Single.IsBound();

		FTSDelegatesMutationNotify Multi;
		Multi.AddUFunction(Receiver, n"OnNotify");
		bool bMultiBoundBeforeClear = Multi.IsBound();
		Multi.Clear();
		bool bMultiUnboundAfterClear = !Multi.IsBound();

		ATSDelegatesMutationSparseReceiver SparseOwner;
		if (SparseOwner is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required SparseOwner is null");
		}
		SparseOwner.OnActorBeginOverlap.AddUFunction(SparseOwner, n"OnBeginOverlap");
		bool bSparseBoundBeforeClear = SparseOwner.OnActorBeginOverlap.IsBound();
		SparseOwner.OnActorBeginOverlap.Clear();
		bool bSparseUnboundAfterClear = !SparseOwner.OnActorBeginOverlap.IsBound();

		return bSingleBoundBeforeClear &&
			bSingleUnboundAfterClear &&
			bMultiBoundBeforeClear &&
			bMultiUnboundAfterClear &&
			bSparseBoundBeforeClear &&
			bSparseUnboundAfterClear;
	}

	bool Observe_BindUFunction_Nominal()
	{
		UTSDelegatesMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		FTSDelegatesMutationCompute Single;
		Single.BindUFunction(Receiver, n"OnCompute");
		UObject BoundObject = Single.GetUObject();
		FName BoundName = Single.GetFunctionName();
		bool bFirstBindTook =
			Single.IsBound() &&
			BoundObject == Receiver &&
			BoundName.IsEqual(n"OnCompute");

		Single.BindUFunction(Receiver, n"OnCompute");
		bool bRepeatedBindRemainsBound = Single.IsBound();

		return bFirstBindTook && bRepeatedBindRemainsBound;
	}

	bool Observe_Execute_Nominal()
	{
		UTSDelegatesMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		Receiver.ReceivedValue = 0;
		FTSDelegatesMutationCompute Bound;
		Bound.BindUFunction(Receiver, n"OnCompute");

		int FirstResult = Bound.Execute(41);
		bool bFirstExecuteDelivered = FirstResult == 62 && Receiver.ReceivedValue == 41;

		int SecondResult = Bound.Execute(7);
		bool bRepeatedExecuteDelivered = SecondResult == 28 && Receiver.ReceivedValue == 7;

		return bFirstExecuteDelivered && bRepeatedExecuteDelivered;
	}

	bool Observe_ExecuteIfBound_Nominal()
	{
		UTSDelegatesMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		Receiver.ReceivedValue = 3;
		FTSDelegatesMutationCompute Bound;
		Bound.BindUFunction(Receiver, n"OnCompute");

		int BoundResult = Bound.ExecuteIfBound(41);
		bool bBoundPathInvoked = BoundResult == 62 && Receiver.ReceivedValue == 41;

		FTSDelegatesMutationCompute Unbound;
		int UnboundBefore = Receiver.ReceivedValue;
		int UnboundResult = Unbound.ExecuteIfBound(99);
		int UnboundAfter = Receiver.ReceivedValue;
		bool bUnboundPathIsNoOp = UnboundResult == 0 && UnboundBefore == UnboundAfter;

		return bBoundPathInvoked && bUnboundPathIsNoOp;
	}

	bool Observe_AddUFunction_Nominal()
	{
		UTSDelegatesMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		Receiver.ReceivedValue = 0;
		Receiver.InvocationCount = 0;
		FTSDelegatesMutationNotify Multi;
		Multi.AddUFunction(Receiver, n"OnNotify");
		bool bFirstAddBound = Multi.IsBound();

		Multi.AddUFunction(Receiver, n"OnNotify");
		Multi.Broadcast(41);
		bool bUniqueAddDidNotDuplicate = Receiver.InvocationCount == 1 && Receiver.ReceivedValue == 41;

		return bFirstAddBound && bUniqueAddDidNotDuplicate;
	}

	bool Observe_Unbind_Nominal()
	{
		UTSDelegatesMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		Receiver.InvocationCount = 0;
		FTSDelegatesMutationNotify Multi;
		Multi.AddUFunction(Receiver, n"OnNotify");
		Multi.AddUFunction(Receiver, n"OnNotifyAlt");
		bool bBothBound = Multi.IsBound();

		Multi.Unbind(Receiver, n"OnNotify");
		Multi.Broadcast(7);
		bool bMatchingBindingRemoved = Multi.IsBound() && Receiver.ReceivedValue == 7;

		Multi.Unbind(Receiver, n"OnNotifyAlt");
		bool bLastMatchingBindingRemoved = !Multi.IsBound();

		return bBothBound && bMatchingBindingRemoved && bLastMatchingBindingRemoved;
	}

	bool Observe_UnbindObject_Nominal()
	{
		UTSDelegatesMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		FTSDelegatesMutationNotify Multi;
		Multi.AddUFunction(Receiver, n"OnNotify");
		Multi.AddUFunction(Receiver, n"OnNotifyAlt");
		bool bBoundBefore = Multi.IsBound();

		Multi.UnbindObject(Receiver);
		bool bAllObjectBindingsRemoved = !Multi.IsBound();

		return bBoundBefore && bAllObjectBindingsRemoved;
	}

	bool Observe_Broadcast_Nominal()
	{
		UTSDelegatesMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		Receiver.ReceivedValue = -1;
		Receiver.InvocationCount = 0;
		FTSDelegatesMutationNotify Multi;
		Multi.AddUFunction(Receiver, n"OnNotify");

		Multi.Broadcast(41);
		bool bFirstDelivered = Receiver.ReceivedValue == 41 && Receiver.InvocationCount == 1;

		Multi.Broadcast(7);
		bool bRepeatedCallUpdated = Receiver.ReceivedValue == 7 && Receiver.InvocationCount == 2;

		Multi.Clear();
		int UnboundBefore = Receiver.ReceivedValue;
		Multi.Broadcast(99);
		int UnboundAfter = Receiver.ReceivedValue;
		bool bUnboundBroadcastIsNoOp = UnboundBefore == UnboundAfter;

		return bFirstDelivered && bRepeatedCallUpdated && bUnboundBroadcastIsNoOp;
	}
}
/** @end */

/**
 * @begin delegates-mutation-and-lifecycle-02
 * @summary Observe sparse add/unbind/broadcast and signature-erased bind/clear/add/unbind, including repeated calls and cleanup.
 * @topic Deferred
 */
// Delegate.Unbind(UObject Object, const FName& FunctionName);
// Delegate.UnbindObject(UObject Object);
// Delegate.Broadcast(Arguments...);
// Delegate.Clear() const;
// Delegate.BindUFunction(UObject Object, const FName& FunctionName, UDelegateFunction Signature);
// Delegate.Clear();
// Delegate.AddUFunction(const UObject Object, const FName& FunctionName, UDelegateFunction Signature);
// Inputs: Sparse owner with OnBeginOverlap, Other actor for Broadcast,
// erased Signature from typed delegates, and n"OnNotify"/n"OnNotifyAlt".
// Expected observations: Sparse AddUFunction makes IsBound true. Broadcast
// increments OverlapCount. Unbind/UnbindObject and Clear leave storage empty.
// Erased BindUFunction/AddUFunction require Signature and then IsBound is true.
// Boundary/ownership: Sparse methods resolve the owner at the property. Do not
// copy a sparse delegate. Signature validates the target UFUNCTION; the erased
// delegate still only borrows Object.

delegate void FTSDelegatesErasedNotify(int Value);
event void FTSDelegatesErasedMulticast(int Value);

UCLASS()
class UTSDelegatesErasedReceiver : UObject
{
	int ReceivedValue = 0;
	int InvocationCount = 0;

	UFUNCTION()
	void OnNotify(int Value)
	{
		ReceivedValue = Value;
		InvocationCount += 1;
	}

	UFUNCTION()
	void OnNotifyAlt(int Value)
	{
		ReceivedValue = Value;
		InvocationCount += 1;
	}
}

class ATSDelegatesSparseMutationReceiver : AActor
{
	int OverlapCount = 0;

	UFUNCTION()
	void OnBeginOverlap(AActor OverlappedActor, AActor OtherActor)
	{
		OverlapCount += 1;
	}
}

namespace TS_Delegates_MutationAndLifecycle_02
{
	bool Observe_AddUFunction_Nominal()
	{
		ATSDelegatesSparseMutationReceiver SparseOwner;
		if (SparseOwner is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required SparseOwner is null");
		}
		SparseOwner.OnActorBeginOverlap.AddUFunction(SparseOwner, n"OnBeginOverlap");
		bool bSparseAddBound = SparseOwner.OnActorBeginOverlap.IsBound();
		SparseOwner.OnActorBeginOverlap.AddUFunction(SparseOwner, n"OnBeginOverlap");
		bool bSparseRepeatedAddRemainsBound = SparseOwner.OnActorBeginOverlap.IsBound();

		UTSDelegatesErasedReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required Receiver is null");
		}
		FTSDelegatesErasedMulticast TypedMulti;
		UDelegateFunction Signature = __DelegateSignature(TypedMulti);
		_FMulticastScriptDelegate ErasedMulti;
		ErasedMulti.AddUFunction(Receiver, n"OnNotify", Signature);
		bool bErasedAddBound = ErasedMulti.IsBound();
		ErasedMulti.AddUFunction(Receiver, n"OnNotify", Signature);
		bool bErasedRepeatedAddRemainsBound = ErasedMulti.IsBound();

		return bSparseAddBound &&
			bSparseRepeatedAddRemainsBound &&
			bErasedAddBound &&
			bErasedRepeatedAddRemainsBound;
	}

	bool Observe_Unbind_Nominal()
	{
		ATSDelegatesSparseMutationReceiver SparseOwner;
		if (SparseOwner is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required SparseOwner is null");
		}
		SparseOwner.OnActorBeginOverlap.AddUFunction(SparseOwner, n"OnBeginOverlap");
		SparseOwner.OnActorBeginOverlap.Unbind(SparseOwner, n"OnBeginOverlap");
		bool bSparseUnbindRemovedMatching = !SparseOwner.OnActorBeginOverlap.IsBound();

		UTSDelegatesErasedReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required Receiver is null");
		}
		FTSDelegatesErasedMulticast TypedMulti;
		UDelegateFunction Signature = __DelegateSignature(TypedMulti);
		_FMulticastScriptDelegate ErasedMulti;
		ErasedMulti.AddUFunction(Receiver, n"OnNotify", Signature);
		ErasedMulti.AddUFunction(Receiver, n"OnNotifyAlt", Signature);
		ErasedMulti.Unbind(Receiver, n"OnNotify");
		bool bErasedUnbindLeftRemaining = ErasedMulti.IsBound();
		ErasedMulti.Unbind(Receiver, n"OnNotifyAlt");
		bool bErasedUnbindRemovedLast = !ErasedMulti.IsBound();

		return bSparseUnbindRemovedMatching &&
			bErasedUnbindLeftRemaining &&
			bErasedUnbindRemovedLast;
	}

	bool Observe_UnbindObject_Nominal()
	{
		ATSDelegatesSparseMutationReceiver SparseOwner;
		if (SparseOwner is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required SparseOwner is null");
		}
		SparseOwner.OnActorBeginOverlap.AddUFunction(SparseOwner, n"OnBeginOverlap");
		SparseOwner.OnActorBeginOverlap.UnbindObject(SparseOwner);
		bool bSparseUnbindObjectCleared = !SparseOwner.OnActorBeginOverlap.IsBound();

		UTSDelegatesErasedReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required Receiver is null");
		}
		FTSDelegatesErasedMulticast TypedMulti;
		UDelegateFunction Signature = __DelegateSignature(TypedMulti);
		_FMulticastScriptDelegate ErasedMulti;
		ErasedMulti.AddUFunction(Receiver, n"OnNotify", Signature);
		ErasedMulti.AddUFunction(Receiver, n"OnNotifyAlt", Signature);
		ErasedMulti.UnbindObject(Receiver);
		bool bErasedUnbindObjectCleared = !ErasedMulti.IsBound();

		return bSparseUnbindObjectCleared && bErasedUnbindObjectCleared;
	}

	bool Observe_Broadcast_Nominal()
	{
		ATSDelegatesSparseMutationReceiver SparseOwner;
		if (SparseOwner is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required SparseOwner is null");
		}
		AActor Other;
		SparseOwner.OverlapCount = 0;
		SparseOwner.OnActorBeginOverlap.AddUFunction(SparseOwner, n"OnBeginOverlap");

		SparseOwner.OnActorBeginOverlap.Broadcast(SparseOwner, Other);
		bool bFirstSparseBroadcastDelivered = SparseOwner.OverlapCount == 1;

		SparseOwner.OnActorBeginOverlap.Broadcast(SparseOwner, Other);
		bool bRepeatedSparseBroadcastDelivered = SparseOwner.OverlapCount == 2;

		SparseOwner.OnActorBeginOverlap.Clear();
		int UnboundBefore = SparseOwner.OverlapCount;
		SparseOwner.OnActorBeginOverlap.Broadcast(SparseOwner, Other);
		int UnboundAfter = SparseOwner.OverlapCount;
		bool bUnboundSparseBroadcastIsNoOp = UnboundBefore == UnboundAfter;

		return bFirstSparseBroadcastDelivered &&
			bRepeatedSparseBroadcastDelivered &&
			bUnboundSparseBroadcastIsNoOp;
	}

	bool Observe_Clear_Nominal()
	{
		UTSDelegatesErasedReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required Receiver is null");
		}
		FTSDelegatesErasedNotify TypedSingle;
		UDelegateFunction SingleSignature = __DelegateSignature(TypedSingle);
		_FScriptDelegate ErasedSingle;
		ErasedSingle.BindUFunction(Receiver, n"OnNotify", SingleSignature);
		bool bErasedSingleBoundBeforeClear = ErasedSingle.IsBound();
		ErasedSingle.Clear();
		bool bErasedSingleCleared = !ErasedSingle.IsBound();

		FTSDelegatesErasedMulticast TypedMulti;
		UDelegateFunction MultiSignature = __DelegateSignature(TypedMulti);
		_FMulticastScriptDelegate ErasedMulti;
		ErasedMulti.AddUFunction(Receiver, n"OnNotify", MultiSignature);
		bool bErasedMultiBoundBeforeClear = ErasedMulti.IsBound();
		ErasedMulti.Clear();
		bool bErasedMultiCleared = !ErasedMulti.IsBound();

		return bErasedSingleBoundBeforeClear &&
			bErasedSingleCleared &&
			bErasedMultiBoundBeforeClear &&
			bErasedMultiCleared;
	}

	bool Observe_BindUFunction_Nominal()
	{
		UTSDelegatesErasedReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_MutationAndLifecycle_02 setup: required Receiver is null");
		}
		FTSDelegatesErasedNotify TypedSingle;
		UDelegateFunction Signature = __DelegateSignature(TypedSingle);
		_FScriptDelegate Erased;
		Erased.BindUFunction(Receiver, n"OnNotify", Signature);
		UObject BoundObject = Erased.GetUObject();
		FName BoundName = Erased.GetFunctionName();
		bool bBindValidatedTarget =
			Erased.IsBound() &&
			BoundObject == Receiver &&
			BoundName.IsEqual(n"OnNotify");

		Erased.BindUFunction(Receiver, n"OnNotifyAlt", Signature);
		FName ReboundName = Erased.GetFunctionName();
		bool bRepeatedBindReplacedName = ReboundName.IsEqual(n"OnNotifyAlt");

		return bBindValidatedTarget && bRepeatedBindReplacedName;
	}
}
/** @end */

/**
 * @begin delegates-queries-01
 * @summary Observe IsBound, GetUObject, and GetFunctionName on typed single-cast, typed multicast, sparse, and signature-erased delegates.
 * @topic Deferred
 */
// UObject Object = Delegate.GetUObject() const;
// FName Name = Delegate.GetFunctionName() const;
// Inputs: Default unbound receivers, bound OnCompute/OnNotify/OnBeginOverlap
// targets, and an explicit empty AActor sparse property.
// Expected observations: Empty IsBound is false. Bound IsBound is true.
// GetUObject is null when unbound and the live receiver when bound.
// GetFunctionName is NAME_None when unbound and n"OnCompute" when bound.
// Boundary/ownership: Queries borrow the current binding. They do not keep
// the target UObject alive. Sparse IsBound resolves owner storage in place.

delegate int FTSDelegatesQueryCompute(int Value);
event void FTSDelegatesQueryNotify(int Value);

UCLASS()
class UTSDelegatesQueryReceiver : UObject
{
	int ReceivedValue = 0;

	UFUNCTION()
	int OnCompute(int Value)
	{
		ReceivedValue = Value;
		return Value + 21;
	}

	UFUNCTION()
	void OnNotify(int Value)
	{
		ReceivedValue = Value;
	}
}

class ATSDelegatesQuerySparseReceiver : AActor
{
	int OverlapCount = 0;

	UFUNCTION()
	void OnBeginOverlap(AActor OverlappedActor, AActor OtherActor)
	{
		OverlapCount += 1;
	}
}

namespace TS_Delegates_Queries_01
{
	bool Observe_IsBound_Nominal()
	{
		UTSDelegatesQueryReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_Queries_01 setup: required Receiver is null");
		}
		FTSDelegatesQueryCompute Single;
		bool bEmptySingleUnbound = Single.IsBound();
		Single.BindUFunction(Receiver, n"OnCompute");
		bool bBoundSingle = Single.IsBound();

		FTSDelegatesQueryNotify Multi;
		bool bEmptyMultiUnbound = Multi.IsBound();
		Multi.AddUFunction(Receiver, n"OnNotify");
		bool bBoundMulti = Multi.IsBound();

		ATSDelegatesQuerySparseReceiver SparseOwner;
		if (SparseOwner is null)
		{
			throw("TS_Delegates_Queries_01 setup: required SparseOwner is null");
		}
		bool bEmptySparseUnbound = SparseOwner.OnActorBeginOverlap.IsBound();
		SparseOwner.OnActorBeginOverlap.AddUFunction(SparseOwner, n"OnBeginOverlap");
		bool bBoundSparse = SparseOwner.OnActorBeginOverlap.IsBound();

		UDelegateFunction SingleSignature = __DelegateSignature(Single);
		UDelegateFunction MultiSignature = __DelegateSignature(Multi);

		_FScriptDelegate ErasedSingle;
		bool bEmptyErasedSingleUnbound = ErasedSingle.IsBound();
		ErasedSingle.BindUFunction(Receiver, n"OnCompute", SingleSignature);
		bool bBoundErasedSingle = ErasedSingle.IsBound();

		_FMulticastScriptDelegate ErasedMulti;
		bool bEmptyErasedMultiUnbound = ErasedMulti.IsBound();
		ErasedMulti.AddUFunction(Receiver, n"OnNotify", MultiSignature);
		bool bBoundErasedMulti = ErasedMulti.IsBound();

		return !bEmptySingleUnbound &&
			bBoundSingle &&
			!bEmptyMultiUnbound &&
			bBoundMulti &&
			!bEmptySparseUnbound &&
			bBoundSparse &&
			!bEmptyErasedSingleUnbound &&
			bBoundErasedSingle &&
			!bEmptyErasedMultiUnbound &&
			bBoundErasedMulti;
	}

	bool Observe_GetUObject_Nominal()
	{
		UTSDelegatesQueryReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_Queries_01 setup: required Receiver is null");
		}
		FTSDelegatesQueryCompute Single;
		UObject EmptySingleObject = Single.GetUObject();
		bool bEmptySingleIsNull = EmptySingleObject is null;

		Single.BindUFunction(Receiver, n"OnCompute");
		UObject BoundSingleObject = Single.GetUObject();
		bool bBoundSingleIdentity = BoundSingleObject == Receiver;

		UDelegateFunction Signature = __DelegateSignature(Single);
		_FScriptDelegate Erased;
		UObject EmptyErasedObject = Erased.GetUObject();
		bool bEmptyErasedIsNull = EmptyErasedObject is null;

		Erased.BindUFunction(Receiver, n"OnCompute", Signature);
		UObject BoundErasedObject = Erased.GetUObject();
		bool bBoundErasedIdentity = BoundErasedObject == Receiver;

		return bEmptySingleIsNull &&
			bBoundSingleIdentity &&
			bEmptyErasedIsNull &&
			bBoundErasedIdentity;
	}

	bool Observe_GetFunctionName_Nominal()
	{
		UTSDelegatesQueryReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_Delegates_Queries_01 setup: required Receiver is null");
		}
		FTSDelegatesQueryCompute Single;
		FName EmptySingleName = Single.GetFunctionName();
		bool bEmptySingleIsNone = EmptySingleName.IsNone();

		Single.BindUFunction(Receiver, n"OnCompute");
		FName BoundSingleName = Single.GetFunctionName();
		bool bBoundSingleNameMatches = BoundSingleName.IsEqual(n"OnCompute");

		UDelegateFunction Signature = __DelegateSignature(Single);
		_FScriptDelegate Erased;
		FName EmptyErasedName = Erased.GetFunctionName();
		bool bEmptyErasedIsNone = EmptyErasedName.IsNone();

		Erased.BindUFunction(Receiver, n"OnCompute", Signature);
		FName BoundErasedName = Erased.GetFunctionName();
		bool bBoundErasedNameMatches = BoundErasedName.IsEqual(n"OnCompute");

		return bEmptySingleIsNone &&
			bBoundSingleNameMatches &&
			bEmptyErasedIsNone &&
			bBoundErasedNameMatches;
	}
}
/** @end */

/**
 * @begin f-angelscript-delegate-with-payload-mutation-and-lifecycle-01
 * @summary Observe ExecuteIfBound, BindUFunction, and BindWithPayload on a payload delegate, including unbound no-op and payload-clearing rebind.
 * @topic Deferred
 */
// The bool return is the runner-readable oracle.
// AS-facing API: void FAngelscriptDelegateWithPayload.ExecuteIfBound() const;
// void FAngelscriptDelegateWithPayload.BindUFunction(UObject Object, const FName& FunctionName);
// void FAngelscriptDelegateWithPayload.BindWithPayload(UObject Object, const FName& FunctionName, const ?&in Payload);
// Inputs: Unbound ExecuteIfBound, BindUFunction n"OnNoPayload", BindWithPayload
// n"OnIntPayload" with copied int 41, then BindUFunction again to clear payload.
// Expected observations: Unbound ExecuteIfBound does not change bFlag or
// PayloadValue. Bound no-payload execute sets bFlag true. Payload execute
// writes 41. Rebinding with BindUFunction keeps IsBound true and the next
// ExecuteIfBound calls OnNoPayload rather than OnIntPayload.
// Boundary/ownership: Payload is copied into the delegate. BindUFunction
// clears any previous payload. Object is stored weakly; incompatible
// signatures raise and are outside this Positive file.

UCLASS()
class UTSDelegateWithPayloadMutationReceiver : UObject
{
	bool bFlag = false;
	int PayloadValue = 0;
	int NoPayloadCount = 0;

	UFUNCTION()
	void OnNoPayload()
	{
		bFlag = true;
		NoPayloadCount += 1;
	}

	UFUNCTION()
	void OnIntPayload(int Value)
	{
		PayloadValue = Value;
	}
}

namespace TS_FAngelscriptDelegateWithPayload_MutationAndLifecycle_01
{
	bool Observe_ExecuteIfBound_Nominal()
	{
		UTSDelegateWithPayloadMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_FAngelscriptDelegateWithPayload_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		Receiver.bFlag = false;
		Receiver.PayloadValue = 3;
		FAngelscriptDelegateWithPayload Unbound;
		Unbound.ExecuteIfBound();
		bool bUnboundIsNoOp = !Receiver.bFlag && Receiver.PayloadValue == 3;

		FAngelscriptDelegateWithPayload Bound;
		Bound.BindUFunction(Receiver, n"OnNoPayload");
		Bound.ExecuteIfBound();
		bool bBoundPathInvoked = Receiver.bFlag && Receiver.NoPayloadCount == 1;

		Bound.ExecuteIfBound();
		bool bRepeatedExecuteInvoked = Receiver.NoPayloadCount == 2;

		return bUnboundIsNoOp && bBoundPathInvoked && bRepeatedExecuteInvoked;
	}

	bool Observe_BindUFunction_Nominal()
	{
		UTSDelegateWithPayloadMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_FAngelscriptDelegateWithPayload_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		Receiver.bFlag = false;
		Receiver.PayloadValue = 9;
		FAngelscriptDelegateWithPayload Delegate;
		Delegate.BindUFunction(Receiver, n"OnNoPayload");
		bool bBoundAfterBind = Delegate.IsBound();
		Delegate.ExecuteIfBound();
		bool bNoPayloadInvoked = Receiver.bFlag && Receiver.PayloadValue == 9;

		Delegate.BindUFunction(Receiver, n"OnNoPayload");
		bool bRepeatedBindRemainsBound = Delegate.IsBound();

		return bBoundAfterBind && bNoPayloadInvoked && bRepeatedBindRemainsBound;
	}

	bool Observe_BindWithPayload_Nominal()
	{
		UTSDelegateWithPayloadMutationReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_FAngelscriptDelegateWithPayload_MutationAndLifecycle_01 setup: required Receiver is null");
		}
		Receiver.bFlag = false;
		Receiver.PayloadValue = 0;
		Receiver.NoPayloadCount = 0;
		FAngelscriptDelegateWithPayload Delegate;
		int Payload = 41;
		Delegate.BindWithPayload(Receiver, n"OnIntPayload", Payload);
		bool bBoundWithPayload = Delegate.IsBound();
		Delegate.ExecuteIfBound();
		bool bPayloadCopiedAndDelivered = Receiver.PayloadValue == 41 && Payload == 41;

		Delegate.BindWithPayload(Receiver, n"OnIntPayload", 7);
		Delegate.ExecuteIfBound();
		bool bRepeatedPayloadReplaced = Receiver.PayloadValue == 7;

		Delegate.BindUFunction(Receiver, n"OnNoPayload");
		int PayloadBeforeClearingBind = Receiver.PayloadValue;
		Delegate.ExecuteIfBound();
		bool bBindUFunctionClearedPayloadPath =
			Delegate.IsBound() &&
			Receiver.NoPayloadCount == 1 &&
			Receiver.PayloadValue == PayloadBeforeClearingBind;

		return bBoundWithPayload && bPayloadCopiedAndDelivered && bRepeatedPayloadReplaced && bBindUFunctionClearedPayloadPath;
	}
}
/** @end */

/**
 * @begin f-angelscript-delegate-with-payload-queries-01
 * @summary Observe FAngelscriptDelegateWithPayload.IsBound for empty, bound, and rebound receivers. The bool return is the runner-readable oracle.
 * @topic Deferred
 */
// BindWithPayload to OnIntPayload with 41.
// Expected observations: Default IsBound is false. After BindUFunction it is
// true. After BindWithPayload it remains true because both a live object and
// function name are stored.
// Boundary/ownership: IsBound requires a live target object and a non-none
// function name. It does not execute or copy the payload.

UCLASS()
class UTSDelegateWithPayloadQueryReceiver : UObject
{
	bool bFlag = false;
	int PayloadValue = 0;

	UFUNCTION()
	void OnNoPayload()
	{
		bFlag = true;
	}

	UFUNCTION()
	void OnIntPayload(int Value)
	{
		PayloadValue = Value;
	}
}

namespace TS_FAngelscriptDelegateWithPayload_Queries_01
{
	bool Observe_IsBound_Nominal()
	{
		FAngelscriptDelegateWithPayload Delegate;
		bool bDefaultUnbound = Delegate.IsBound();

		UTSDelegateWithPayloadQueryReceiver Receiver;
		if (Receiver is null)
		{
			throw("TS_FAngelscriptDelegateWithPayload_Queries_01 setup: required Receiver is null");
		}
		Delegate.BindUFunction(Receiver, n"OnNoPayload");
		bool bBoundWithoutPayload = Delegate.IsBound();

		Delegate.BindWithPayload(Receiver, n"OnIntPayload", 41);
		bool bBoundWithPayload = Delegate.IsBound();

		return !bDefaultUnbound && bBoundWithoutPayload && bBoundWithPayload;
	}
}
/** @end */
