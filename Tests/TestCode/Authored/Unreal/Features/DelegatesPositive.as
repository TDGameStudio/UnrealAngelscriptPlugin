/**
 * @summary Migrated Features DelegatesPositive scenarios (104 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin add-u-function
 * @summary AddUFunction binds a named handler onto a multicast event. The event starts unbound, becomes bound after Setup, and binding on one actor leaves another unbound.
 * @topic Deferred
 */
// A multicast event that reports an integer change.
event void FOnChangedBind(int Val);

class ADelBindAddActor : AActor
{
	UPROPERTY()
	FOnChangedBind OnChanged;

	// The named handler bound by AddUFunction.
	void HandleChanged(int Val)
	{
	}

	// Binds HandleChanged onto OnChanged.
	void Setup()
	{
		OnChanged.AddUFunction(this, n"HandleChanged");
	}
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnChanged is unbound.
	UFUNCTION()
	bool AddUFunctionDefaultUnbound(ADelBindAddActor Actor)
	{
		if (Actor is null)
		{
			throw("AddUFunction setup: required Actor is null");
		}
		return !Actor.OnChanged.IsBound();
	}

	// Observe that Setup binds the handler.
	UFUNCTION()
	bool AddUFunctionBoundAfterSetup(ADelBindAddActor Actor)
	{
		if (Actor is null)
		{
			throw("AddUFunction setup: required Actor is null");
		}
		Actor.Setup();
		return Actor.OnChanged.IsBound();
	}

	// Observe that binding and broadcasting on one actor leaves the other unbound.
	UFUNCTION()
	bool AddUFunctionCopyIndependence(ADelBindAddActor First, ADelBindAddActor Second)
	{
		if (First is null)
		{
			throw("AddUFunction setup: required First is null");
		}
		if (Second is null)
		{
			throw("AddUFunction setup: required Second is null");
		}
		First.Setup();
		First.OnChanged.Broadcast(0);
		if (!First.OnChanged.IsBound())
		{
			return false;
		}
		return !Second.OnChanged.IsBound();
	}
}
/** @end */

/**
 * @begin bind-to-non-existent-function
 * @summary BindUFunction is a runtime dynamic bind and does not validate the function name at compile time. C++ compile-fail is DISABLED (#as-engine-behavior); this program compiles. Setup is kept as declared and is not invoked.
 * @topic Deferred
 */
// A parameterless void unicast bound to a missing handler name.
delegate void FOnActionBadFunc();

class ADelBadFuncActor : AActor
{
	UPROPERTY()
	FOnActionBadFunc OnAction;

	// Binds a function name that does not exist. Not invoked from the observers.
	void Setup()
	{
		OnAction.BindUFunction(this, n"NonExistentHandler");
	}
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnAction is unbound.
	UFUNCTION()
	bool BindToNonExistentFunctionDefaultUnbound(ADelBadFuncActor Actor)
	{
		if (Actor is null)
		{
			throw("BindToNonExistentFunction setup: required Actor is null");
		}
		return !Actor.OnAction.IsBound();
	}

	// Observe that two actor instances each start unbound and are distinct.
	UFUNCTION()
	bool BindToNonExistentFunctionTwoLocalsIndependent(ADelBadFuncActor First, ADelBadFuncActor Second)
	{
		if (First is null)
		{
			throw("BindToNonExistentFunction setup: required First is null");
		}
		if (Second is null)
		{
			throw("BindToNonExistentFunction setup: required Second is null");
		}
		if (First.OnAction.IsBound())
		{
			return false;
		}
		if (Second.OnAction.IsBound())
		{
			return false;
		}
		return First != Second;
	}
}
/** @end */

/**
 * @begin bind-u-function
 * @summary BindUFunction binds a named handler onto a unicast delegate. The delegate starts unbound, becomes bound after Setup, and binding on one actor leaves another unbound.
 * @topic Deferred
 */
// A parameterless void unicast.
delegate void FOnActionBind();

class ADelBindActor : AActor
{
	UPROPERTY()
	FOnActionBind OnAction;

	// The named handler bound by BindUFunction.
	void HandleAction()
	{
	}

	// Binds HandleAction onto OnAction.
	void Setup()
	{
		OnAction.BindUFunction(this, n"HandleAction");
	}
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnAction is unbound.
	UFUNCTION()
	bool BindUFunctionDefaultUnbound(ADelBindActor Actor)
	{
		if (Actor is null)
		{
			throw("BindUFunction setup: required Actor is null");
		}
		return !Actor.OnAction.IsBound();
	}

	// Observe that Setup binds the handler.
	UFUNCTION()
	bool BindUFunctionBoundAfterSetup(ADelBindActor Actor)
	{
		if (Actor is null)
		{
			throw("BindUFunction setup: required Actor is null");
		}
		Actor.Setup();
		return Actor.OnAction.IsBound();
	}

	// Observe that binding on one actor leaves the other unbound.
	UFUNCTION()
	bool BindUFunctionCopyIndependence(ADelBindActor First, ADelBindActor Second)
	{
		if (First is null)
		{
			throw("BindUFunction setup: required First is null");
		}
		if (Second is null)
		{
			throw("BindUFunction setup: required Second is null");
		}
		First.Setup();
		if (!First.OnAction.IsBound())
		{
			return false;
		}
		return !Second.OnAction.IsBound();
	}
}
/** @end */

/**
 * @begin broadcast
 * @summary Broadcast(42) on a multicast event. The event starts unbound; Fire on an unbound event is a no-op; Broadcast(0) is the zero boundary; two instances stay independent.
 * @topic Deferred
 */
// A multicast event that reports an integer value.
event void FOnChangedBroadcast(int Val);

class ADelBroadcastActor : AActor
{
	UPROPERTY()
	FOnChangedBroadcast OnChanged;

	// Broadcasts 42 on OnChanged.
	void Fire()
	{
		OnChanged.Broadcast(42);
	}
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnChanged is unbound.
	UFUNCTION()
	bool BroadcastDefaultUnbound(ADelBroadcastActor Actor)
	{
		if (Actor is null)
		{
			throw("Broadcast setup: required Actor is null");
		}
		return !Actor.OnChanged.IsBound();
	}

	// Observe that Fire and Broadcast(0) on an unbound event are no-ops.
	UFUNCTION()
	void BroadcastUnboundFireIsNoOp(ADelBroadcastActor Actor)
	{
		if (Actor is null)
		{
			throw("Broadcast setup: required Actor is null");
		}
		Actor.Fire();
		Actor.OnChanged.Broadcast(0);
	}

	// Observe that Fire on one actor leaves the other unbound.
	UFUNCTION()
	bool BroadcastTwoLocalsIndependent(ADelBroadcastActor First, ADelBroadcastActor Second)
	{
		if (First is null)
		{
			throw("Broadcast setup: required First is null");
		}
		if (Second is null)
		{
			throw("Broadcast setup: required Second is null");
		}
		First.Fire();
		if (First.OnChanged.IsBound())
		{
			return false;
		}
		return !Second.OnChanged.IsBound();
	}
}
/** @end */

/**
 * @begin delegate-declaration-parsed
 * @summary The preprocessor records event and delegate descriptors. Entry returns 7 so the module is executable; both declared types start unbound.
 * @topic Deferred
 */
// A multicast event that reports a new health value.
event void FOnHealthChanged(float NewHealth);

// A unicast that reports damage amount and instigator.
delegate void FOnDamageReceived(float Amount, AActor Instigator);

namespace DelegatesTest
{
	// The C++ execution oracle: a constant 7.
	UFUNCTION()
	int Entry()
	{
		return 7;
	}

	// Observe that Entry returns 7.
	UFUNCTION()
	int DelegateDeclarationParsedEntry()
	{
		return Entry();
	}

	// Observe that a default-constructed FOnHealthChanged is unbound.
	UFUNCTION()
	bool OnHealthChangedDefaultUnbound()
	{
		FOnHealthChanged Changed;
		return !Changed.IsBound();
	}

	// Observe that a default-constructed FOnDamageReceived is unbound.
	UFUNCTION()
	bool OnDamageReceivedDefaultUnbound()
	{
		FOnDamageReceived Received;
		return !Received.IsBound();
	}
}
/** @end */

/**
 * @begin delegate-execute-if-bound-returns-default-value
 * @summary ExecuteIfBound on an unbound unicast returns the type's default. Entry returns 0 for int; EntryBool returns 0 for false; two unbound int delegates stay 0 independently.
 * @topic Deferred
 */
// A unicast that returns int.
delegate int FRuntimeValueDelegate();

// A unicast that returns bool.
delegate bool FRuntimeBoolDelegate();

namespace DelegatesTest
{
	// The C++ int oracle: ExecuteIfBound on an unbound int delegate.
	UFUNCTION()
	int Entry()
	{
		FRuntimeValueDelegate Delegate;
		return Delegate.ExecuteIfBound();
	}

	// The C++ bool oracle: ExecuteIfBound on an unbound bool delegate as 0 or 1.
	UFUNCTION()
	int EntryBool()
	{
		FRuntimeBoolDelegate Delegate;
		return Delegate.ExecuteIfBound() ? 1 : 0;
	}

	// Observe the unbound int default.
	UFUNCTION()
	int UnboundIntDefault()
	{
		return Entry();
	}

	// Observe the unbound bool default.
	UFUNCTION()
	int UnboundBoolDefault()
	{
		return EntryBool();
	}

	// Observe that two unbound int delegates each return 0.
	UFUNCTION()
	int UnboundIntCopyIndependence()
	{
		FRuntimeValueDelegate First;
		FRuntimeValueDelegate Second;
		return First.ExecuteIfBound() + Second.ExecuteIfBound();
	}
}
/** @end */

/**
 * @begin delegate-execute-reports-unbound-runtime-error
 * @summary Execute on an unbound unicast compiles, then raises a script exception at runtime. Entry is the C++ execution oracle.
 * @topic Deferred
 */
// A unicast that returns int.
delegate int FRuntimeValueDelegate();

namespace DelegatesTest
{
	// The C++ execution oracle: Execute on an unbound delegate.
	UFUNCTION()
	int Entry()
	{
		FRuntimeValueDelegate Delegate;
		return Delegate.Execute();
	}
}
/** @end */

/**
 * @begin delegate-void
 * @summary A void unicast delegate declared at script scope and stored on an actor. The member starts unbound, and two actor instances do not share that state.
 * @topic Deferred
 */
// A parameterless void unicast.
delegate void FOnActionBasic();

class ADelDeclBasicActor : AActor
{
	UPROPERTY()
	FOnActionBasic OnAction;
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnAction is unbound.
	UFUNCTION()
	bool DelegateVoidDefaultUnbound(ADelDeclBasicActor Actor)
	{
		if (Actor is null)
		{
			throw("DelegateVoid setup: required Actor is null");
		}
		return !Actor.OnAction.IsBound();
	}

	// Observe that two actor instances each start unbound and are distinct.
	UFUNCTION()
	bool DelegateVoidTwoLocalsIndependent(ADelDeclBasicActor First, ADelDeclBasicActor Second)
	{
		if (First is null)
		{
			throw("DelegateVoid setup: required First is null");
		}
		if (Second is null)
		{
			throw("DelegateVoid setup: required Second is null");
		}
		if (First.OnAction.IsBound())
		{
			return false;
		}
		if (Second.OnAction.IsBound())
		{
			return false;
		}
		return First != Second;
	}
}
/** @end */

/**
 * @begin delegate-without-f-prefix
 * @summary AngelScript does not enforce an F prefix on delegate type names. C++ compile-fail is DISABLED (#as-engine-behavior); this program compiles. OnAction starts unbound, and two locals stay independent.
 * @topic Deferred
 */
// A void unicast whose type name has no F prefix.
delegate void OnAction();

namespace DelegatesTest
{
	// Observe that a default-constructed OnAction is unbound.
	UFUNCTION()
	bool DelegateWithoutFPrefixDefaultUnbound()
	{
		OnAction Notify;
		return !Notify.IsBound();
	}

	// Observe that two locals start unbound independently.
	UFUNCTION()
	bool DelegateWithoutFPrefixTwoLocalsIndependent()
	{
		OnAction First;
		OnAction Second;
		if (First.IsBound())
		{
			return false;
		}
		return !Second.IsBound();
	}
}
/** @end */

/**
 * @begin delegate-with-params
 * @summary A unicast delegate with an int and an AActor parameter, stored on an actor. The member starts unbound, and two actor instances do not share that state.
 * @topic Deferred
 */
// A unicast that reports damage amount and instigator.
delegate void FOnDamage(int Amount, AActor Instigator);

class ADelDeclParamActor : AActor
{
	UPROPERTY()
	FOnDamage OnDamage;
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnDamage is unbound.
	UFUNCTION()
	bool DelegateWithParamsDefaultUnbound(ADelDeclParamActor Actor)
	{
		if (Actor is null)
		{
			throw("DelegateWithParams setup: required Actor is null");
		}
		return !Actor.OnDamage.IsBound();
	}

	// Observe that two actor instances each start unbound and are distinct.
	UFUNCTION()
	bool DelegateWithParamsTwoLocalsIndependent(ADelDeclParamActor First, ADelDeclParamActor Second)
	{
		if (First is null)
		{
			throw("DelegateWithParams setup: required First is null");
		}
		if (Second is null)
		{
			throw("DelegateWithParams setup: required Second is null");
		}
		if (First.OnDamage.IsBound())
		{
			return false;
		}
		if (Second.OnDamage.IsBound())
		{
			return false;
		}
		return First != Second;
	}
}
/** @end */

/**
 * @begin delegate-with-return
 * @summary A unicast delegate that returns bool from an action id, stored on an actor. The member starts unbound, and two actor instances do not share that state.
 * @topic Deferred
 */
// A unicast that validates an action id.
delegate bool FValidateAction(int ActionId);

class ADelDeclReturnActor : AActor
{
	UPROPERTY()
	FValidateAction Validator;
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's Validator is unbound.
	UFUNCTION()
	bool DelegateWithReturnDefaultUnbound(ADelDeclReturnActor Actor)
	{
		if (Actor is null)
		{
			throw("DelegateWithReturn setup: required Actor is null");
		}
		return !Actor.Validator.IsBound();
	}

	// Observe that two actor instances each start unbound and are distinct.
	UFUNCTION()
	bool DelegateWithReturnTwoLocalsIndependent(ADelDeclReturnActor First, ADelDeclReturnActor Second)
	{
		if (First is null)
		{
			throw("DelegateWithReturn setup: required First is null");
		}
		if (Second is null)
		{
			throw("DelegateWithReturn setup: required Second is null");
		}
		if (First.Validator.IsBound())
		{
			return false;
		}
		if (Second.Validator.IsBound())
		{
			return false;
		}
		return First != Second;
	}
}
/** @end */

/**
 * @begin event-multicast
 * @summary A multicast event carrying a float health payload, stored on an actor. The member starts unbound; an unbound Broadcast is a no-op; two instances stay independent after a Broadcast on one of them.
 * @topic Deferred
 */
// A multicast event that reports a new health value.
event void FOnHealthChanged(float NewHealth);

class ADelDeclEventActor : AActor
{
	UPROPERTY()
	FOnHealthChanged OnHealthChanged;
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnHealthChanged is unbound.
	UFUNCTION()
	bool EventMulticastDefaultUnbound(ADelDeclEventActor Actor)
	{
		if (Actor is null)
		{
			throw("EventMulticast setup: required Actor is null");
		}
		return !Actor.OnHealthChanged.IsBound();
	}

	// Observe that broadcasting 0.0 on an unbound event is a no-op.
	UFUNCTION()
	void EventMulticastEmptyBroadcastNoOp(ADelDeclEventActor Actor)
	{
		if (Actor is null)
		{
			throw("EventMulticast setup: required Actor is null");
		}
		Actor.OnHealthChanged.Broadcast(0.0);
	}

	// Observe that broadcasting on one actor leaves the other unbound.
	UFUNCTION()
	bool EventMulticastTwoLocalsIndependent(ADelDeclEventActor First, ADelDeclEventActor Second)
	{
		if (First is null)
		{
			throw("EventMulticast setup: required First is null");
		}
		if (Second is null)
		{
			throw("EventMulticast setup: required Second is null");
		}
		First.OnHealthChanged.Broadcast(1.0);
		if (First.OnHealthChanged.IsBound())
		{
			return false;
		}
		return !Second.OnHealthChanged.IsBound();
	}
}
/** @end */

/**
 * @begin event-multi-param
 * @summary A multicast event with FString, int, and bool parameters, stored on an actor. The member starts unbound; an empty-string Broadcast is a no-op; two instances stay independent after a Broadcast on one of them.
 * @topic Deferred
 */
// A multicast event carrying a name, a data integer, and an importance flag.
event void FOnGameEvent(FString EventName, int Data, bool bImportant);

class ADelDeclEventMultiActor : AActor
{
	UPROPERTY()
	FOnGameEvent OnGameEvent;
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnGameEvent is unbound.
	UFUNCTION()
	bool EventMultiParamDefaultUnbound(ADelDeclEventMultiActor Actor)
	{
		if (Actor is null)
		{
			throw("EventMultiParam setup: required Actor is null");
		}
		return !Actor.OnGameEvent.IsBound();
	}

	// Observe that broadcasting empty values on an unbound event is a no-op.
	UFUNCTION()
	void EventMultiParamEmptyBroadcastNoOp(ADelDeclEventMultiActor Actor)
	{
		if (Actor is null)
		{
			throw("EventMultiParam setup: required Actor is null");
		}
		Actor.OnGameEvent.Broadcast("", 0, false);
	}

	// Observe that broadcasting on one actor leaves the other unbound.
	UFUNCTION()
	bool EventMultiParamTwoLocalsIndependent(ADelDeclEventMultiActor First, ADelDeclEventMultiActor Second)
	{
		if (First is null)
		{
			throw("EventMultiParam setup: required First is null");
		}
		if (Second is null)
		{
			throw("EventMultiParam setup: required Second is null");
		}
		First.OnGameEvent.Broadcast("Fire", 1, true);
		if (First.OnGameEvent.IsBound())
		{
			return false;
		}
		return !Second.OnGameEvent.IsBound();
	}
}
/** @end */

/**
 * @begin event-without-f-prefix
 * @summary AngelScript does not enforce an F prefix on event type names. C++ compile-fail is DISABLED (#as-engine-behavior); this program compiles. OnChanged starts unbound; Broadcast(0) is the zero boundary; two locals stay.
 * @topic Deferred
 */
// A multicast event whose type name has no F prefix.
event void OnChanged(int X);

namespace DelegatesTest
{
	// Observe that a default-constructed OnChanged is unbound.
	UFUNCTION()
	bool EventWithoutFPrefixDefaultUnbound()
	{
		OnChanged Notify;
		return !Notify.IsBound();
	}

	// Observe that Broadcast(0) on an unbound event is a no-op.
	UFUNCTION()
	void EventWithoutFPrefixZeroBroadcastNoOp()
	{
		OnChanged Notify;
		Notify.Broadcast(0);
	}

	// Observe that broadcasting on one local leaves the other unbound.
	UFUNCTION()
	bool EventWithoutFPrefixTwoLocalsIndependent()
	{
		OnChanged First;
		OnChanged Second;
		First.Broadcast(1);
		if (First.IsBound())
		{
			return false;
		}
		return !Second.IsBound();
	}
}
/** @end */

/**
 * @begin execute-if-bound
 * @summary ExecuteIfBound on an unbound unicast is a no-op. The delegate starts unbound; Fire does not throw; two instances stay independent.
 * @topic Deferred
 */
// A parameterless void unicast.
delegate void FOnActionExec();

class ADelExecActor : AActor
{
	UPROPERTY()
	FOnActionExec OnAction;

	// Calls ExecuteIfBound on OnAction.
	void Fire()
	{
		OnAction.ExecuteIfBound();
	}
}

namespace DelegatesTest
{
	// Observe that a freshly constructed actor's OnAction is unbound.
	UFUNCTION()
	bool ExecuteIfBoundDefaultUnbound(ADelExecActor Actor)
	{
		if (Actor is null)
		{
			throw("ExecuteIfBound setup: required Actor is null");
		}
		return !Actor.OnAction.IsBound();
	}

	// Observe that Fire on an unbound delegate is a no-op.
	UFUNCTION()
	void ExecuteIfBoundUnboundFireIsNoOp(ADelExecActor Actor)
	{
		if (Actor is null)
		{
			throw("ExecuteIfBound setup: required Actor is null");
		}
		Actor.Fire();
	}

	// Observe that Fire on one actor leaves the other unbound.
	UFUNCTION()
	bool ExecuteIfBoundTwoLocalsIndependent(ADelExecActor First, ADelExecActor Second)
	{
		if (First is null)
		{
			throw("ExecuteIfBound setup: required First is null");
		}
		if (Second is null)
		{
			throw("ExecuteIfBound setup: required Second is null");
		}
		First.Fire();
		if (First.OnAction.IsBound())
		{
			return false;
		}
		return !Second.OnAction.IsBound();
	}
}
/** @end */

/**
 * @begin add-u-function-and-broadcast-from-script
 * @summary AddUFunction plus Broadcast accumulation. RunMulticastTest returns 1 after totals of 50 then 75. A second local stays at TotalReceived 0.
 * @topic Deferred
 */
// A multicast event that reports a score.
event void FOnScoreChanged(int32 Score);

UCLASS()
class ATestDelegateMulticastScript : AActor
{
	UPROPERTY()
	FOnScoreChanged OnScoreChanged;

	UPROPERTY()
	int TotalReceived = 0;

	// Adds Score to TotalReceived.
	UFUNCTION()
	void HandleScore(int32 Score)
	{
		TotalReceived += Score;
	}

	// Binds HandleScore and broadcasts 50 then 25.
	UFUNCTION()
	int RunMulticastTest()
	{
		OnScoreChanged.AddUFunction(this, n"HandleScore");

		if (!OnScoreChanged.IsBound())
		{
			return 10;
		}

		OnScoreChanged.Broadcast(50);
		if (TotalReceived != 50)
		{
			return 20;
		}

		OnScoreChanged.Broadcast(25);
		if (TotalReceived != 75)
		{
			return 30;
		}

		return 1;
	}

	// Observe the multicast accumulation path.
	UFUNCTION()
	int MulticastPathReturnsOne()
	{
		return RunMulticastTest();
	}

	// Observe the default TotalReceived.
	UFUNCTION()
	int DefaultEmpty()
	{
		return TotalReceived;
	}

	// Observe that running the path on this leaves Second at 0.
	UFUNCTION()
	bool CopyIndependence(ATestDelegateMulticastScript Second)
	{
		if (Second is null)
		{
			throw("AddUFunctionAndBroadcastFromScript setup: required Second is null");
		}
		int FirstResult = RunMulticastTest();
		if (FirstResult != 1)
		{
			return false;
		}
		if (TotalReceived != 75)
		{
			return false;
		}
		return Second.TotalReceived == 0;
	}
}
/** @end */

/**
 * @begin async-delegates
 * @summary Soft-reference async LoadAsync harness. After four Start*Load calls, each callback count is 1; success payloads are non-null and typed; failure payloads are null; LastObjectName is "DefaultTexture". Substitutions.
 * @topic Deferred
 */
UCLASS()
class USoftReferenceAsyncScriptHarness : UObject
{
	UPROPERTY()
	int ObjectSuccessCallbackCount = 0;

	UPROPERTY()
	int ObjectFailureCallbackCount = 0;

	UPROPERTY()
	int ClassSuccessCallbackCount = 0;

	UPROPERTY()
	int ClassFailureCallbackCount = 0;

	UPROPERTY()
	int bObjectSuccessWasNonNull = 0;

	UPROPERTY()
	int bObjectFailureWasNull = 0;

	UPROPERTY()
	int bClassSuccessWasNonNull = 0;

	UPROPERTY()
	int bClassFailureWasNull = 0;

	UPROPERTY()
	int bObjectPayloadMatchesExpectedType = 0;

	UPROPERTY()
	int bClassPayloadMatchesExpectedType = 0;

	UPROPERTY()
	FString LastObjectName;

	UPROPERTY()
	FString LastClassName;

	// Binds HandleObjectSuccess and starts LoadAsync on the success texture path.
	UFUNCTION()
	int StartObjectSuccessLoad()
	{
		FOnSoftObjectLoaded Delegate;
		Delegate.BindUFunction(this, n"HandleObjectSuccess");
		TSoftObjectPtr<UTexture2D>(FSoftObjectPath("$SUCCESS_TEXTURE_PATH$")).LoadAsync(Delegate);
		return 1;
	}

	// Binds HandleObjectFailure and starts LoadAsync on the missing object path.
	UFUNCTION()
	int StartObjectFailureLoad()
	{
		FOnSoftObjectLoaded Delegate;
		Delegate.BindUFunction(this, n"HandleObjectFailure");
		TSoftObjectPtr<UTexture2D>(FSoftObjectPath("$MISSING_OBJECT_PATH$")).LoadAsync(Delegate);
		return 1;
	}

	// Binds HandleClassSuccess and starts LoadAsync on the success class path.
	UFUNCTION()
	int StartClassSuccessLoad()
	{
		FOnSoftClassLoaded Delegate;
		Delegate.BindUFunction(this, n"HandleClassSuccess");
		TSoftClassPtr<AActor>(FSoftObjectPath("$SUCCESS_CLASS_PATH$")).LoadAsync(Delegate);
		return 1;
	}

	// Binds HandleClassFailure and starts LoadAsync on the missing class path.
	UFUNCTION()
	int StartClassFailureLoad()
	{
		FOnSoftClassLoaded Delegate;
		Delegate.BindUFunction(this, n"HandleClassFailure");
		TSoftClassPtr<AActor>(FSoftObjectPath("$MISSING_CLASS_PATH$")).LoadAsync(Delegate);
		return 1;
	}

	// Records a successful object load.
	UFUNCTION()
	void HandleObjectSuccess(UObject LoadedObject)
	{
		UTexture2D TypedTexture = Cast<UTexture2D>(LoadedObject);
		ObjectSuccessCallbackCount += 1;
		bObjectSuccessWasNonNull = LoadedObject != null ? 1 : 0;
		bObjectPayloadMatchesExpectedType = TypedTexture != null ? 1 : 0;
		LastObjectName = TypedTexture == null ? FString() : TypedTexture.GetName().ToString();
	}

	// Records a failed object load.
	UFUNCTION()
	void HandleObjectFailure(UObject LoadedObject)
	{
		ObjectFailureCallbackCount += 1;
		bObjectFailureWasNull = LoadedObject == null ? 1 : 0;
	}

	// Records a successful class load.
	UFUNCTION()
	void HandleClassSuccess(UClass LoadedClass)
	{
		ClassSuccessCallbackCount += 1;
		bClassSuccessWasNonNull = LoadedClass != null ? 1 : 0;
		bClassPayloadMatchesExpectedType = LoadedClass != null && LoadedClass.IsChildOf(AActor::StaticClass()) ? 1 : 0;
		LastClassName = LoadedClass == null ? FString() : LoadedClass.GetName().ToString();
	}

	// Records a failed class load.
	UFUNCTION()
	void HandleClassFailure(UClass LoadedClass)
	{
		ClassFailureCallbackCount += 1;
		bClassFailureWasNull = LoadedClass == null ? 1 : 0;
	}

	// Observe that all callback counts start at 0 and names are empty.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ObjectSuccessCallbackCount != 0)
		{
			return false;
		}
		if (ObjectFailureCallbackCount != 0)
		{
			return false;
		}
		if (ClassSuccessCallbackCount != 0)
		{
			return false;
		}
		if (ClassFailureCallbackCount != 0)
		{
			return false;
		}
		if (LastObjectName.Len() != 0)
		{
			return false;
		}
		return LastClassName.Len() == 0;
	}

	// Observe a null object-failure callback.
	UFUNCTION()
	int NullObjectFailureBoundary()
	{
		HandleObjectFailure(null);
		return bObjectFailureWasNull;
	}

	// Observe a null class-failure callback.
	UFUNCTION()
	int NullClassFailureBoundary()
	{
		HandleClassFailure(null);
		return bClassFailureWasNull;
	}
}
/** @end */

/**
 * @begin async-save-load-delegates
 * @summary An async save/load delegate harness. StartAsyncSave and StartAsyncLoad bind n"OnSaveComplete" / n"OnLoadComplete" and forward SlotName and UserIndex to UGameplayLibrary. Local construct has no pending async work.
 * @topic Deferred
 */
UCLASS()
class UAsyncSaveLoadScriptHarness : UObject
{
	// Binds OnSaveComplete and starts an async save.
	UFUNCTION()
	void StartAsyncSave(USaveGame SaveGameObject, UObject Receiver, const FString&in SlotName, int32 UserIndex)
	{
		FAsyncSaveGameToSlotDynamicDelegate SaveDelegate;
		SaveDelegate.BindUFunction(Receiver, n"OnSaveComplete");
		UGameplayLibrary::AsyncSaveGameToSlot(SaveGameObject, SlotName, UserIndex, SaveDelegate);
	}

	// Binds OnLoadComplete and starts an async load.
	UFUNCTION()
	void StartAsyncLoad(UObject Receiver, const FString&in SlotName, int32 UserIndex)
	{
		FAsyncLoadGameFromSlotDynamicDelegate LoadDelegate;
		LoadDelegate.BindUFunction(Receiver, n"OnLoadComplete");
		UGameplayLibrary::AsyncLoadGameFromSlot(SlotName, UserIndex, LoadDelegate);
	}

	// Observe a local construct of the harness.
	UFUNCTION()
	void LocalConstruct()
	{
		UAsyncSaveLoadScriptHarness Harness;
	}

	// Observe that two local harness handles are distinct and non-null.
	UFUNCTION()
	bool TwoLocalsIndependent()
	{
		UAsyncSaveLoadScriptHarness First;
		UAsyncSaveLoadScriptHarness Second;
		if (First == nullptr)
		{
			return false;
		}
		if (Second == nullptr)
		{
			return false;
		}
		return First != Second;
	}
}
/** @end */

/**
 * @begin broadcast-invokes-script-handler
 * @summary Multicast AddUFunction; C++ ProcessDelegate after BeginPlay. EventTriggerCount is 0 until HandleDamaged runs. C++ owns the later Broadcast.
 * @topic BeginPlay, Deferred
 */
// A multicast event that reports health and a label.
event void FOnDamaged(int32 NewHealth, const FString&in Label);

UCLASS()
class ATestDelegateMulticast : AActor
{
	UPROPERTY()
	FOnDamaged OnDamaged;

	UPROPERTY()
	int EventTriggerCount = 0;

	// Binds HandleDamaged.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnDamaged.AddUFunction(this, n"HandleDamaged");
	}

	// Increments EventTriggerCount.
	UFUNCTION()
	void HandleDamaged(int32 NewHealth, const FString&in Label)
	{
		EventTriggerCount += 1;
	}

	// Observe the default EventTriggerCount.
	UFUNCTION()
	int DefaultEmpty()
	{
		return EventTriggerCount;
	}

	// Observe a zero-health write through the handler.
	UFUNCTION()
	int ZeroHealthWrite()
	{
		HandleDamaged(0, "");
		return EventTriggerCount;
	}

	// Observe that writing this leaves Second at 0 and unbound.
	UFUNCTION()
	bool CopyIndependence(ATestDelegateMulticast Second)
	{
		if (Second is null)
		{
			throw("BroadcastInvokesScriptHandler setup: required Second is null");
		}
		HandleDamaged(33, "Multicast");
		if (EventTriggerCount != 1)
		{
			return false;
		}
		if (Second.EventTriggerCount != 0)
		{
			return false;
		}
		return !Second.OnDamaged.IsBound();
	}
}
/** @end */

/**
 * @begin clear-removes-all-subscribers
 * @summary Multicast Clear drops every subscriber so a later Broadcast does not increment Count. C++ executes RunClearTest, so that name is part of the contract and is kept verbatim.
 * @topic Deferred
 */
// Multicast ping event used by the clear test.
event void FOnPing();

UCLASS()
class ATestDelegateMCClear : AActor
{
	UPROPERTY()
	FOnPing OnPing;

	UPROPERTY()
	int Count = 0;

	// Increment Count when the multicast fires.
	UFUNCTION()
	void Handler()
	{
		Count += 1;
	}

	// Bind, broadcast, Clear, then broadcast again. Count must stay 1 after Clear.
	UFUNCTION()
	int RunClearTest()
	{
		OnPing.AddUFunction(this, n"Handler");
		OnPing.Broadcast();
		if (Count != 1)
		{
			return 10;
		}

		OnPing.Clear();
		if (OnPing.IsBound())
		{
			return 20;
		}

		OnPing.Broadcast();
		if (Count != 1)
		{
			return 30;
		}

		return 1;
	}

	// Observe that RunClearTest returns success.
	UFUNCTION()
	int Nominal()
	{
		return RunClearTest();
	}

	// Observe that an untouched actor has Count 0.
	UFUNCTION()
	int DefaultEmpty()
	{
		return Count;
	}

	// Observe that running the clear test on this instance leaves Second untouched.
	UFUNCTION()
	bool CopyIndependence(ATestDelegateMCClear Second)
	{
		if (Second is null)
		{
			throw("ClearRemovesAllSubscribers setup: required Second is null");
		}
		int FirstResult = RunClearTest();

		if (FirstResult != 1)
		{
			return false;
		}
		if (Count != 1)
		{
			return false;
		}
		if (Second.Count != 0)
		{
			return false;
		}
		return !Second.OnPing.IsBound();
	}
}
/** @end */

/**
 * @begin clear-removes-binding
 * @summary BindUFunction, Execute, then Clear. RunClearTest returns 1 when the handler ran once and the delegate is unbound afterwards. A second local stays at CallCount 0.
 * @topic Deferred
 */
// A parameterless void unicast.
delegate void FSimpleNotify();

UCLASS()
class ATestDelegateClear : AActor
{
	UPROPERTY()
	FSimpleNotify OnNotify;

	UPROPERTY()
	int CallCount = 0;

	// Increments CallCount.
	UFUNCTION()
	void HandleNotify()
	{
		CallCount += 1;
	}

	// Binds, executes once, then clears.
	UFUNCTION()
	int RunClearTest()
	{
		OnNotify.BindUFunction(this, n"HandleNotify");
		if (!OnNotify.IsBound())
		{
			return 10;
		}

		OnNotify.Execute();
		if (CallCount != 1)
		{
			return 20;
		}

		OnNotify.Clear();
		if (OnNotify.IsBound())
		{
			return 30;
		}

		return 1;
	}

	// Observe the clear path.
	UFUNCTION()
	int ClearPathReturnsOne()
	{
		return RunClearTest();
	}

	// Observe the default CallCount.
	UFUNCTION()
	int DefaultCallCount()
	{
		return CallCount;
	}

	// Observe that running the clear path on this leaves Second untouched.
	UFUNCTION()
	bool CopyIndependence(ATestDelegateClear Second)
	{
		if (Second is null)
		{
			throw("ClearRemovesBinding setup: required Second is null");
		}
		int FirstResult = RunClearTest();
		if (FirstResult != 1)
		{
			return false;
		}
		if (CallCount != 1)
		{
			return false;
		}
		if (Second.CallCount != 0)
		{
			return false;
		}
		return !Second.OnNotify.IsBound();
	}
}
/** @end */

/**
 * @begin delegate-basics
 * @summary IsBound, BindUFunction, Execute, and Clear on a unicast. After BeginPlay, Counter is 3 and DelegateWasCalled is true. Before BeginPlay, Counter is 0 and DelegateWasCalled is false.
 * @topic BeginPlay, Deferred
 */
// A parameterless void unicast.
delegate void FCoverageSimpleDelegate();

UCLASS()
class ACoverageDelegateBasicsActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	bool DelegateWasCalled = false;

	FCoverageSimpleDelegate OnSimpleDelegate;

	// Walks IsBound, BindUFunction, Execute, and Clear.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (!OnSimpleDelegate.IsBound())
		{
			Counter = 1;
		}

		OnSimpleDelegate.BindUFunction(this, n"HandleSimpleDelegate");

		if (OnSimpleDelegate.IsBound())
		{
			Counter = 2;
		}

		OnSimpleDelegate.Execute();

		OnSimpleDelegate.Clear();
		if (!OnSimpleDelegate.IsBound())
		{
			Counter = 3;
		}
	}

	// Records that the unicast ran.
	UFUNCTION()
	void HandleSimpleDelegate()
	{
		DelegateWasCalled = true;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateBasicsActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefault()
	{
		return Counter;
	}

	// Observe that the handler has not run before BeginPlay.
	UFUNCTION()
	bool CalledDefaultFalse()
	{
		return DelegateWasCalled == false;
	}
}
/** @end */

/**
 * @begin delegate-broadcast
 * @summary Multicast broadcast from Tick to a listener. After spawn, link, and Tick, EventCallCount is at least 1 and LastFloatValue is 99.0. Local construct leaves both at 0 and Broadcaster null.
 * @topic BeginPlay, Deferred
 */
// A multicast event that reports a float.
event void FOnTestEvent(float Value);

UCLASS()
class ATestDelegateBroadcaster : AActor
{
	UPROPERTY()
	FOnTestEvent OnTestEvent;

	// Broadcasts 99.0 each tick.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		OnTestEvent.Broadcast(99.0f);
	}
}

UCLASS()
class ATestDelegateListener : AActor
{
	UPROPERTY()
	ATestDelegateBroadcaster Broadcaster;

	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	float LastFloatValue = 0.0;

	// Binds HandleTestEvent onto the broadcaster when one is set.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Broadcaster != null)
		{
			Broadcaster.OnTestEvent.AddUFunction(this, n"HandleTestEvent");
		}
	}

	// Records the broadcast value and increments the count.
	UFUNCTION()
	void HandleTestEvent(float Value)
	{
		LastFloatValue = Value;
		EventCallCount += 1;
	}

	// Observe the default listener state.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		if (LastFloatValue != 0.0)
		{
			return false;
		}
		return Broadcaster == null;
	}

	// Observe a zero-boundary write through the handler.
	UFUNCTION()
	float ZeroBoundaryWrite()
	{
		HandleTestEvent(0.0);
		return LastFloatValue;
	}

	// Observe that writing this leaves Second at its defaults.
	UFUNCTION()
	bool CopyIndependence(ATestDelegateListener Second)
	{
		if (Second is null)
		{
			throw("DelegateBroadcast setup: required Second is null");
		}
		HandleTestEvent(99.0);
		if (EventCallCount != 1)
		{
			return false;
		}
		if (Second.EventCallCount != 0)
		{
			return false;
		}
		return Second.LastFloatValue == 0.0;
	}
}
/** @end */

/**
 * @begin delegate-container-array-map-handler-round-trip
 * @summary Array/map/key-map handler round-trips. HandleArrayValue Num 2 preserves ID 11. HandleArrayIn 12. Empty array Num 0. Zero-ID item Hash 0+Tag.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateContainerStruct
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two items by ID and Tag.
	bool opEquals(const FDelegateContainerStruct&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructDelegateContainerActor : AActor
{
	UPROPERTY()
	bool bArrayValuePreserved = false;

	UPROPERTY()
	bool bArrayInPreserved = false;

	UPROPERTY()
	bool bMapValuePreserved = false;

	UPROPERTY()
	bool bMapInPreserved = false;

	UPROPERTY()
	bool bKeyMapValuePreserved = false;

	UPROPERTY()
	bool bKeyMapInPreserved = false;

	UPROPERTY()
	bool bKeyMapInoutPreserved = false;

	// Build a container item from an id and tag.
	FDelegateContainerStruct MakeItem(int ID, FName Tag)
	{
		FDelegateContainerStruct Item;
		Item.ID = ID;
		Item.Tag = Tag;
		return Item;
	}

	// Count an array by value and record Items[1] ID 11.
	UFUNCTION()
	int HandleArrayValue(TArray<FDelegateContainerStruct> Items)
	{
		bArrayValuePreserved = Items.Num() == 2 && Items[1].ID == 11 && Items[1].Tag == n"ArrayValueB";
		return Items.Num();
	}

	// Count a const array as &in and record Items[0] ID 12.
	UFUNCTION()
	int HandleArrayIn(const TArray<FDelegateContainerStruct>&in Items)
	{
		bArrayInPreserved = Items.Num() == 2 && Items[0].ID == 12 && Items[0].Tag == n"ArrayInA";
		return Items.Num() + 10;
	}

	// Fill an &out array with two items.
	UFUNCTION()
	void HandleArrayOut(TArray<FDelegateContainerStruct>&out Items)
	{
		Items.Add(MakeItem(20, n"ArrayOutA"));
		Items.Add(MakeItem(21, n"ArrayOutB"));
	}

	// Mutate an &inout array and return Num + first ID.
	UFUNCTION()
	int HandleArrayInout(TArray<FDelegateContainerStruct>&inout Items)
	{
		FDelegateContainerStruct First = Items[0];
		First.ID += 100;
		First.Tag = n"ArrayInoutMutated";
		Items[0] = First;
		Items.Add(MakeItem(22, n"ArrayInoutAdded"));
		return Items.Num() + Items[0].ID;
	}

	// Return an array of two items.
	UFUNCTION()
	TArray<FDelegateContainerStruct> HandleArrayReturn()
	{
		TArray<FDelegateContainerStruct> Items;
		Items.Add(MakeItem(30, n"ArrayReturnA"));
		Items.Add(MakeItem(31, n"ArrayReturnB"));
		return Items;
	}

	// Count a map by value and record Find(11) ID 11.
	UFUNCTION()
	int HandleMapValue(TMap<int, FDelegateContainerStruct> Items)
	{
		FDelegateContainerStruct Found;
		bMapValuePreserved = Items.Find(11, Found) && Found.ID == 11 && Found.Tag == n"MapValueB";
		return Items.Num();
	}

	// Count a const map as &in and record Find(12) ID 12.
	UFUNCTION()
	int HandleMapIn(const TMap<int, FDelegateContainerStruct>&in Items)
	{
		FDelegateContainerStruct Found;
		bMapInPreserved = Items.Find(12, Found) && Found.ID == 12 && Found.Tag == n"MapInA";
		return Items.Num() + 20;
	}

	// Fill an &out map with two items.
	UFUNCTION()
	void HandleMapOut(TMap<int, FDelegateContainerStruct>&out Items)
	{
		Items.Add(20, MakeItem(20, n"MapOutA"));
		Items.Add(21, MakeItem(21, n"MapOutB"));
	}

	// Mutate an &inout map and return Num + key 10 ID.
	UFUNCTION()
	int HandleMapInout(TMap<int, FDelegateContainerStruct>&inout Items)
	{
		Items[10] = MakeItem(110, n"MapInoutMutated");
		Items.Add(22, MakeItem(22, n"MapInoutAdded"));
		return Items.Num() + Items[10].ID;
	}

	// Return a map of two items.
	UFUNCTION()
	TMap<int, FDelegateContainerStruct> HandleMapReturn()
	{
		TMap<int, FDelegateContainerStruct> Items;
		Items.Add(30, MakeItem(30, n"MapReturnA"));
		Items.Add(31, MakeItem(31, n"MapReturnB"));
		return Items;
	}

	// Count a struct-key map by value and record Find key 41 score 141.
	UFUNCTION()
	int HandleKeyMapValue(TMap<FDelegateContainerStruct, int> Items)
	{
		int Found = 0;
		bKeyMapValuePreserved = Items.Find(MakeItem(41, n"KeyMapValueB"), Found) && Found == 141;
		return Items.Num();
	}

	// Count a const struct-key map as &in and record Find key 42 score 142.
	UFUNCTION()
	int HandleKeyMapIn(const TMap<FDelegateContainerStruct, int>&in Items)
	{
		int Found = 0;
		bKeyMapInPreserved = Items.Find(MakeItem(42, n"KeyMapInA"), Found) && Found == 142;
		return Items.Num() + 40;
	}

	// Fill an &out struct-key map with two keys.
	UFUNCTION()
	void HandleKeyMapOut(TMap<FDelegateContainerStruct, int>&out Items)
	{
		Items.Add(MakeItem(50, n"KeyMapOutA"), 150);
		Items.Add(MakeItem(51, n"KeyMapOutB"), 151);
	}

	// Mutate an &inout struct-key map, rewriting key 52 to 252.
	UFUNCTION()
	int HandleKeyMapInout(TMap<FDelegateContainerStruct, int>&inout Items)
	{
		FDelegateContainerStruct Existing = MakeItem(52, n"KeyMapInoutA");
		Items.Remove(Existing);
		Items.Add(Existing, 252);
		Items.Add(MakeItem(53, n"KeyMapInoutB"), 153);

		int Found = 0;
		bKeyMapInoutPreserved = Items.Find(Existing, Found) && Found == 252;
		return Items.Num() + Found;
	}

	// Return a struct-key map of two keys.
	UFUNCTION()
	TMap<FDelegateContainerStruct, int> HandleKeyMapReturn()
	{
		TMap<FDelegateContainerStruct, int> Items;
		Items.Add(MakeItem(54, n"KeyMapReturnA"), 154);
		Items.Add(MakeItem(55, n"KeyMapReturnB"), 155);
		return Items;
	}

	// Observe empty array Num.
	UFUNCTION()
	int EmptyArrayDefaultNum()
	{
		TArray<FDelegateContainerStruct> Items;
		return Items.Num();
	}

	// Observe MakeItem of ID 0 empty Tag.
	UFUNCTION()
	int MakeItemZeroBoundary()
	{
		FDelegateContainerStruct Item = MakeItem(0, n"");
		return Item.ID;
	}

	// Observe that mutating an item copy leaves the original.
	UFUNCTION()
	bool ItemCopyIndependence()
	{
		FDelegateContainerStruct Original;
		Original.ID = 11;
		Original.Tag = n"ArrayValueB";
		FDelegateContainerStruct Copy = Original;
		Copy.ID = 0;
		if (Original.ID != 11)
		{
			return false;
		}
		return Copy.ID == 0;
	}
}
/** @end */

/**
 * @begin delegate-container-array-map-key-map-begin-play
 * @summary BeginPlay binds and executes array/map/key-map delegates. ArrayValueResult 2, ArrayInResult 12, bKeyMapOutPreserved / bKeyMapReturnPreserved. Empty array Num 0. Zero-ID item.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateContainerStruct
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two items by ID and Tag.
	bool opEquals(const FDelegateContainerStruct&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

// Array-by-value unicast.
delegate int FStructArrayValueSignal(TArray<FDelegateContainerStruct> Items);

// Array const-&in unicast.
delegate int FStructArrayInSignal(const TArray<FDelegateContainerStruct>&in Items);

// Array &out unicast.
delegate void FStructArrayOutSignal(TArray<FDelegateContainerStruct>&out Items);

// Array &inout unicast.
delegate int FStructArrayInoutSignal(TArray<FDelegateContainerStruct>&inout Items);

// Array-return unicast.
delegate TArray<FDelegateContainerStruct> FStructArrayReturnSignal();

// Int-to-struct map by-value unicast.
delegate int FStructMapValueSignal(TMap<int, FDelegateContainerStruct> Items);

// Int-to-struct map const-&in unicast.
delegate int FStructMapInSignal(const TMap<int, FDelegateContainerStruct>&in Items);

// Int-to-struct map &out unicast.
delegate void FStructMapOutSignal(TMap<int, FDelegateContainerStruct>&out Items);

// Int-to-struct map &inout unicast.
delegate int FStructMapInoutSignal(TMap<int, FDelegateContainerStruct>&inout Items);

// Int-to-struct map return unicast.
delegate TMap<int, FDelegateContainerStruct> FStructMapReturnSignal();

// Struct-key map by-value unicast.
delegate int FStructKeyMapValueSignal(TMap<FDelegateContainerStruct, int> Items);

// Struct-key map const-&in unicast.
delegate int FStructKeyMapInSignal(const TMap<FDelegateContainerStruct, int>&in Items);

// Struct-key map &out unicast.
delegate void FStructKeyMapOutSignal(TMap<FDelegateContainerStruct, int>&out Items);

// Struct-key map &inout unicast.
delegate int FStructKeyMapInoutSignal(TMap<FDelegateContainerStruct, int>&inout Items);

// Struct-key map return unicast.
delegate TMap<FDelegateContainerStruct, int> FStructKeyMapReturnSignal();

// Struct-to-struct map by-value unicast.
delegate int FStructStructMapValueSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items);

// Struct-to-struct map const-&in unicast.
delegate int FStructStructMapInSignal(const TMap<FDelegateContainerStruct, FDelegateContainerStruct>&in Items);

// Struct-to-struct map &out unicast.
delegate void FStructStructMapOutSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&out Items);

// Struct-to-struct map &inout unicast.
delegate int FStructStructMapInoutSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&inout Items);

// Struct-to-struct map return unicast.
delegate TMap<FDelegateContainerStruct, FDelegateContainerStruct> FStructStructMapReturnSignal();

// Set by-value unicast.
delegate int FStructSetValueSignal(TSet<FDelegateContainerStruct> Items);

// Set const-&in unicast.
delegate int FStructSetInSignal(const TSet<FDelegateContainerStruct>&in Items);

// Set &out unicast.
delegate void FStructSetOutSignal(TSet<FDelegateContainerStruct>&out Items);

// Set &inout unicast.
delegate int FStructSetInoutSignal(TSet<FDelegateContainerStruct>&inout Items);

// Set return unicast.
delegate TSet<FDelegateContainerStruct> FStructSetReturnSignal();

UCLASS()
class ACoverageStructDelegateContainerActor : AActor
{
	UPROPERTY()
	FStructArrayValueSignal ArrayValueSignal;

	UPROPERTY()
	FStructArrayInSignal ArrayInSignal;

	UPROPERTY()
	FStructArrayOutSignal ArrayOutSignal;

	UPROPERTY()
	FStructArrayInoutSignal ArrayInoutSignal;

	UPROPERTY()
	FStructArrayReturnSignal ArrayReturnSignal;

	UPROPERTY()
	FStructMapValueSignal MapValueSignal;

	UPROPERTY()
	FStructMapInSignal MapInSignal;

	UPROPERTY()
	FStructMapOutSignal MapOutSignal;

	UPROPERTY()
	FStructMapInoutSignal MapInoutSignal;

	UPROPERTY()
	FStructMapReturnSignal MapReturnSignal;

	UPROPERTY()
	FStructKeyMapValueSignal KeyMapValueSignal;

	UPROPERTY()
	FStructKeyMapInSignal KeyMapInSignal;

	UPROPERTY()
	FStructKeyMapOutSignal KeyMapOutSignal;

	UPROPERTY()
	FStructKeyMapInoutSignal KeyMapInoutSignal;

	UPROPERTY()
	FStructKeyMapReturnSignal KeyMapReturnSignal;

	UPROPERTY()
	FStructStructMapValueSignal StructMapValueSignal;

	UPROPERTY()
	FStructStructMapInSignal StructMapInSignal;

	UPROPERTY()
	FStructStructMapOutSignal StructMapOutSignal;

	UPROPERTY()
	FStructStructMapInoutSignal StructMapInoutSignal;

	UPROPERTY()
	FStructStructMapReturnSignal StructMapReturnSignal;

	UPROPERTY()
	FStructSetValueSignal SetValueSignal;

	UPROPERTY()
	FStructSetInSignal SetInSignal;

	UPROPERTY()
	FStructSetOutSignal SetOutSignal;

	UPROPERTY()
	FStructSetInoutSignal SetInoutSignal;

	UPROPERTY()
	FStructSetReturnSignal SetReturnSignal;

	UPROPERTY()
	int ArrayValueResult = 0;

	UPROPERTY()
	int ArrayInResult = 0;

	UPROPERTY()
	int ArrayInoutResult = 0;

	UPROPERTY()
	TArray<FDelegateContainerStruct> ArrayOutResult;

	UPROPERTY()
	TArray<FDelegateContainerStruct> ArrayInoutResultItems;

	UPROPERTY()
	TArray<FDelegateContainerStruct> ArrayReturnResult;

	UPROPERTY()
	int MapValueResult = 0;

	UPROPERTY()
	int MapInResult = 0;

	UPROPERTY()
	int MapInoutResult = 0;

	UPROPERTY()
	TMap<int, FDelegateContainerStruct> MapOutResult;

	UPROPERTY()
	TMap<int, FDelegateContainerStruct> MapInoutResultItems;

	UPROPERTY()
	TMap<int, FDelegateContainerStruct> MapReturnResult;

	UPROPERTY()
	int KeyMapValueResult = 0;

	UPROPERTY()
	int KeyMapInResult = 0;

	UPROPERTY()
	int KeyMapInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateContainerStruct, int> KeyMapOutResult;

	UPROPERTY()
	TMap<FDelegateContainerStruct, int> KeyMapInoutResultItems;

	UPROPERTY()
	TMap<FDelegateContainerStruct, int> KeyMapReturnResult;

	UPROPERTY()
	bool bKeyMapOutPreserved = false;

	UPROPERTY()
	bool bKeyMapReturnPreserved = false;

	UPROPERTY()
	bool bArrayValuePreserved = false;

	UPROPERTY()
	bool bArrayInPreserved = false;

	UPROPERTY()
	bool bMapValuePreserved = false;

	UPROPERTY()
	bool bMapInPreserved = false;

	UPROPERTY()
	bool bKeyMapValuePreserved = false;

	UPROPERTY()
	bool bKeyMapInPreserved = false;

	UPROPERTY()
	bool bKeyMapInoutPreserved = false;

	UPROPERTY()
	bool bStructMapValuePreserved = false;

	UPROPERTY()
	bool bStructMapInPreserved = false;

	UPROPERTY()
	bool bStructMapInoutPreserved = false;

	UPROPERTY()
	bool bSetValuePreserved = false;

	UPROPERTY()
	bool bSetInPreserved = false;

	// Build a container item from an id and tag.
	FDelegateContainerStruct MakeItem(int ID, FName Tag)
	{
		FDelegateContainerStruct Item;
		Item.ID = ID;
		Item.Tag = Tag;
		return Item;
	}

	// Count an array by value and record Items[1] ID 11.
	UFUNCTION()
	int HandleArrayValue(TArray<FDelegateContainerStruct> Items)
	{
		bArrayValuePreserved = Items.Num() == 2 && Items[1].ID == 11 && Items[1].Tag == n"ArrayValueB";
		return Items.Num();
	}

	// Count a const array as &in and record Items[0] ID 12.
	UFUNCTION()
	int HandleArrayIn(const TArray<FDelegateContainerStruct>&in Items)
	{
		bArrayInPreserved = Items.Num() == 2 && Items[0].ID == 12 && Items[0].Tag == n"ArrayInA";
		return Items.Num() + 10;
	}

	// Fill an &out array with two items.
	UFUNCTION()
	void HandleArrayOut(TArray<FDelegateContainerStruct>&out Items)
	{
		Items.Add(MakeItem(20, n"ArrayOutA"));
		Items.Add(MakeItem(21, n"ArrayOutB"));
	}

	// Mutate an &inout array and return Num + first ID.
	UFUNCTION()
	int HandleArrayInout(TArray<FDelegateContainerStruct>&inout Items)
	{
		FDelegateContainerStruct First = Items[0];
		First.ID += 100;
		First.Tag = n"ArrayInoutMutated";
		Items[0] = First;
		Items.Add(MakeItem(22, n"ArrayInoutAdded"));
		return Items.Num() + Items[0].ID;
	}

	// Return an array of two items.
	UFUNCTION()
	TArray<FDelegateContainerStruct> HandleArrayReturn()
	{
		TArray<FDelegateContainerStruct> Items;
		Items.Add(MakeItem(30, n"ArrayReturnA"));
		Items.Add(MakeItem(31, n"ArrayReturnB"));
		return Items;
	}

	// Count a map by value and record Find(11) ID 11.
	UFUNCTION()
	int HandleMapValue(TMap<int, FDelegateContainerStruct> Items)
	{
		FDelegateContainerStruct Found;
		bMapValuePreserved = Items.Find(11, Found) && Found.ID == 11 && Found.Tag == n"MapValueB";
		return Items.Num();
	}

	// Count a const map as &in and record Find(12) ID 12.
	UFUNCTION()
	int HandleMapIn(const TMap<int, FDelegateContainerStruct>&in Items)
	{
		FDelegateContainerStruct Found;
		bMapInPreserved = Items.Find(12, Found) && Found.ID == 12 && Found.Tag == n"MapInA";
		return Items.Num() + 20;
	}

	// Fill an &out map with two items.
	UFUNCTION()
	void HandleMapOut(TMap<int, FDelegateContainerStruct>&out Items)
	{
		Items.Add(20, MakeItem(20, n"MapOutA"));
		Items.Add(21, MakeItem(21, n"MapOutB"));
	}

	// Mutate an &inout map and return Num + key 10 ID.
	UFUNCTION()
	int HandleMapInout(TMap<int, FDelegateContainerStruct>&inout Items)
	{
		Items[10] = MakeItem(110, n"MapInoutMutated");
		Items.Add(22, MakeItem(22, n"MapInoutAdded"));
		return Items.Num() + Items[10].ID;
	}

	// Return a map of two items.
	UFUNCTION()
	TMap<int, FDelegateContainerStruct> HandleMapReturn()
	{
		TMap<int, FDelegateContainerStruct> Items;
		Items.Add(30, MakeItem(30, n"MapReturnA"));
		Items.Add(31, MakeItem(31, n"MapReturnB"));
		return Items;
	}

	// Count a struct-key map by value and record Find key 41 score 141.
	UFUNCTION()
	int HandleKeyMapValue(TMap<FDelegateContainerStruct, int> Items)
	{
		int Found = 0;
		bKeyMapValuePreserved = Items.Find(MakeItem(41, n"KeyMapValueB"), Found) && Found == 141;
		return Items.Num();
	}

	// Count a const struct-key map as &in and record Find key 42 score 142.
	UFUNCTION()
	int HandleKeyMapIn(const TMap<FDelegateContainerStruct, int>&in Items)
	{
		int Found = 0;
		bKeyMapInPreserved = Items.Find(MakeItem(42, n"KeyMapInA"), Found) && Found == 142;
		return Items.Num() + 40;
	}

	// Fill an &out struct-key map with two keys.
	UFUNCTION()
	void HandleKeyMapOut(TMap<FDelegateContainerStruct, int>&out Items)
	{
		Items.Add(MakeItem(50, n"KeyMapOutA"), 150);
		Items.Add(MakeItem(51, n"KeyMapOutB"), 151);
	}

	// Mutate an &inout struct-key map, rewriting key 52 to 252.
	UFUNCTION()
	int HandleKeyMapInout(TMap<FDelegateContainerStruct, int>&inout Items)
	{
		FDelegateContainerStruct Existing = MakeItem(52, n"KeyMapInoutA");
		Items.Remove(Existing);
		Items.Add(Existing, 252);
		Items.Add(MakeItem(53, n"KeyMapInoutB"), 153);
		int Found = 0;
		bKeyMapInoutPreserved = Items.Find(Existing, Found) && Found == 252;
		return Items.Num() + Found;
	}

	// Return a struct-key map of two keys.
	UFUNCTION()
	TMap<FDelegateContainerStruct, int> HandleKeyMapReturn()
	{
		TMap<FDelegateContainerStruct, int> Items;
		Items.Add(MakeItem(54, n"KeyMapReturnA"), 154);
		Items.Add(MakeItem(55, n"KeyMapReturnB"), 155);
		return Items;
	}

	// Count a struct-to-struct map by value.
	UFUNCTION()
	int HandleStructMapValue(TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items)
	{
		return Items.Num();
	}

	// Count a const struct-to-struct map as &in.
	UFUNCTION()
	int HandleStructMapIn(const TMap<FDelegateContainerStruct, FDelegateContainerStruct>&in Items)
	{
		return Items.Num();
	}

	// Fill an &out struct-to-struct map (no-op in this fragment).
	UFUNCTION()
	void HandleStructMapOut(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&out Items)
	{
	}

	// Count an &inout struct-to-struct map.
	UFUNCTION()
	int HandleStructMapInout(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&inout Items)
	{
		return Items.Num();
	}

	// Return an empty struct-to-struct map.
	UFUNCTION()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> HandleStructMapReturn()
	{
		TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items;
		return Items;
	}

	// Count a set by value.
	UFUNCTION()
	int HandleSetValue(TSet<FDelegateContainerStruct> Items)
	{
		return Items.Num();
	}

	// Count a const set as &in.
	UFUNCTION()
	int HandleSetIn(const TSet<FDelegateContainerStruct>&in Items)
	{
		return Items.Num();
	}

	// Fill an &out set (no-op in this fragment).
	UFUNCTION()
	void HandleSetOut(TSet<FDelegateContainerStruct>&out Items)
	{
	}

	// Count an &inout set.
	UFUNCTION()
	int HandleSetInout(TSet<FDelegateContainerStruct>&inout Items)
	{
		return Items.Num();
	}

	// Return an empty set.
	UFUNCTION()
	TSet<FDelegateContainerStruct> HandleSetReturn()
	{
		TSet<FDelegateContainerStruct> Items;
		return Items;
	}

	// WorldStory: BeginPlay binds and executes array/map/key-map delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ArrayValueSignal.BindUFunction(this, n"HandleArrayValue");
		ArrayInSignal.BindUFunction(this, n"HandleArrayIn");
		ArrayOutSignal.BindUFunction(this, n"HandleArrayOut");
		ArrayInoutSignal.BindUFunction(this, n"HandleArrayInout");
		ArrayReturnSignal.BindUFunction(this, n"HandleArrayReturn");

		MapValueSignal.BindUFunction(this, n"HandleMapValue");
		MapInSignal.BindUFunction(this, n"HandleMapIn");
		MapOutSignal.BindUFunction(this, n"HandleMapOut");
		MapInoutSignal.BindUFunction(this, n"HandleMapInout");
		MapReturnSignal.BindUFunction(this, n"HandleMapReturn");

		KeyMapValueSignal.BindUFunction(this, n"HandleKeyMapValue");
		KeyMapInSignal.BindUFunction(this, n"HandleKeyMapIn");
		KeyMapOutSignal.BindUFunction(this, n"HandleKeyMapOut");
		KeyMapInoutSignal.BindUFunction(this, n"HandleKeyMapInout");
		KeyMapReturnSignal.BindUFunction(this, n"HandleKeyMapReturn");

		StructMapValueSignal.BindUFunction(this, n"HandleStructMapValue");
		StructMapInSignal.BindUFunction(this, n"HandleStructMapIn");
		StructMapOutSignal.BindUFunction(this, n"HandleStructMapOut");
		StructMapInoutSignal.BindUFunction(this, n"HandleStructMapInout");
		StructMapReturnSignal.BindUFunction(this, n"HandleStructMapReturn");

		SetValueSignal.BindUFunction(this, n"HandleSetValue");
		SetInSignal.BindUFunction(this, n"HandleSetIn");
		SetOutSignal.BindUFunction(this, n"HandleSetOut");
		SetInoutSignal.BindUFunction(this, n"HandleSetInout");
		SetReturnSignal.BindUFunction(this, n"HandleSetReturn");

		TArray<FDelegateContainerStruct> ArrayValueItems;
		ArrayValueItems.Add(MakeItem(10, n"ArrayValueA"));
		ArrayValueItems.Add(MakeItem(11, n"ArrayValueB"));
		ArrayValueResult = ArrayValueSignal.Execute(ArrayValueItems);

		TArray<FDelegateContainerStruct> ArrayInItems;
		ArrayInItems.Add(MakeItem(12, n"ArrayInA"));
		ArrayInItems.Add(MakeItem(13, n"ArrayInB"));
		ArrayInResult = ArrayInSignal.Execute(ArrayInItems);

		ArrayOutSignal.Execute(ArrayOutResult);

		ArrayInoutResultItems.Add(MakeItem(10, n"ArrayInoutA"));
		ArrayInoutResult = ArrayInoutSignal.Execute(ArrayInoutResultItems);

		ArrayReturnResult = ArrayReturnSignal.Execute();

		TMap<int, FDelegateContainerStruct> MapValueItems;
		MapValueItems.Add(10, MakeItem(10, n"MapValueA"));
		MapValueItems.Add(11, MakeItem(11, n"MapValueB"));
		MapValueResult = MapValueSignal.Execute(MapValueItems);

		TMap<int, FDelegateContainerStruct> MapInItems;
		MapInItems.Add(12, MakeItem(12, n"MapInA"));
		MapInItems.Add(13, MakeItem(13, n"MapInB"));
		MapInResult = MapInSignal.Execute(MapInItems);

		MapOutSignal.Execute(MapOutResult);

		MapInoutResultItems.Add(10, MakeItem(10, n"MapInoutA"));
		MapInoutResult = MapInoutSignal.Execute(MapInoutResultItems);

		MapReturnResult = MapReturnSignal.Execute();

		TMap<FDelegateContainerStruct, int> KeyMapValueItems;
		KeyMapValueItems.Add(MakeItem(40, n"KeyMapValueA"), 140);
		KeyMapValueItems.Add(MakeItem(41, n"KeyMapValueB"), 141);
		KeyMapValueResult = KeyMapValueSignal.Execute(KeyMapValueItems);

		TMap<FDelegateContainerStruct, int> KeyMapInItems;
		KeyMapInItems.Add(MakeItem(42, n"KeyMapInA"), 142);
		KeyMapInItems.Add(MakeItem(43, n"KeyMapInB"), 143);
		KeyMapInResult = KeyMapInSignal.Execute(KeyMapInItems);

		KeyMapOutSignal.Execute(KeyMapOutResult);
		int KeyMapOutFound = 0;
		bKeyMapOutPreserved =
			KeyMapOutResult.Find(MakeItem(51, n"KeyMapOutB"), KeyMapOutFound)
			&& KeyMapOutFound == 151;

		KeyMapInoutResultItems.Add(MakeItem(52, n"KeyMapInoutA"), 152);
		KeyMapInoutResult = KeyMapInoutSignal.Execute(KeyMapInoutResultItems);

		KeyMapReturnResult = KeyMapReturnSignal.Execute();
		int KeyMapReturnFound = 0;
		bKeyMapReturnPreserved =
			KeyMapReturnResult.Find(MakeItem(55, n"KeyMapReturnB"), KeyMapReturnFound)
			&& KeyMapReturnFound == 155;
	}

	// Observe the default ArrayValueResult.
	UFUNCTION()
	int ArrayValueResultDefaultZero()
	{
		return ArrayValueResult;
	}

	// Observe empty array Num.
	UFUNCTION()
	int EmptyArrayDefaultNum()
	{
		TArray<FDelegateContainerStruct> Items;
		return Items.Num();
	}

	// Observe that mutating an item copy leaves the original.
	UFUNCTION()
	bool ItemCopyIndependence()
	{
		FDelegateContainerStruct Original;
		Original.ID = 11;
		Original.Tag = n"ArrayValueB";
		FDelegateContainerStruct Copy = Original;
		Copy.ID = 0;
		if (Original.ID != 11)
		{
			return false;
		}
		return Copy.ID == 0;
	}
}
/** @end */

/**
 * @begin delegate-container-key-map-set-storage
 * @summary Key-map/set delegates and actor storage. Default ArrayValueResult 0 and empty containers. Empty TSet Num 0. Default ID 0.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateContainerStruct
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two items by ID and Tag.
	bool opEquals(const FDelegateContainerStruct&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

// Array-by-value unicast.
delegate int FStructArrayValueSignal(TArray<FDelegateContainerStruct> Items);

// Array const-&in unicast.
delegate int FStructArrayInSignal(const TArray<FDelegateContainerStruct>&in Items);

// Array &out unicast.
delegate void FStructArrayOutSignal(TArray<FDelegateContainerStruct>&out Items);

// Array &inout unicast.
delegate int FStructArrayInoutSignal(TArray<FDelegateContainerStruct>&inout Items);

// Array-return unicast.
delegate TArray<FDelegateContainerStruct> FStructArrayReturnSignal();

// Int-to-struct map by-value unicast.
delegate int FStructMapValueSignal(TMap<int, FDelegateContainerStruct> Items);

// Int-to-struct map const-&in unicast.
delegate int FStructMapInSignal(const TMap<int, FDelegateContainerStruct>&in Items);

// Int-to-struct map &out unicast.
delegate void FStructMapOutSignal(TMap<int, FDelegateContainerStruct>&out Items);

// Int-to-struct map &inout unicast.
delegate int FStructMapInoutSignal(TMap<int, FDelegateContainerStruct>&inout Items);

// Int-to-struct map return unicast.
delegate TMap<int, FDelegateContainerStruct> FStructMapReturnSignal();

// Struct-key map by-value unicast.
delegate int FStructKeyMapValueSignal(TMap<FDelegateContainerStruct, int> Items);

// Struct-key map const-&in unicast.
delegate int FStructKeyMapInSignal(const TMap<FDelegateContainerStruct, int>&in Items);

// Struct-key map &out unicast.
delegate void FStructKeyMapOutSignal(TMap<FDelegateContainerStruct, int>&out Items);

// Struct-key map &inout unicast.
delegate int FStructKeyMapInoutSignal(TMap<FDelegateContainerStruct, int>&inout Items);

// Struct-key map return unicast.
delegate TMap<FDelegateContainerStruct, int> FStructKeyMapReturnSignal();

// Struct-to-struct map by-value unicast.
delegate int FStructStructMapValueSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items);

// Struct-to-struct map const-&in unicast.
delegate int FStructStructMapInSignal(const TMap<FDelegateContainerStruct, FDelegateContainerStruct>&in Items);

// Struct-to-struct map &out unicast.
delegate void FStructStructMapOutSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&out Items);

// Struct-to-struct map &inout unicast.
delegate int FStructStructMapInoutSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&inout Items);

// Struct-to-struct map return unicast.
delegate TMap<FDelegateContainerStruct, FDelegateContainerStruct> FStructStructMapReturnSignal();

// Set by-value unicast.
delegate int FStructSetValueSignal(TSet<FDelegateContainerStruct> Items);

// Set const-&in unicast.
delegate int FStructSetInSignal(const TSet<FDelegateContainerStruct>&in Items);

// Set &out unicast.
delegate void FStructSetOutSignal(TSet<FDelegateContainerStruct>&out Items);

// Set &inout unicast.
delegate int FStructSetInoutSignal(TSet<FDelegateContainerStruct>&inout Items);

// Set return unicast.
delegate TSet<FDelegateContainerStruct> FStructSetReturnSignal();

UCLASS()
class ACoverageStructDelegateContainerActor : AActor
{
	UPROPERTY()
	FStructArrayValueSignal ArrayValueSignal;

	UPROPERTY()
	FStructArrayInSignal ArrayInSignal;

	UPROPERTY()
	FStructArrayOutSignal ArrayOutSignal;

	UPROPERTY()
	FStructArrayInoutSignal ArrayInoutSignal;

	UPROPERTY()
	FStructArrayReturnSignal ArrayReturnSignal;

	UPROPERTY()
	FStructMapValueSignal MapValueSignal;

	UPROPERTY()
	FStructMapInSignal MapInSignal;

	UPROPERTY()
	FStructMapOutSignal MapOutSignal;

	UPROPERTY()
	FStructMapInoutSignal MapInoutSignal;

	UPROPERTY()
	FStructMapReturnSignal MapReturnSignal;

	UPROPERTY()
	FStructKeyMapValueSignal KeyMapValueSignal;

	UPROPERTY()
	FStructKeyMapInSignal KeyMapInSignal;

	UPROPERTY()
	FStructKeyMapOutSignal KeyMapOutSignal;

	UPROPERTY()
	FStructKeyMapInoutSignal KeyMapInoutSignal;

	UPROPERTY()
	FStructKeyMapReturnSignal KeyMapReturnSignal;

	UPROPERTY()
	FStructStructMapValueSignal StructMapValueSignal;

	UPROPERTY()
	FStructStructMapInSignal StructMapInSignal;

	UPROPERTY()
	FStructStructMapOutSignal StructMapOutSignal;

	UPROPERTY()
	FStructStructMapInoutSignal StructMapInoutSignal;

	UPROPERTY()
	FStructStructMapReturnSignal StructMapReturnSignal;

	UPROPERTY()
	FStructSetValueSignal SetValueSignal;

	UPROPERTY()
	FStructSetInSignal SetInSignal;

	UPROPERTY()
	FStructSetOutSignal SetOutSignal;

	UPROPERTY()
	FStructSetInoutSignal SetInoutSignal;

	UPROPERTY()
	FStructSetReturnSignal SetReturnSignal;

	UPROPERTY()
	int ArrayValueResult = 0;

	UPROPERTY()
	int ArrayInResult = 0;

	UPROPERTY()
	int ArrayInoutResult = 0;

	UPROPERTY()
	TArray<FDelegateContainerStruct> ArrayOutResult;

	UPROPERTY()
	TArray<FDelegateContainerStruct> ArrayInoutResultItems;

	UPROPERTY()
	TArray<FDelegateContainerStruct> ArrayReturnResult;

	UPROPERTY()
	int MapValueResult = 0;

	UPROPERTY()
	int MapInResult = 0;

	UPROPERTY()
	int MapInoutResult = 0;

	UPROPERTY()
	TMap<int, FDelegateContainerStruct> MapOutResult;

	UPROPERTY()
	TMap<int, FDelegateContainerStruct> MapInoutResultItems;

	UPROPERTY()
	TMap<int, FDelegateContainerStruct> MapReturnResult;

	UPROPERTY()
	int KeyMapValueResult = 0;

	UPROPERTY()
	int KeyMapInResult = 0;

	UPROPERTY()
	int KeyMapInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateContainerStruct, int> KeyMapOutResult;

	UPROPERTY()
	TMap<FDelegateContainerStruct, int> KeyMapInoutResultItems;

	UPROPERTY()
	TMap<FDelegateContainerStruct, int> KeyMapReturnResult;

	UPROPERTY()
	int StructMapValueResult = 0;

	UPROPERTY()
	int StructMapInResult = 0;

	UPROPERTY()
	int StructMapInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> StructMapOutResult;

	UPROPERTY()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> StructMapInoutResultItems;

	UPROPERTY()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> StructMapReturnResult;

	UPROPERTY()
	int SetValueResult = 0;

	UPROPERTY()
	int SetInResult = 0;

	UPROPERTY()
	int SetInoutResult = 0;

	UPROPERTY()
	TSet<FDelegateContainerStruct> SetOutResult;

	UPROPERTY()
	TSet<FDelegateContainerStruct> SetInoutResultItems;

	UPROPERTY()
	TSet<FDelegateContainerStruct> SetReturnResult;

	// Observe the default ArrayValueResult.
	UFUNCTION()
	int ArrayValueResultDefaultZero()
	{
		return ArrayValueResult;
	}

	// Observe empty TSet Num.
	UFUNCTION()
	int EmptySetDefaultNum()
	{
		TSet<FDelegateContainerStruct> Items;
		return Items.Num();
	}

	// Observe the default ArrayOutResult Num.
	UFUNCTION()
	int ArrayOutResultDefaultNum()
	{
		return ArrayOutResult.Num();
	}
}
/** @end */

/**
 * @begin delegate-container-struct-map-set-begin-play
 * @summary BeginPlay struct-map and set executes. StructMapValueResult 2, bStructMapOutPreserved / bStructMapReturnPreserved, SetValueResult 2. Empty TMap/TSet Num 0. Zero-ID miss.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateContainerStruct
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two items by ID and Tag.
	bool opEquals(const FDelegateContainerStruct&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

// Struct-to-struct map by-value unicast.
delegate int FStructStructMapValueSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items);

// Struct-to-struct map const-&in unicast.
delegate int FStructStructMapInSignal(const TMap<FDelegateContainerStruct, FDelegateContainerStruct>&in Items);

// Struct-to-struct map &out unicast.
delegate void FStructStructMapOutSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&out Items);

// Struct-to-struct map &inout unicast.
delegate int FStructStructMapInoutSignal(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&inout Items);

// Struct-to-struct map return unicast.
delegate TMap<FDelegateContainerStruct, FDelegateContainerStruct> FStructStructMapReturnSignal();

// Set by-value unicast.
delegate int FStructSetValueSignal(TSet<FDelegateContainerStruct> Items);

// Set const-&in unicast.
delegate int FStructSetInSignal(const TSet<FDelegateContainerStruct>&in Items);

// Set &out unicast.
delegate void FStructSetOutSignal(TSet<FDelegateContainerStruct>&out Items);

// Set &inout unicast.
delegate int FStructSetInoutSignal(TSet<FDelegateContainerStruct>&inout Items);

// Set return unicast.
delegate TSet<FDelegateContainerStruct> FStructSetReturnSignal();

UCLASS()
class ACoverageStructDelegateContainerActor : AActor
{
	UPROPERTY()
	FStructStructMapValueSignal StructMapValueSignal;

	UPROPERTY()
	FStructStructMapInSignal StructMapInSignal;

	UPROPERTY()
	FStructStructMapOutSignal StructMapOutSignal;

	UPROPERTY()
	FStructStructMapInoutSignal StructMapInoutSignal;

	UPROPERTY()
	FStructStructMapReturnSignal StructMapReturnSignal;

	UPROPERTY()
	FStructSetValueSignal SetValueSignal;

	UPROPERTY()
	FStructSetInSignal SetInSignal;

	UPROPERTY()
	FStructSetOutSignal SetOutSignal;

	UPROPERTY()
	FStructSetInoutSignal SetInoutSignal;

	UPROPERTY()
	FStructSetReturnSignal SetReturnSignal;

	UPROPERTY()
	int StructMapValueResult = 0;

	UPROPERTY()
	int StructMapInResult = 0;

	UPROPERTY()
	int StructMapInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> StructMapOutResult;

	UPROPERTY()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> StructMapInoutResultItems;

	UPROPERTY()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> StructMapReturnResult;

	UPROPERTY()
	int SetValueResult = 0;

	UPROPERTY()
	int SetInResult = 0;

	UPROPERTY()
	int SetInoutResult = 0;

	UPROPERTY()
	TSet<FDelegateContainerStruct> SetOutResult;

	UPROPERTY()
	TSet<FDelegateContainerStruct> SetInoutResultItems;

	UPROPERTY()
	TSet<FDelegateContainerStruct> SetReturnResult;

	UPROPERTY()
	bool bStructMapOutPreserved = false;

	UPROPERTY()
	bool bStructMapReturnPreserved = false;

	UPROPERTY()
	bool bStructMapValuePreserved = false;

	UPROPERTY()
	bool bStructMapInPreserved = false;

	UPROPERTY()
	bool bStructMapInoutPreserved = false;

	UPROPERTY()
	bool bSetValuePreserved = false;

	UPROPERTY()
	bool bSetInPreserved = false;

	// Build a container item from an id and tag.
	FDelegateContainerStruct MakeItem(int ID, FName Tag)
	{
		FDelegateContainerStruct Item;
		Item.ID = ID;
		Item.Tag = Tag;
		return Item;
	}

	// Count a struct-to-struct map by value and record Find key 61 ID 161.
	UFUNCTION()
	int HandleStructMapValue(TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items)
	{
		FDelegateContainerStruct Found;
		bStructMapValuePreserved =
			Items.Find(MakeItem(61, n"StructMapValueKeyB"), Found)
			&& Found.ID == 161
			&& Found.Tag == n"StructMapValueValueB";
		return Items.Num();
	}

	// Count a const struct-to-struct map as &in and record Find key 62 ID 162.
	UFUNCTION()
	int HandleStructMapIn(const TMap<FDelegateContainerStruct, FDelegateContainerStruct>&in Items)
	{
		FDelegateContainerStruct Found;
		bStructMapInPreserved =
			Items.Find(MakeItem(62, n"StructMapInKeyA"), Found)
			&& Found.ID == 162
			&& Found.Tag == n"StructMapInValueA";
		return Items.Num() + 60;
	}

	// Fill an &out struct-to-struct map with two entries.
	UFUNCTION()
	void HandleStructMapOut(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&out Items)
	{
		Items.Add(MakeItem(70, n"StructMapOutKeyA"), MakeItem(170, n"StructMapOutValueA"));
		Items.Add(MakeItem(71, n"StructMapOutKeyB"), MakeItem(171, n"StructMapOutValueB"));
	}

	// Mutate an &inout struct-to-struct map, rewriting key 72 to ID 272.
	UFUNCTION()
	int HandleStructMapInout(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&inout Items)
	{
		FDelegateContainerStruct Existing = MakeItem(72, n"StructMapInoutKeyA");
		Items.Remove(Existing);
		Items.Add(Existing, MakeItem(272, n"StructMapInoutMutated"));
		Items.Add(MakeItem(73, n"StructMapInoutKeyB"), MakeItem(173, n"StructMapInoutAdded"));
		FDelegateContainerStruct Found;
		bStructMapInoutPreserved =
			Items.Find(Existing, Found)
			&& Found.ID == 272
			&& Found.Tag == n"StructMapInoutMutated";
		return Items.Num() + Found.ID;
	}

	// Return a struct-to-struct map of two entries.
	UFUNCTION()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> HandleStructMapReturn()
	{
		TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items;
		Items.Add(MakeItem(74, n"StructMapReturnKeyA"), MakeItem(174, n"StructMapReturnValueA"));
		Items.Add(MakeItem(75, n"StructMapReturnKeyB"), MakeItem(175, n"StructMapReturnValueB"));
		return Items;
	}

	// Count a set by value and record Contains SetValueB.
	UFUNCTION()
	int HandleSetValue(TSet<FDelegateContainerStruct> Items)
	{
		bSetValuePreserved = Items.Contains(MakeItem(11, n"SetValueB"));
		return Items.Num();
	}

	// Count a const set as &in and record Contains SetInA.
	UFUNCTION()
	int HandleSetIn(const TSet<FDelegateContainerStruct>&in Items)
	{
		bSetInPreserved = Items.Contains(MakeItem(12, n"SetInA"));
		return Items.Num() + 30;
	}

	// Fill an &out set with two items.
	UFUNCTION()
	void HandleSetOut(TSet<FDelegateContainerStruct>&out Items)
	{
		Items.Add(MakeItem(20, n"SetOutA"));
		Items.Add(MakeItem(21, n"SetOutB"));
	}

	// Mutate an &inout set by removing SetInoutA and adding SetInoutAdded.
	UFUNCTION()
	int HandleSetInout(TSet<FDelegateContainerStruct>&inout Items)
	{
		Items.Remove(MakeItem(10, n"SetInoutA"));
		Items.Add(MakeItem(22, n"SetInoutAdded"));
		return Items.Num() + 40;
	}

	// Return a set of two items.
	UFUNCTION()
	TSet<FDelegateContainerStruct> HandleSetReturn()
	{
		TSet<FDelegateContainerStruct> Items;
		Items.Add(MakeItem(30, n"SetReturnA"));
		Items.Add(MakeItem(31, n"SetReturnB"));
		return Items;
	}

	// WorldStory: BeginPlay binds and executes struct-map and set delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StructMapValueSignal.BindUFunction(this, n"HandleStructMapValue");
		StructMapInSignal.BindUFunction(this, n"HandleStructMapIn");
		StructMapOutSignal.BindUFunction(this, n"HandleStructMapOut");
		StructMapInoutSignal.BindUFunction(this, n"HandleStructMapInout");
		StructMapReturnSignal.BindUFunction(this, n"HandleStructMapReturn");
		SetValueSignal.BindUFunction(this, n"HandleSetValue");
		SetInSignal.BindUFunction(this, n"HandleSetIn");
		SetOutSignal.BindUFunction(this, n"HandleSetOut");
		SetInoutSignal.BindUFunction(this, n"HandleSetInout");
		SetReturnSignal.BindUFunction(this, n"HandleSetReturn");

		TMap<FDelegateContainerStruct, FDelegateContainerStruct> StructMapValueItems;
		StructMapValueItems.Add(MakeItem(60, n"StructMapValueKeyA"), MakeItem(160, n"StructMapValueValueA"));
		StructMapValueItems.Add(MakeItem(61, n"StructMapValueKeyB"), MakeItem(161, n"StructMapValueValueB"));
		StructMapValueResult = StructMapValueSignal.Execute(StructMapValueItems);

		TMap<FDelegateContainerStruct, FDelegateContainerStruct> StructMapInItems;
		StructMapInItems.Add(MakeItem(62, n"StructMapInKeyA"), MakeItem(162, n"StructMapInValueA"));
		StructMapInItems.Add(MakeItem(63, n"StructMapInKeyB"), MakeItem(163, n"StructMapInValueB"));
		StructMapInResult = StructMapInSignal.Execute(StructMapInItems);

		StructMapOutSignal.Execute(StructMapOutResult);
		FDelegateContainerStruct StructMapOutFound;
		bStructMapOutPreserved =
			StructMapOutResult.Find(MakeItem(71, n"StructMapOutKeyB"), StructMapOutFound)
			&& StructMapOutFound.ID == 171
			&& StructMapOutFound.Tag == n"StructMapOutValueB";

		StructMapInoutResultItems.Add(MakeItem(72, n"StructMapInoutKeyA"), MakeItem(172, n"StructMapInoutOriginal"));
		StructMapInoutResult = StructMapInoutSignal.Execute(StructMapInoutResultItems);

		StructMapReturnResult = StructMapReturnSignal.Execute();
		FDelegateContainerStruct StructMapReturnFound;
		bStructMapReturnPreserved =
			StructMapReturnResult.Find(MakeItem(75, n"StructMapReturnKeyB"), StructMapReturnFound)
			&& StructMapReturnFound.ID == 175
			&& StructMapReturnFound.Tag == n"StructMapReturnValueB";

		TSet<FDelegateContainerStruct> SetValueItems;
		SetValueItems.Add(MakeItem(10, n"SetValueA"));
		SetValueItems.Add(MakeItem(11, n"SetValueB"));
		SetValueResult = SetValueSignal.Execute(SetValueItems);

		TSet<FDelegateContainerStruct> SetInItems;
		SetInItems.Add(MakeItem(12, n"SetInA"));
		SetInItems.Add(MakeItem(13, n"SetInB"));
		SetInResult = SetInSignal.Execute(SetInItems);

		SetOutSignal.Execute(SetOutResult);

		SetInoutResultItems.Add(MakeItem(10, n"SetInoutA"));
		SetInoutResult = SetInoutSignal.Execute(SetInoutResultItems);

		SetReturnResult = SetReturnSignal.Execute();
	}

	// Observe the default StructMapValueResult.
	UFUNCTION()
	int StructMapValueResultDefaultZero()
	{
		return StructMapValueResult;
	}

	// Observe empty set Num.
	UFUNCTION()
	int EmptySetDefaultNum()
	{
		TSet<FDelegateContainerStruct> Items;
		return Items.Num();
	}

	// Observe that mutating an item copy leaves the original.
	UFUNCTION()
	bool ItemCopyIndependence()
	{
		FDelegateContainerStruct Original;
		Original.ID = 161;
		Original.Tag = n"StructMapValueValueB";
		FDelegateContainerStruct Copy = Original;
		Copy.ID = 0;
		if (Original.ID != 161)
		{
			return false;
		}
		return Copy.ID == 0;
	}
}
/** @end */

/**
 * @begin delegate-container-struct-map-set-handler-round-trip
 * @summary Struct-map and set handler round-trips. HandleStructMapValue preserves ID 161. HandleSetValue Contains SetValueB. Empty TMap/TSet Num 0. Zero-ID key miss.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateContainerStruct
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two items by ID and Tag.
	bool opEquals(const FDelegateContainerStruct&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructDelegateContainerActor : AActor
{
	UPROPERTY()
	bool bStructMapValuePreserved = false;

	UPROPERTY()
	bool bStructMapInPreserved = false;

	UPROPERTY()
	bool bStructMapInoutPreserved = false;

	UPROPERTY()
	bool bSetValuePreserved = false;

	UPROPERTY()
	bool bSetInPreserved = false;

	// Build a container item from an id and tag.
	FDelegateContainerStruct MakeItem(int ID, FName Tag)
	{
		FDelegateContainerStruct Item;
		Item.ID = ID;
		Item.Tag = Tag;
		return Item;
	}

	// Count a struct-to-struct map by value and record Find key 61 ID 161.
	UFUNCTION()
	int HandleStructMapValue(TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items)
	{
		FDelegateContainerStruct Found;
		bStructMapValuePreserved =
			Items.Find(MakeItem(61, n"StructMapValueKeyB"), Found)
			&& Found.ID == 161
			&& Found.Tag == n"StructMapValueValueB";
		return Items.Num();
	}

	// Count a const struct-to-struct map as &in and record Find key 62 ID 162.
	UFUNCTION()
	int HandleStructMapIn(const TMap<FDelegateContainerStruct, FDelegateContainerStruct>&in Items)
	{
		FDelegateContainerStruct Found;
		bStructMapInPreserved =
			Items.Find(MakeItem(62, n"StructMapInKeyA"), Found)
			&& Found.ID == 162
			&& Found.Tag == n"StructMapInValueA";
		return Items.Num() + 60;
	}

	// Fill an &out struct-to-struct map with two entries.
	UFUNCTION()
	void HandleStructMapOut(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&out Items)
	{
		Items.Add(MakeItem(70, n"StructMapOutKeyA"), MakeItem(170, n"StructMapOutValueA"));
		Items.Add(MakeItem(71, n"StructMapOutKeyB"), MakeItem(171, n"StructMapOutValueB"));
	}

	// Mutate an &inout struct-to-struct map, rewriting key 72 to ID 272.
	UFUNCTION()
	int HandleStructMapInout(TMap<FDelegateContainerStruct, FDelegateContainerStruct>&inout Items)
	{
		FDelegateContainerStruct Existing = MakeItem(72, n"StructMapInoutKeyA");
		Items.Remove(Existing);
		Items.Add(Existing, MakeItem(272, n"StructMapInoutMutated"));
		Items.Add(MakeItem(73, n"StructMapInoutKeyB"), MakeItem(173, n"StructMapInoutAdded"));

		FDelegateContainerStruct Found;
		bStructMapInoutPreserved =
			Items.Find(Existing, Found)
			&& Found.ID == 272
			&& Found.Tag == n"StructMapInoutMutated";
		return Items.Num() + Found.ID;
	}

	// Return a struct-to-struct map of two entries.
	UFUNCTION()
	TMap<FDelegateContainerStruct, FDelegateContainerStruct> HandleStructMapReturn()
	{
		TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items;
		Items.Add(MakeItem(74, n"StructMapReturnKeyA"), MakeItem(174, n"StructMapReturnValueA"));
		Items.Add(MakeItem(75, n"StructMapReturnKeyB"), MakeItem(175, n"StructMapReturnValueB"));
		return Items;
	}

	// Count a set by value and record Contains SetValueB.
	UFUNCTION()
	int HandleSetValue(TSet<FDelegateContainerStruct> Items)
	{
		bSetValuePreserved = Items.Contains(MakeItem(11, n"SetValueB"));
		return Items.Num();
	}

	// Count a const set as &in and record Contains SetInA.
	UFUNCTION()
	int HandleSetIn(const TSet<FDelegateContainerStruct>&in Items)
	{
		bSetInPreserved = Items.Contains(MakeItem(12, n"SetInA"));
		return Items.Num() + 30;
	}

	// Fill an &out set with two items.
	UFUNCTION()
	void HandleSetOut(TSet<FDelegateContainerStruct>&out Items)
	{
		Items.Add(MakeItem(20, n"SetOutA"));
		Items.Add(MakeItem(21, n"SetOutB"));
	}

	// Mutate an &inout set by removing SetInoutA and adding SetInoutAdded.
	UFUNCTION()
	int HandleSetInout(TSet<FDelegateContainerStruct>&inout Items)
	{
		Items.Remove(MakeItem(10, n"SetInoutA"));
		Items.Add(MakeItem(22, n"SetInoutAdded"));
		return Items.Num() + 40;
	}

	// Return a set of two items.
	UFUNCTION()
	TSet<FDelegateContainerStruct> HandleSetReturn()
	{
		TSet<FDelegateContainerStruct> Items;
		Items.Add(MakeItem(30, n"SetReturnA"));
		Items.Add(MakeItem(31, n"SetReturnB"));
		return Items;
	}

	// Observe empty struct-to-struct map Num.
	UFUNCTION()
	int EmptyMapDefaultNum()
	{
		TMap<FDelegateContainerStruct, FDelegateContainerStruct> Items;
		return Items.Num();
	}

	// Observe empty set Num.
	UFUNCTION()
	int EmptySetDefaultNum()
	{
		TSet<FDelegateContainerStruct> Items;
		return Items.Num();
	}

	// Observe Find of a zero-ID key on an empty map.
	UFUNCTION()
	bool ZeroKeyMissingBoundary()
	{
		TMap<FDelegateContainerStruct, int> Items;
		FDelegateContainerStruct Zero;
		int Found = 0;
		if (Items.Find(Zero, Found))
		{
			return false;
		}
		return Found == 0;
	}
}
/** @end */

/**
 * @begin delegate-enum-class-compile
 * @summary An enum class plus a unicast, a multicast, and an abstract UCLASS. Alpha is 0, Beta is 4, and Gamma follows Beta. FCompilerTransferDelegate is single-cast; FCompilerTransferEvent is multicast; Score and GetScore exist.
 * @topic Deferred
 */
UENUM(BlueprintType)
enum class ECompilerTransferState : uint16
{
	Alpha,
	Beta = 4,
	Gamma
}

// A unicast that takes an int.
delegate void FCompilerTransferDelegate(int Value);

// A multicast that takes a UClass and a label.
event void FCompilerTransferEvent(UClass TypeValue, FString Label);

UCLASS(Abstract, BlueprintType)
class UCompilerTransferObject : UObject
{
	UPROPERTY()
	int Score;

	// Returns Score.
	UFUNCTION()
	int GetScore()
	{
		return Score;
	}

	// Observe that Alpha is 0.
	UFUNCTION()
	int AlphaDefault()
	{
		return int(ECompilerTransferState::Alpha);
	}

	// Observe that Beta is 4.
	UFUNCTION()
	int BetaBoundary()
	{
		return int(ECompilerTransferState::Beta);
	}

	// Observe that Gamma follows Beta.
	UFUNCTION()
	int GammaAfterBeta()
	{
		return int(ECompilerTransferState::Gamma);
	}

	// Observe that a default-constructed handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCompilerTransferObject Obj;
		return Obj == nullptr;
	}
}
/** @end */

/**
 * @begin delegate-execute-if-bound
 * @summary ExecuteIfBound unbound, bound, then cleared. After BeginPlay, Counter is 3. Before BeginPlay, Counter is 0.
 * @topic BeginPlay, Deferred
 */
// A parameterless void unicast.
delegate void FCoverageExecuteIfBoundDelegate();

UCLASS()
class ACoverageDelegateExecuteIfBoundActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	FCoverageExecuteIfBoundDelegate OnDelegate;

	// Walks ExecuteIfBound unbound, bound, and cleared.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnDelegate.ExecuteIfBound();
		Counter = 1;

		OnDelegate.BindUFunction(this, n"HandleDelegate");
		OnDelegate.ExecuteIfBound();

		OnDelegate.Clear();
		OnDelegate.ExecuteIfBound();
		Counter = 3;
	}

	// Sets Counter to 2 when the bound ExecuteIfBound runs.
	UFUNCTION()
	void HandleDelegate()
	{
		Counter = 2;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateExecuteIfBoundActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefault()
	{
		return Counter;
	}
}
/** @end */

/**
 * @begin delegate-member-and-parameter-reflection
 * @summary Delegate UPROPERTY and UFUNCTION parameter reflection. ExecuteCallbackPath returns 42 from DoubleValue(21). An unbound ConsumeCallback returns -1.
 * @topic Deferred
 */
// A multicast that reports a value and a label.
delegate void FCoverageDelegateMemberSignal(int Value, const FString&in Label);

// A unicast that returns an int from a value.
delegate int FCoverageDelegateCallback(int Value);

UCLASS()
class UCoverageDelegateReflectionObject : UObject
{
	UPROPERTY()
	FCoverageDelegateMemberSignal OnMemberSignal;

	// Executes Callback with 21, or -1 when unbound.
	UFUNCTION()
	int ConsumeCallback(FCoverageDelegateCallback Callback)
	{
		if (!Callback.IsBound())
		{
			return -1;
		}

		return Callback.Execute(21);
	}

	// Doubles Value.
	UFUNCTION()
	int DoubleValue(int Value)
	{
		return Value * 2;
	}

	// Binds DoubleValue and consumes the callback.
	UFUNCTION()
	int ExecuteCallbackPath()
	{
		FCoverageDelegateCallback Callback;
		Callback.BindUFunction(this, n"DoubleValue");
		return ConsumeCallback(Callback);
	}

	// Observe that a default-constructed object handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCoverageDelegateReflectionObject Obj;
		return Obj == nullptr;
	}

	// Observe the DoubleValue callback path.
	UFUNCTION()
	int CallbackPathReturnsFortyTwo()
	{
		return ExecuteCallbackPath();
	}

	// Observe that an unbound ConsumeCallback returns -1.
	UFUNCTION()
	int UnboundConsumeReturnsMinusOne()
	{
		FCoverageDelegateCallback Callback;
		return ConsumeCallback(Callback);
	}
}
/** @end */

/**
 * @begin delegate-member-runtime-clear-boundary
 * @summary UPROPERTY bind, Execute, Clear, then ExecuteIfBound. After BeginPlay, bInitialBound is false, bBoundAfterBind is true, LastWeight is 2.5, LastLabel is "member", bBoundAfterClear is false, and CallCount is 1.
 * @topic BeginPlay, Deferred
 */
// A unicast that reports a weight and a label.
delegate void FCoverageDelegateAction(float Weight, const FString&in Label);

UCLASS()
class ACoverageDelegateMemberRuntimeActor : AActor
{
	UPROPERTY()
	FCoverageDelegateAction OnAction;

	UPROPERTY()
	bool bInitialBound = true;

	UPROPERTY()
	bool bBoundAfterBind = false;

	UPROPERTY()
	bool bBoundAfterClear = true;

	UPROPERTY()
	float LastWeight = 0.0f;

	UPROPERTY()
	FString LastLabel;

	UPROPERTY()
	int CallCount = 0;

	// Walks IsBound, BindUFunction, Execute, Clear, and ExecuteIfBound.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bInitialBound = OnAction.IsBound();

		OnAction.BindUFunction(this, n"HandleAction");
		bBoundAfterBind = OnAction.IsBound();
		OnAction.Execute(2.5f, "member");

		OnAction.Clear();
		bBoundAfterClear = OnAction.IsBound();
		OnAction.ExecuteIfBound(9.0f, "cleared");
	}

	// Records Weight, Label, and increments CallCount.
	UFUNCTION()
	void HandleAction(float Weight, const FString&in Label)
	{
		LastWeight = Weight;
		LastLabel = Label;
		CallCount += 1;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateMemberRuntimeActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay CallCount.
	UFUNCTION()
	int CallCountDefault()
	{
		return CallCount;
	}

	// Observe that bInitialBound starts true before BeginPlay.
	UFUNCTION()
	bool InitialBoundDefaultTrue()
	{
		return bInitialBound;
	}
}
/** @end */

/**
 * @begin delegate-object-and-enum-return-values
 * @summary AActor and UENUM delegate returns. After BeginPlay, ReturnedActor is self, bReturnedSelf is true, and ReturnedRoute is Matched.
 * @topic BeginPlay, Deferred
 */
UENUM()
enum ECoverageDelegateObjectRoute
{
	Missing,
	Matched,
	Fallback
}

// A unicast that returns an AActor.
delegate AActor FDelegateActorReturn();

// A unicast that classifies an actor as a route enum.
delegate ECoverageDelegateObjectRoute FDelegateEnumReturn(AActor ActorValue);

UCLASS()
class ACoverageDelegateObjectEnumReturnActor : AActor
{
	UPROPERTY()
	AActor ReturnedActor;

	UPROPERTY()
	ECoverageDelegateObjectRoute ReturnedRoute = ECoverageDelegateObjectRoute::Missing;

	UPROPERTY()
	bool bReturnedSelf = false;

	// Binds ReturnSelfActor and ClassifyActor, then executes both.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FDelegateActorReturn ActorReturn;
		ActorReturn.BindUFunction(this, n"ReturnSelfActor");
		ReturnedActor = ActorReturn.Execute();
		bReturnedSelf = ReturnedActor == this;

		FDelegateEnumReturn EnumReturn;
		EnumReturn.BindUFunction(this, n"ClassifyActor");
		ReturnedRoute = EnumReturn.Execute(ReturnedActor);
	}

	// Returns this actor.
	UFUNCTION()
	AActor ReturnSelfActor()
	{
		return this;
	}

	// Classifies ActorValue as Matched when it is this, else Fallback.
	UFUNCTION()
	ECoverageDelegateObjectRoute ClassifyActor(AActor ActorValue)
	{
		if (ActorValue == this)
		{
			return ECoverageDelegateObjectRoute::Matched;
		}

		return ECoverageDelegateObjectRoute::Fallback;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateObjectEnumReturnActor Actor;
		return Actor == nullptr;
	}

	// Observe that ReturnedActor starts null.
	UFUNCTION()
	bool ReturnedActorDefaultNull()
	{
		return ReturnedActor == nullptr;
	}

	// Observe the pre-BeginPlay bReturnedSelf flag.
	UFUNCTION()
	bool ReturnedSelfDefault()
	{
		return bReturnedSelf;
	}
}
/** @end */

/**
 * @begin delegate-parameter-reflection-and-runtime-matrix
 * @summary A UFUNCTION delegate parameter execute plus reflection. ExerciseDelegateParameter returns 42 (20 + "DelegateLabel".Len() + 9). Unbound AcceptDelegate returns -1.
 * @topic Deferred
 */
// A unicast that computes from a value and a label.
delegate int FCoverageUFunctionComputeDelegate(int Value, const FString&in Label);

UCLASS()
class ACoverageUFunctionDelegateActor : AActor
{
	UPROPERTY()
	int LastDelegateResult = 0;

	UPROPERTY()
	FString LastDelegateLabel;

	// Executes Callback with 20 / "DelegateLabel", or -1 when unbound.
	UFUNCTION(BlueprintCallable, Category="Coverage|Delegate")
	int AcceptDelegate(FCoverageUFunctionComputeDelegate Callback)
	{
		if (!Callback.IsBound())
		{
			LastDelegateResult = -1;
			return -1;
		}

		LastDelegateResult = Callback.Execute(20, "DelegateLabel");
		return LastDelegateResult;
	}

	// Stores Label and returns Value plus Label length plus 9.
	UFUNCTION(BlueprintCallable, Category="Coverage|Delegate")
	int ComputeFromDelegate(int Value, FString Label)
	{
		LastDelegateLabel = Label;
		return Value + Label.Len() + 9;
	}

	// Binds ComputeFromDelegate and accepts the callback.
	UFUNCTION(BlueprintCallable, Category="Coverage|Delegate")
	int ExerciseDelegateParameter()
	{
		FCoverageUFunctionComputeDelegate Callback;
		Callback.BindUFunction(this, n"ComputeFromDelegate");
		return AcceptDelegate(Callback);
	}

	// Observe the default LastDelegateResult.
	UFUNCTION()
	int LastDelegateResultDefaultZero()
	{
		return LastDelegateResult;
	}

	// Observe that LastDelegateLabel starts empty.
	UFUNCTION()
	bool LastDelegateLabelDefaultEmpty()
	{
		return LastDelegateLabel.Len() == 0;
	}

	// Observe that an unbound compute delegate is unbound.
	UFUNCTION()
	int UnboundAcceptEmptyBoundary()
	{
		FCoverageUFunctionComputeDelegate Callback;
		if (!Callback.IsBound())
		{
			return -1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin delegate-parameters
 * @summary One-param then two-param Execute. After BeginPlay, ReceivedInt is 100 and ReceivedString is "Test". Before BeginPlay, ReceivedInt is 0 and the string is empty.
 * @topic BeginPlay, Deferred
 */
// A unicast that takes one int.
delegate void FCoverageIntDelegate(int Value);

// A unicast that takes an int and a string.
delegate void FCoverageIntStringDelegate(int IntValue, FString StringValue);

UCLASS()
class ACoverageDelegateParamsActor : AActor
{
	UPROPERTY()
	int ReceivedInt = 0;

	UPROPERTY()
	FString ReceivedString;

	FCoverageIntDelegate OnIntDelegate;
	FCoverageIntStringDelegate OnIntStringDelegate;

	// Binds both delegates and executes them.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnIntDelegate.BindUFunction(this, n"HandleIntDelegate");
		OnIntDelegate.Execute(42);

		OnIntStringDelegate.BindUFunction(this, n"HandleIntStringDelegate");
		OnIntStringDelegate.Execute(100, "Test");
	}

	// Stores Value in ReceivedInt.
	UFUNCTION()
	void HandleIntDelegate(int Value)
	{
		ReceivedInt = Value;
	}

	// Stores both Execute arguments.
	UFUNCTION()
	void HandleIntStringDelegate(int IntValue, FString StringValue)
	{
		ReceivedInt = IntValue;
		ReceivedString = StringValue;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateParamsActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay ReceivedInt.
	UFUNCTION()
	int ReceivedIntDefault()
	{
		return ReceivedInt;
	}

	// Observe the pre-BeginPlay ReceivedString.
	UFUNCTION()
	FString ReceivedStringDefault()
	{
		return ReceivedString;
	}
}
/** @end */

/**
 * @begin delegate-parameter-types
 * @summary Primitive, FString, and FVector unicast parameters. After BeginPlay, IntValue is 42, FloatValue is 3.14, BoolValue is true, StringValue is "Hello", and VectorValue is (1,2,3).
 * @topic BeginPlay, Deferred
 */
// A unicast that takes int, float, and bool.
delegate void FCoverageIntFloatBoolDelegate(int I, float F, bool B);

// A unicast that takes an FString.
delegate void FCoverageStringDelegate(FString S);

// A unicast that takes an FVector.
delegate void FCoverageVectorDelegate(FVector V);

UCLASS()
class ACoverageDelegateParamTypesActor : AActor
{
	UPROPERTY()
	int IntValue = 0;

	UPROPERTY()
	float FloatValue = 0.0f;

	UPROPERTY()
	bool BoolValue = false;

	UPROPERTY()
	FString StringValue;

	UPROPERTY()
	FVector VectorValue;

	FCoverageIntFloatBoolDelegate OnIntFloatBoolDelegate;
	FCoverageStringDelegate OnStringDelegate;
	FCoverageVectorDelegate OnVectorDelegate;

	// Binds and executes the primitive, string, and vector unicasts.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnIntFloatBoolDelegate.BindUFunction(this, n"HandleIntFloatBool");
		OnIntFloatBoolDelegate.Execute(42, 3.14f, true);

		OnStringDelegate.BindUFunction(this, n"HandleString");
		OnStringDelegate.Execute("Hello");

		OnVectorDelegate.BindUFunction(this, n"HandleVector");
		OnVectorDelegate.Execute(FVector(1.0f, 2.0f, 3.0f));
	}

	// Stores the primitive payload.
	UFUNCTION()
	void HandleIntFloatBool(int I, float F, bool B)
	{
		IntValue = I;
		FloatValue = F;
		BoolValue = B;
	}

	// Stores the string payload.
	UFUNCTION()
	void HandleString(FString S)
	{
		StringValue = S;
	}

	// Stores the vector payload.
	UFUNCTION()
	void HandleVector(FVector V)
	{
		VectorValue = V;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateParamTypesActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay IntValue.
	UFUNCTION()
	int IntDefault()
	{
		return IntValue;
	}

	// Observe that BoolValue starts false.
	UFUNCTION()
	bool BoolDefaultFalse()
	{
		return BoolValue;
	}
}
/** @end */

/**
 * @begin delegate-rebinding
 * @summary BindUFunction replaces the previous handler. After BeginPlay, Result is 2. Before BeginPlay, Result is 0.
 * @topic BeginPlay, Deferred
 */
// A parameterless void unicast.
delegate void FCoverageRebindingDelegate();

UCLASS()
class ACoverageDelegateRebindingActor : AActor
{
	UPROPERTY()
	int Result = 0;

	FCoverageRebindingDelegate OnDelegate;

	// Binds Handler1, executes, then rebinds Handler2 and executes again.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnDelegate.BindUFunction(this, n"Handler1");
		OnDelegate.Execute();

		OnDelegate.BindUFunction(this, n"Handler2");
		OnDelegate.Execute();
	}

	// The first handler.
	UFUNCTION()
	void Handler1()
	{
		Result = 1;
	}

	// The replacement handler.
	UFUNCTION()
	void Handler2()
	{
		Result = 2;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateRebindingActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay Result.
	UFUNCTION()
	int ResultDefault()
	{
		return Result;
	}
}
/** @end */

/**
 * @begin delegate-return-value
 * @summary Bool-return and int-return unicast delegates. After BeginPlay, BoolResult is true and IntResult is 100 (50*2). Before BeginPlay, BoolResult is false and IntResult is 0.
 * @topic BeginPlay, Deferred
 */
// A unicast that returns bool.
delegate bool FCoverageBoolRetDelegate();

// A unicast that returns int from an int argument.
delegate int FCoverageIntRetIntDelegate(int Value);

UCLASS()
class ACoverageDelegateRetValActor : AActor
{
	UPROPERTY()
	bool BoolResult = false;

	UPROPERTY()
	int IntResult = 0;

	FCoverageBoolRetDelegate OnBoolRetDelegate;
	FCoverageIntRetIntDelegate OnIntRetIntDelegate;

	// Binds both return delegates and stores Execute results.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnBoolRetDelegate.BindUFunction(this, n"HandleBoolRetDelegate");
		BoolResult = OnBoolRetDelegate.Execute();

		OnIntRetIntDelegate.BindUFunction(this, n"HandleIntRetIntDelegate");
		IntResult = OnIntRetIntDelegate.Execute(50);
	}

	// Returns true.
	UFUNCTION()
	bool HandleBoolRetDelegate()
	{
		return true;
	}

	// Returns Value * 2.
	UFUNCTION()
	int HandleIntRetIntDelegate(int Value)
	{
		return Value * 2;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateRetValActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay BoolResult.
	UFUNCTION()
	bool BoolDefaultFalse()
	{
		return BoolResult;
	}

	// Observe the pre-BeginPlay IntResult.
	UFUNCTION()
	int IntDefault()
	{
		return IntResult;
	}
}
/** @end */

/**
 * @begin delegate-script-struct-parameter-executes
 * @summary A script USTRUCT passed through Execute. After BeginPlay, DelegateWasBound is true and Result is 42 (19+23). An empty payload sums to 0.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FCoverageDelegatePayload
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	int Bonus = 0;
}

// A unicast that takes a script struct payload.
delegate int FCoverageDelegatePayloadCallback(FCoverageDelegatePayload Payload);

UCLASS()
class ACoverageDelegateScriptStructActor : AActor
{
	UPROPERTY()
	int Result = 0;

	UPROPERTY()
	bool DelegateWasBound = false;

	// Binds HandlePayload and executes a 19/23 payload.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FCoverageDelegatePayload Payload;
		Payload.Value = 19;
		Payload.Bonus = 23;

		FCoverageDelegatePayloadCallback Callback;
		Callback.BindUFunction(this, n"HandlePayload");
		DelegateWasBound = Callback.IsBound();
		Result = Callback.Execute(Payload);
	}

	// Returns Value plus Bonus.
	UFUNCTION()
	int HandlePayload(FCoverageDelegatePayload Payload)
	{
		return Payload.Value + Payload.Bonus;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateScriptStructActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay Result.
	UFUNCTION()
	int ResultDefault()
	{
		return Result;
	}

	// Observe that an empty payload sums to 0.
	UFUNCTION()
	int EmptyPayloadSum()
	{
		FCoverageDelegatePayload Empty;
		return Empty.Value + Empty.Bonus;
	}
}
/** @end */

/**
 * @begin delegate-script-struct-u-function-parameter-executes
 * @summary An AS USTRUCT UFUNCTION parameter path. InitializePayload then ConsumePayload returns 42 with LastValue 31 and LastBonus 11. An empty consume returns 0.
 */
USTRUCT()
struct FCoverageDelegateFunctionPayload
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	int Bonus = 0;
}

UCLASS()
class UCoverageDelegateFunctionPayloadReceiver : UObject
{
	UPROPERTY()
	FCoverageDelegateFunctionPayload Payload;

	UPROPERTY()
	int LastValue = 0;

	UPROPERTY()
	int LastBonus = 0;

	// Sets Payload to 31 / 11.
	UFUNCTION()
	void InitializePayload()
	{
		Payload.Value = 31;
		Payload.Bonus = 11;
	}

	// Records InputPayload and returns Value plus Bonus.
	UFUNCTION()
	int ConsumePayload(FCoverageDelegateFunctionPayload InputPayload)
	{
		LastValue = InputPayload.Value;
		LastBonus = InputPayload.Bonus;
		return InputPayload.Value + InputPayload.Bonus;
	}

	// Observe that a default-constructed receiver handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCoverageDelegateFunctionPayloadReceiver Receiver;
		return Receiver == nullptr;
	}

	// Observe InitializePayload then ConsumePayload.
	UFUNCTION()
	int ConsumeAfterInitialize()
	{
		InitializePayload();
		return ConsumePayload(Payload);
	}

	// Observe that consuming an empty payload returns 0.
	UFUNCTION()
	int EmptyConsume()
	{
		FCoverageDelegateFunctionPayload Empty;
		return ConsumePayload(Empty);
	}

	// Observe that copying a payload and clearing the copy leaves the original.
	UFUNCTION()
	bool PayloadCopyIndependence()
	{
		FCoverageDelegateFunctionPayload Original;
		Original.Value = 31;
		Original.Bonus = 11;
		FCoverageDelegateFunctionPayload Copy = Original;
		Copy.Value = 0;
		Copy.Bonus = 0;
		if (Original.Value != 31)
		{
			return false;
		}
		if (Original.Bonus != 11)
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.Bonus == 0;
	}
}
/** @end */

/**
 * @begin delegate-signature-consistency
 * @summary Single-cast versus multicast signature consistency. FCompilerSingleCastSignature is not multicast; FCompilerMultiCastSignature is multicast. The carrier is an empty UObject so reflection can name the types.
 * @topic Deferred
 */
// A unicast that takes an int.
delegate void FCompilerSingleCastSignature(int Value);

// A multicast that takes a UClass and a label.
event void FCompilerMultiCastSignature(UClass TypeValue, FString Label);

UCLASS()
class UCompilerDelegateCarrier : UObject
{
	// Observe that a default-constructed carrier handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCompilerDelegateCarrier Carrier;
		return Carrier == nullptr;
	}
}
/** @end */

/**
 * @begin delegate-signature-dependency-consumer
 * @summary HotReload version pair After: the payload adds AddedValue. After a full reload, Payload and Owner exist, Signal is kept, and the Payload parameter retargets the reloaded class.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationSignalPayload : UObject
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;

	// Observe the default payload Value.
	UFUNCTION()
	int DefaultValue()
	{
		return Value;
	}

	// Observe the default AddedValue.
	UFUNCTION()
	int DefaultAddedValue()
	{
		return AddedValue;
	}

	// Observe that zeroing this leaves Second at its defaults.
	UFUNCTION()
	bool ZeroAndIndependence(UClassGeneratorPropagationSignalPayload Second)
	{
		if (Second is null)
		{
			throw("DelegateSignatureDependencyConsumer setup: required Second is null");
		}
		Value = 0;
		AddedValue = 0;
		if (Value != 0)
		{
			return false;
		}
		if (AddedValue != 0)
		{
			return false;
		}
		if (Second.Value != 1)
		{
			return false;
		}
		return Second.AddedValue == 2;
	}
}

// A unicast whose parameter retargets the reloaded payload class.
delegate void FClassGeneratorPropagationSignal(UClassGeneratorPropagationSignalPayload Payload);

UCLASS()
class UClassGeneratorPropagationSignalOwner : UObject
{
	UPROPERTY()
	FClassGeneratorPropagationSignal Signal;
}
/** @end */

/**
 * @begin delegate-signature-dependency-provider
 * @summary HotReload version pair Before: the payload has Value only. The initial compile keeps Signal; the payload parameter targets this class. A later full reload adds AddedValue on the consumer version.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationSignalPayload : UObject
{
	UPROPERTY()
	int Value = 1;

	// Observe the default payload Value.
	UFUNCTION()
	int DefaultValue()
	{
		return Value;
	}

	// Observe assigning zero to Value.
	UFUNCTION()
	int ZeroBoundary()
	{
		Value = 0;
		return Value;
	}
}

// A unicast whose parameter is the provider payload class.
delegate void FClassGeneratorPropagationSignal(UClassGeneratorPropagationSignalPayload Payload);

UCLASS()
class UClassGeneratorPropagationSignalOwner : UObject
{
	UPROPERTY()
	FClassGeneratorPropagationSignal Signal;

	// Observe that Signal starts unbound.
	UFUNCTION()
	bool DefaultUnbound()
	{
		return !Signal.IsBound();
	}
}
/** @end */

/**
 * @begin delegate-signature-matrix
 * @summary Parameter-count, type, and return-value delegate matrix. After BeginPlay, CountResult is 15, TypeIntValue 42, TypeFloatValue 3.5, TypeBoolValue true, TypeStringValue Label, TypeNameValue NameTag, TypeVectorValue (1,2,3).
 * @topic BeginPlay, Deferred
 */
UENUM()
enum ECoverageDelegateState
{
	Idle,
	Active
}

// A unicast with no parameters.
delegate void FSignatureNoParam();

// A unicast with one int parameter.
delegate void FSignatureOneParam(int Value);

// A unicast with an int and a const string &in.
delegate void FSignatureTwoParams(int Value, const FString&in Label);

// A unicast with int, float, and bool parameters.
delegate void FSignatureThreeParams(int Value, float Weight, bool bEnabled);

// A unicast with four mixed parameters.
delegate void FSignatureFourParams(int Value, float Weight, bool bEnabled, const FString&in Label);

// A unicast covering the mixed type matrix.
delegate void FSignatureTypeMatrix(int Value, float Weight, bool bEnabled, const FString&in Label, FName Tag, FVector Location, const FVector&in Direction, AActor ActorValue, ECoverageDelegateState State);

// A unicast callback that receives an int.
delegate void FSignatureCallback(int Value);

// A unicast that returns bool.
delegate bool FSignatureBoolReturn();

// A unicast that returns int from a value.
delegate int FSignatureIntReturn(int Value);

// A unicast that returns float from a value.
delegate float FSignatureFloatReturn(float Value);

// A unicast that returns a string.
delegate FString FSignatureStringReturn();

// A unicast that returns a vector.
delegate FVector FSignatureVectorReturn();

UCLASS()
class ACoverageDelegateSignatureMatrixActor : AActor
{
	UPROPERTY()
	int CountResult = 0;

	UPROPERTY()
	int TypeIntValue = 0;

	UPROPERTY()
	float TypeFloatValue = 0.0f;

	UPROPERTY()
	bool TypeBoolValue = false;

	UPROPERTY()
	FString TypeStringValue;

	UPROPERTY()
	FName TypeNameValue;

	UPROPERTY()
	FVector TypeVectorValue;

	UPROPERTY()
	FVector TypeVectorRefValue;

	UPROPERTY()
	AActor TypeActorValue;

	UPROPERTY()
	ECoverageDelegateState TypeEnumValue = ECoverageDelegateState::Idle;

	UPROPERTY()
	bool BoolReturnValue = false;

	UPROPERTY()
	int IntReturnValue = 0;

	UPROPERTY()
	float FloatReturnValue = 0.0f;

	UPROPERTY()
	FString StringReturnValue;

	UPROPERTY()
	FVector VectorReturnValue;

	UPROPERTY()
	int CallbackValue = 0;

	UPROPERTY()
	int ConstRefCallbackValue = 0;

	// WorldStory: BeginPlay binds and executes the signature matrix.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FSignatureNoParam NoParam;
		FSignatureOneParam OneParam;
		FSignatureTwoParams TwoParams;
		FSignatureThreeParams ThreeParams;
		FSignatureFourParams FourParams;

		NoParam.BindUFunction(this, n"HandleNoParam");
		OneParam.BindUFunction(this, n"HandleOneParam");
		TwoParams.BindUFunction(this, n"HandleTwoParams");
		ThreeParams.BindUFunction(this, n"HandleThreeParams");
		FourParams.BindUFunction(this, n"HandleFourParams");

		NoParam.Execute();
		OneParam.Execute(2);
		TwoParams.Execute(3, "two");
		ThreeParams.Execute(4, 1.5f, true);
		FourParams.Execute(5, 2.5f, false, "four");

		FSignatureTypeMatrix TypeMatrix;
		TypeMatrix.BindUFunction(this, n"HandleTypeMatrix");
		TypeMatrix.Execute(42, 3.5f, true, "Label", n"NameTag", FVector(1.0f, 2.0f, 3.0f), FVector(4.0f, 5.0f, 6.0f), this, ECoverageDelegateState::Active);

		FSignatureBoolReturn BoolReturn;
		FSignatureIntReturn IntReturn;
		FSignatureFloatReturn FloatReturn;
		FSignatureStringReturn StringReturn;
		FSignatureVectorReturn VectorReturn;

		BoolReturn.BindUFunction(this, n"ReturnBool");
		IntReturn.BindUFunction(this, n"ReturnInt");
		FloatReturn.BindUFunction(this, n"ReturnFloat");
		StringReturn.BindUFunction(this, n"ReturnString");
		VectorReturn.BindUFunction(this, n"ReturnVector");

		BoolReturnValue = BoolReturn.Execute();
		IntReturnValue = IntReturn.Execute(12);
		FloatReturnValue = FloatReturn.Execute(2.0f);
		StringReturnValue = StringReturn.Execute();
		VectorReturnValue = VectorReturn.Execute();

		FSignatureCallback Callback;
		Callback.BindUFunction(this, n"HandleCallback");
		UseCallback(Callback);
		UseCallbackConstRef(Callback);
	}

	// Add 1 to CountResult.
	UFUNCTION()
	void HandleNoParam()
	{
		CountResult += 1;
	}

	// Add Value to CountResult.
	UFUNCTION()
	void HandleOneParam(int Value)
	{
		CountResult += Value;
	}

	// Add Value when Label is "two".
	UFUNCTION()
	void HandleTwoParams(int Value, const FString&in Label)
	{
		if (Label == "two")
		{
			CountResult += Value;
		}
	}

	// Add Value when bEnabled and Weight is 1.5.
	UFUNCTION()
	void HandleThreeParams(int Value, float Weight, bool bEnabled)
	{
		if (bEnabled && Weight == 1.5f)
		{
			CountResult += Value;
		}
	}

	// Add Value when !bEnabled, Weight 2.5, and Label four.
	UFUNCTION()
	void HandleFourParams(int Value, float Weight, bool bEnabled, const FString&in Label)
	{
		if (!bEnabled && Weight == 2.5f && Label == "four")
		{
			CountResult += Value;
		}
	}

	// Store the mixed type-matrix arguments.
	UFUNCTION()
	void HandleTypeMatrix(int Value, float Weight, bool bEnabled, const FString&in Label, FName Tag, FVector Location, const FVector&in Direction, AActor ActorValue, ECoverageDelegateState State)
	{
		TypeIntValue = Value;
		TypeFloatValue = Weight;
		TypeBoolValue = bEnabled;
		TypeStringValue = Label;
		TypeNameValue = Tag;
		TypeVectorValue = Location;
		TypeVectorRefValue = Direction;
		TypeActorValue = ActorValue;
		TypeEnumValue = State;
	}

	// Return true.
	UFUNCTION()
	bool ReturnBool()
	{
		return true;
	}

	// Return Value * 3.
	UFUNCTION()
	int ReturnInt(int Value)
	{
		return Value * 3;
	}

	// Return Value + 0.75.
	UFUNCTION()
	float ReturnFloat(float Value)
	{
		return Value + 0.75f;
	}

	// Return "delegate-string".
	UFUNCTION()
	FString ReturnString()
	{
		return "delegate-string";
	}

	// Return (7,8,9).
	UFUNCTION()
	FVector ReturnVector()
	{
		return FVector(7.0f, 8.0f, 9.0f);
	}

	// Execute Callback with 70.
	void UseCallback(FSignatureCallback Callback)
	{
		Callback.Execute(70);
	}

	// Execute Callback with 30 through const &in.
	void UseCallbackConstRef(const FSignatureCallback&in Callback)
	{
		Callback.Execute(30);
	}

	// Add Value to CallbackValue and ConstRefCallbackValue.
	UFUNCTION()
	void HandleCallback(int Value)
	{
		CallbackValue += Value;
		ConstRefCallbackValue += Value;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDelegateSignatureMatrixActor Actor;
		return Actor == nullptr;
	}

	// Observe the default CountResult.
	UFUNCTION()
	int CountDefault()
	{
		return CountResult;
	}

	// Observe the default TypeActorValue.
	UFUNCTION()
	bool TypeActorDefaultNull()
	{
		return TypeActorValue == nullptr;
	}
}
/** @end */

/**
 * @begin delegate-signature-metadata-round-trip
 * @summary Delegate and event signature metadata round-trip. The single-cast and multicast type names are substituted into C++; this carrier exists so the module compiles with zero diagnostics.
 * @topic Deferred
 */
// A unicast whose name is the single-cast metadata substitution.
delegate void FCompilerSingleMetadataRoundTrip(int Value);

// A multicast whose name is the multicast metadata substitution.
event void FCompilerMultiMetadataRoundTrip(UClass TypeValue, FString Label);

UCLASS()
class UCompilerDelegateMetadataCarrier : UObject
{
	// Observe that a default-constructed carrier handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCompilerDelegateMetadataCarrier Carrier;
		return Carrier == nullptr;
	}
}
/** @end */

/**
 * @begin delegate-with-struct-key-map-parameter-compiles
 * @summary A TMap of struct key to int as a delegate parameter and return. Default Hash is 0, same-id keys compare equal, and copies are independent.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FCompilerDelegateMapKey
{
	int ID = 0;

	// Equality of ID.
	bool opEquals(const FCompilerDelegateMapKey&in Other) const
	{
		return ID == Other.ID;
	}

	// A stable mix of ID.
	uint32 Hash() const
	{
		return uint32(ID);
	}
}

// A unicast that takes a struct-key map by const in-reference.
delegate int FCompilerStructKeyMapSignal(const TMap<FCompilerDelegateMapKey, int>&in Items);

// A unicast that returns a struct-key map.
delegate TMap<FCompilerDelegateMapKey, int> FCompilerStructKeyMapReturnSignal();

UCLASS()
class UCompilerDelegateStructKeyMapCarrier : UObject
{
	UPROPERTY()
	FCompilerStructKeyMapSignal Signal;

	UPROPERTY()
	FCompilerStructKeyMapReturnSignal ReturnSignal;

	// Observe the hash of a default key.
	UFUNCTION()
	int MapKeyDefaultHash()
	{
		FCompilerDelegateMapKey Key;
		return int(Key.Hash());
	}

	// Observe that two keys with ID 7 compare equal.
	UFUNCTION()
	bool MapKeyEqualsSameId()
	{
		FCompilerDelegateMapKey Left;
		FCompilerDelegateMapKey Right;
		Left.ID = 7;
		Right.ID = 7;
		return Left.opEquals(Right);
	}

	// Observe that copying a key and clearing the copy leaves the original.
	UFUNCTION()
	bool MapKeyCopyIndependence()
	{
		FCompilerDelegateMapKey Original;
		Original.ID = 3;
		FCompilerDelegateMapKey Copy = Original;
		Copy.ID = 0;
		if (Original.ID != 3)
		{
			return false;
		}
		if (Copy.ID != 0)
		{
			return false;
		}
		return !Original.opEquals(Copy);
	}

	// Observe that a default-constructed carrier handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCompilerDelegateStructKeyMapCarrier Carrier;
		return Carrier == nullptr;
	}
}
/** @end */

/**
 * @begin dynamic-delegate-basics
 * @summary Dynamic single-cast IsBound, BindUFunction, Execute, and Clear. After BeginPlay, Counter is 3 and DelegateWasCalled is true. Before BeginPlay, Counter is 0 and DelegateWasCalled is false.
 * @topic BeginPlay, Deferred
 */
// A parameterless void unicast used as a dynamic delegate.
delegate void FCoverageDynamicSimpleDelegate();

UCLASS()
class ACoverageDynamicDelegateBasicsActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	bool DelegateWasCalled = false;

	FCoverageDynamicSimpleDelegate OnDynamicEvent;

	// Walks IsBound, BindUFunction, Execute, and Clear on the dynamic unicast.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (!OnDynamicEvent.IsBound())
		{
			Counter = 1;
		}

		OnDynamicEvent.BindUFunction(this, n"HandleDynamicDelegate");

		if (OnDynamicEvent.IsBound())
		{
			Counter = 2;
		}

		OnDynamicEvent.Execute();

		OnDynamicEvent.Clear();
		if (!OnDynamicEvent.IsBound())
		{
			Counter = 3;
		}
	}

	// Records that the dynamic unicast ran.
	UFUNCTION()
	void HandleDynamicDelegate()
	{
		DelegateWasCalled = true;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDynamicDelegateBasicsActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefault()
	{
		return Counter;
	}

	// Observe that the handler has not run before BeginPlay.
	UFUNCTION()
	bool CalledDefaultFalse()
	{
		return DelegateWasCalled == false;
	}
}
/** @end */

/**
 * @begin dynamic-delegate-clear
 * @summary Multicast Clear removes all dynamic bindings. After BeginPlay, Counter is 1111. Before BeginPlay, Counter is 0 and the event is unbound.
 * @topic BeginPlay, Deferred
 */
// A parameterless multicast event.
event void FCoverageDynamicClearEvent();

UCLASS()
class ACoverageDynamicClearActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	FCoverageDynamicClearEvent OnEvent;

	// Adds three handlers, broadcasts, clears, and broadcasts again.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnEvent.AddUFunction(this, n"Handler1");
		OnEvent.AddUFunction(this, n"Handler2");
		OnEvent.AddUFunction(this, n"Handler3");

		OnEvent.Broadcast();

		OnEvent.Clear();

		OnEvent.Broadcast();

		if (!OnEvent.IsBound())
		{
			Counter += 1000;
		}
	}

	// Adds 1 to Counter.
	UFUNCTION()
	void Handler1()
	{
		Counter += 1;
	}

	// Adds 10 to Counter.
	UFUNCTION()
	void Handler2()
	{
		Counter += 10;
	}

	// Adds 100 to Counter.
	UFUNCTION()
	void Handler3()
	{
		Counter += 100;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefaultZero()
	{
		return Counter;
	}

	// Observe that OnEvent starts unbound.
	UFUNCTION()
	bool OnEventDefaultUnbound()
	{
		return !OnEvent.IsBound();
	}
}
/** @end */

/**
 * @begin dynamic-delegate-complex-parameters
 * @summary FVector, FString, and int pass through dynamic delegates. After BeginPlay, ReceivedVector is (10,20,30), ReceivedString is "Complex", and ReceivedInt is 42.
 * @topic BeginPlay, Deferred
 */
// A unicast that takes an FVector.
delegate void FCoverageDynamicVectorEvent(FVector V);

// A multicast that takes FVector, FString, and int.
event void FCoverageDynamicVectorStringIntEvent(FVector V, FString S, int I);

UCLASS()
class ACoverageDynamicComplexParamsActor : AActor
{
	UPROPERTY()
	FVector ReceivedVector;

	UPROPERTY()
	FString ReceivedString;

	UPROPERTY()
	int ReceivedInt = 0;

	FCoverageDynamicVectorEvent OnVectorEvent;
	FCoverageDynamicVectorStringIntEvent OnComplexEvent;

	// Executes the vector unicast, then broadcasts the complex multicast.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// FVector parameter
		OnVectorEvent.BindUFunction(this, n"HandleVectorEvent");
		OnVectorEvent.Execute(FVector(1.0f, 2.0f, 3.0f));

		// Multiple complex parameters
		OnComplexEvent.AddUFunction(this, n"HandleComplexEvent");
		OnComplexEvent.Broadcast(FVector(10.0f, 20.0f, 30.0f), "Complex", 42);
	}

	// Stores the vector payload.
	UFUNCTION()
	void HandleVectorEvent(FVector V)
	{
		ReceivedVector = V;
	}

	// Stores the complex payload.
	UFUNCTION()
	void HandleComplexEvent(FVector V, FString S, int I)
	{
		ReceivedVector = V;
		ReceivedString = S;
		ReceivedInt = I;
	}

	// Observe the default ReceivedVector.
	UFUNCTION()
	FVector ReceivedVectorDefaultZero()
	{
		return ReceivedVector;
	}

	// Observe the default ReceivedInt.
	UFUNCTION()
	int ReceivedIntDefaultZero()
	{
		return ReceivedInt;
	}

	// Observe that ReceivedString starts empty.
	UFUNCTION()
	bool ReceivedStringDefaultEmpty()
	{
		return ReceivedString.Len() == 0;
	}

	// Observe that copying a vector and overwriting the copy leaves the original.
	UFUNCTION()
	bool VectorCopyIndependence()
	{
		FVector Original = FVector(1.0f, 2.0f, 3.0f);
		FVector Copy = Original;
		Copy = FVector(10.0f, 20.0f, 30.0f);
		if (Original.X != 1.0f)
		{
			return false;
		}
		return Copy.X == 10.0f;
	}
}
/** @end */

/**
 * @begin dynamic-delegate-declaration-metadata
 * @summary Delegate versus event metadata on a UObject carrier. Single-cast delegates, multicast events, and named members are the reflection oracle.
 * @topic Deferred
 */
// A parameterless void unicast.
delegate void FCoverageDynamicNoParam();

// A unicast that takes an int.
delegate void FCoverageDynamicValue(int Value);

// A unicast that returns bool.
delegate bool FCoverageDynamicBoolResult();

// A parameterless multicast event.
event void FCoverageDynamicEvent();

// A multicast event carrying an int payload.
event void FCoverageDynamicValueEvent(int NewValue);

UCLASS()
class UCoverageDynamicDelegateMetadataObject : UObject
{
	UPROPERTY()
	FCoverageDynamicNoParam SingleNoParam;

	UPROPERTY()
	FCoverageDynamicValue SingleValue;

	UPROPERTY()
	FCoverageDynamicBoolResult SingleBoolResult;

	UPROPERTY()
	FCoverageDynamicEvent AssignableEvent;

	UPROPERTY()
	FCoverageDynamicValueEvent CallableValueEvent;

	// Observe that a default-constructed handle is non-null.
	UFUNCTION()
	bool DefaultNonNull()
	{
		UCoverageDynamicDelegateMetadataObject Obj;
		return Obj != nullptr;
	}

	// Observe that assigning nullptr yields a null handle.
	UFUNCTION()
	bool NullBoundary()
	{
		UCoverageDynamicDelegateMetadataObject Obj = nullptr;
		return Obj == nullptr;
	}
}
/** @end */

/**
 * @begin dynamic-delegate-declared-single-cast-runtime
 * @summary Declared single-cast delegates bind and execute. After BeginPlay, the bound flags are true, Counter is 18, ReceivedValue is 17, and ReturnResult is 36.
 * @topic BeginPlay, Deferred
 */
// A parameterless void unicast.
delegate void FCoverageDeclaredNoParam();

// A unicast that takes one int.
delegate void FCoverageDeclaredValue(int Value);

// A unicast that returns an int from a value.
delegate int FCoverageDeclaredRetVal(int Value);

UCLASS()
class ACoverageDynamicDeclaredRuntimeActor : AActor
{
	UPROPERTY()
	FCoverageDeclaredNoParam OnNoParam;

	UPROPERTY()
	FCoverageDeclaredValue OnValue;

	UPROPERTY()
	FCoverageDeclaredRetVal OnRetVal;

	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	int ReceivedValue = 0;

	UPROPERTY()
	int ReturnResult = 0;

	UPROPERTY()
	bool bNoParamBound = false;

	UPROPERTY()
	bool bValueBound = false;

	UPROPERTY()
	bool bRetValBound = false;

	// Binds the three unicasts and executes them.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnNoParam.BindUFunction(this, n"HandleNoParam");
		OnValue.BindUFunction(this, n"HandleValue");
		OnRetVal.BindUFunction(this, n"HandleRetVal");

		bNoParamBound = OnNoParam.IsBound();
		bValueBound = OnValue.IsBound();
		bRetValBound = OnRetVal.IsBound();

		OnNoParam.Execute();
		OnValue.Execute(17);
		ReturnResult = OnRetVal.Execute(25);
	}

	// Increments Counter.
	UFUNCTION()
	void HandleNoParam()
	{
		Counter += 1;
	}

	// Stores Value and adds it to Counter.
	UFUNCTION()
	void HandleValue(int Value)
	{
		ReceivedValue = Value;
		Counter += Value;
	}

	// Returns Value plus 11.
	UFUNCTION()
	int HandleRetVal(int Value)
	{
		return Value + 11;
	}

	// Observe the default Counter.
	UFUNCTION()
	int CounterDefaultZero()
	{
		return Counter;
	}

	// Observe that the bound flags start false.
	UFUNCTION()
	bool BoundFlagsDefaultFalse()
	{
		if (bNoParamBound)
		{
			return false;
		}
		if (bValueBound)
		{
			return false;
		}
		return !bRetValBound;
	}

	// Observe the zero-value return-handler boundary.
	UFUNCTION()
	int RetValZeroBoundary()
	{
		return 0 + 11;
	}
}
/** @end */

/**
 * @begin dynamic-delegate-parameters
 * @summary Dynamic single Execute then multicast Broadcast. After BeginPlay, ReceivedInt is 100 and ReceivedString is "Test". Before BeginPlay, ReceivedInt is 0 and the string is empty.
 * @topic BeginPlay, Deferred
 */
// A unicast that takes one int.
delegate void FCoverageDynamicIntEvent(int Value);

// A multicast that takes an int and a string.
event void FCoverageDynamicIntStringEvent(int IntValue, FString StringValue);

UCLASS()
class ACoverageDynamicParamsActor : AActor
{
	UPROPERTY()
	int ReceivedInt = 0;

	UPROPERTY()
	FString ReceivedString;

	FCoverageDynamicIntEvent OnIntEvent;
	FCoverageDynamicIntStringEvent OnIntStringEvent;

	// Executes the unicast then broadcasts the multicast.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnIntEvent.BindUFunction(this, n"HandleIntEvent");
		OnIntEvent.Execute(42);

		OnIntStringEvent.AddUFunction(this, n"HandleIntStringEvent");
		OnIntStringEvent.Broadcast(100, "Test");
	}

	// Stores Value in ReceivedInt.
	UFUNCTION()
	void HandleIntEvent(int Value)
	{
		ReceivedInt = Value;
	}

	// Stores both Broadcast arguments.
	UFUNCTION()
	void HandleIntStringEvent(int IntValue, FString StringValue)
	{
		ReceivedInt = IntValue;
		ReceivedString = StringValue;
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDynamicParamsActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay ReceivedInt.
	UFUNCTION()
	int ReceivedIntDefault()
	{
		return ReceivedInt;
	}

	// Observe the pre-BeginPlay ReceivedString.
	UFUNCTION()
	FString ReceivedStringDefault()
	{
		return ReceivedString;
	}
}
/** @end */

/**
 * @begin dynamic-delegate-return-value
 * @summary Single-cast dynamic delegates return values. After BeginPlay, BoolResult is true and IntResult is 100. Before BeginPlay, BoolResult is false and IntResult is 0.
 * @topic BeginPlay, Deferred
 */
// A unicast that returns bool.
delegate bool FCoverageDynamicBoolRetEvent();

// A unicast that returns int from an int argument.
delegate int FCoverageDynamicIntRetIntEvent(int Value);

UCLASS()
class ACoverageDynamicRetValActor : AActor
{
	UPROPERTY()
	bool BoolResult = false;

	UPROPERTY()
	int IntResult = 0;

	FCoverageDynamicBoolRetEvent OnBoolRetEvent;
	FCoverageDynamicIntRetIntEvent OnIntRetIntEvent;

	// Binds both return delegates and stores Execute results.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnBoolRetEvent.BindUFunction(this, n"HandleBoolRetEvent");
		BoolResult = OnBoolRetEvent.Execute();

		OnIntRetIntEvent.BindUFunction(this, n"HandleIntRetIntEvent");
		IntResult = OnIntRetIntEvent.Execute(50);
	}

	// Returns true.
	UFUNCTION()
	bool HandleBoolRetEvent()
	{
		return true;
	}

	// Returns Value * 2.
	UFUNCTION()
	int HandleIntRetIntEvent(int Value)
	{
		return Value * 2;
	}

	// Observe the pre-BeginPlay BoolResult.
	UFUNCTION()
	bool BoolResultDefaultFalse()
	{
		return !BoolResult;
	}

	// Observe the pre-BeginPlay IntResult.
	UFUNCTION()
	int IntResultDefaultZero()
	{
		return IntResult;
	}

	// Observe the zero-boundary doubling.
	UFUNCTION()
	int IntReturnZeroBoundary()
	{
		return 0 * 2;
	}
}
/** @end */

/**
 * @begin dynamic-delegate-serialization-round-trip
 * @summary Serialize bound single and multicast delegates. BindDelegates binds Single and Multi to Handler; serialized bytes restore those bindings.
 * @topic Deferred
 */
// A parameterless void unicast that is serialized.
delegate void FCoverageSerializedSingle();

// A parameterless multicast that is serialized.
event void FCoverageSerializedEvent();

UCLASS()
class UCoverageDynamicDelegateSerializationObject : UObject
{
	UPROPERTY()
	FCoverageSerializedSingle Single;

	UPROPERTY()
	FCoverageSerializedEvent Multi;

	// The named handler both delegates bind.
	UFUNCTION()
	void Handler()
	{
	}

	// Binds Single and Multi to Handler.
	UFUNCTION()
	void BindDelegates()
	{
		Single.BindUFunction(this, n"Handler");
		Multi.AddUFunction(this, n"Handler");
	}

	// Observe that a default-constructed handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCoverageDynamicDelegateSerializationObject Obj;
		return Obj == nullptr;
	}
}
/** @end */

/**
 * @begin dynamic-delegate-struct-payload-property-executes
 * @summary A USTRUCT payload crosses a multicast event. After BeginPlay, EventWasBound is true, ReceivedValue is 19, ReceivedBonus is 23, and Result is 42.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FCoverageDynamicPayload
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	int Bonus = 0;
}

// A multicast that takes a dynamic struct payload.
event void FCoverageDynamicPayloadEvent(FCoverageDynamicPayload Payload);

UCLASS()
class ACoverageDynamicStructPayloadActor : AActor
{
	UPROPERTY()
	FCoverageDynamicPayloadEvent OnPayload;

	UPROPERTY()
	int ReceivedValue = 0;

	UPROPERTY()
	int ReceivedBonus = 0;

	UPROPERTY()
	int Result = 0;

	UPROPERTY()
	bool EventWasBound = false;

	// Binds HandlePayload and broadcasts a 19/23 payload.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnPayload.AddUFunction(this, n"HandlePayload");
		EventWasBound = OnPayload.IsBound();

		FCoverageDynamicPayload Payload;
		Payload.Value = 19;
		Payload.Bonus = 23;
		OnPayload.Broadcast(Payload);
	}

	// Stores Value, Bonus, and their sum.
	UFUNCTION()
	void HandlePayload(FCoverageDynamicPayload Payload)
	{
		ReceivedValue = Payload.Value;
		ReceivedBonus = Payload.Bonus;
		Result = Payload.Value + Payload.Bonus;
	}

	// Observe that a default payload sums to 0.
	UFUNCTION()
	int PayloadDefaultZero()
	{
		FCoverageDynamicPayload Payload;
		return Payload.Value + Payload.Bonus;
	}

	// Observe that EventWasBound starts false.
	UFUNCTION()
	bool EventWasBoundDefaultFalse()
	{
		return !EventWasBound;
	}

	// Observe that copying a payload and clearing the copy leaves the original.
	UFUNCTION()
	bool PayloadCopyIndependence()
	{
		FCoverageDynamicPayload Original;
		Original.Value = 19;
		Original.Bonus = 23;
		FCoverageDynamicPayload Copy = Original;
		Copy.Value = 0;
		Copy.Bonus = 0;
		if (Original.Value != 19)
		{
			return false;
		}
		if (Original.Bonus != 23)
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.Bonus == 0;
	}
}
/** @end */

/**
 * @begin dynamic-multicast-delegate
 * @summary Multicast AddUFunction, Broadcast, and Unbind. After BeginPlay, Counter is 212 and Result is "ABCAC". Before BeginPlay, Counter is 0 and Result is empty.
 * @topic BeginPlay, Deferred
 */
// A parameterless multicast event.
event void FCoverageDynamicMulticastEvent();

UCLASS()
class ACoverageDynamicMulticastActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	FString Result;

	FCoverageDynamicMulticastEvent OnMulticastEvent;

	// Adds three listeners, broadcasts, unbinds Listener2, and broadcasts again.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnMulticastEvent.AddUFunction(this, n"Listener1");
		OnMulticastEvent.AddUFunction(this, n"Listener2");
		OnMulticastEvent.AddUFunction(this, n"Listener3");

		OnMulticastEvent.Broadcast();

		OnMulticastEvent.Unbind(this, n"Listener2");

		OnMulticastEvent.Broadcast();
	}

	// Adds 1 and appends A.
	UFUNCTION()
	void Listener1()
	{
		Counter += 1;
		Result += "A";
	}

	// Adds 10 and appends B.
	UFUNCTION()
	void Listener2()
	{
		Counter += 10;
		Result += "B";
	}

	// Adds 100 and appends C.
	UFUNCTION()
	void Listener3()
	{
		Counter += 100;
		Result += "C";
	}

	// Observe that a default-constructed actor handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageDynamicMulticastActor Actor;
		return Actor == nullptr;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefault()
	{
		return Counter;
	}

	// Observe the pre-BeginPlay Result.
	UFUNCTION()
	FString ResultDefault()
	{
		return Result;
	}
}
/** @end */

/**
 * @begin event-broadcast-fan-outs-to-all-listeners-and-delegate-execute-returns-value
 * @summary Multicast fan-out plus unicast Execute. After BeginPlay, ListenerOneCount is 2, ListenerTwoCount is 1, LastDamage is 7.0, DelegateWasBound is true, and LastCanInteractResult is true. ResolveCanInteract(0) is the false.
 * @topic BeginPlay, Deferred
 */
// A multicast event that reports damage, a crit flag, and an origin.
event void FFunctionalDamageEvent(float Damage, bool bWasCrit, FVector Origin);

// A unicast that answers whether a querier can interact.
delegate bool FFunctionalCanInteract(int32 Querier);

UCLASS()
class AFunctionalBroadcastActor : AActor
{
	UPROPERTY()
	int32 ListenerOneCount = 0;

	UPROPERTY()
	int32 ListenerTwoCount = 0;

	UPROPERTY()
	float LastDamage = 0.0;

	UPROPERTY()
	bool LastCanInteractResult = false;

	UPROPERTY()
	bool DelegateWasBound = false;

	UPROPERTY()
	FFunctionalDamageEvent DamageEvent;

	UPROPERTY()
	FFunctionalCanInteract CanInteract;

	// Records damage on listener one.
	UFUNCTION()
	void HandleDamageOne(float Damage, bool bWasCrit, FVector Origin)
	{
		ListenerOneCount += 1;
		LastDamage = Damage;
	}

	// Records listener two.
	UFUNCTION()
	void HandleDamageTwo(float Damage, bool bWasCrit, FVector Origin)
	{
		ListenerTwoCount += 1;
	}

	// Returns true when Querier is greater than 0.
	UFUNCTION()
	bool ResolveCanInteract(int32 Querier)
	{
		return Querier > 0;
	}

	// Binds both damage listeners, broadcasts, unbinds two, broadcasts again, then executes CanInteract.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DamageEvent.AddUFunction(this, n"HandleDamageOne");
		DamageEvent.AddUFunction(this, n"HandleDamageTwo");
		DamageEvent.Broadcast(42.0, false, FVector(1.0, 2.0, 3.0));

		DamageEvent.Unbind(this, n"HandleDamageTwo");
		DamageEvent.Broadcast(7.0, true, FVector::ZeroVector);

		CanInteract.BindUFunction(this, n"ResolveCanInteract");
		DelegateWasBound = CanInteract.IsBound();
		LastCanInteractResult = CanInteract.Execute(3);
	}

	// Observe the default fan-out state.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ListenerOneCount != 0)
		{
			return false;
		}
		if (ListenerTwoCount != 0)
		{
			return false;
		}
		if (LastDamage != 0.0)
		{
			return false;
		}
		if (LastCanInteractResult)
		{
			return false;
		}
		if (DelegateWasBound)
		{
			return false;
		}
		if (DamageEvent.IsBound())
		{
			return false;
		}
		return !CanInteract.IsBound();
	}

	// Observe ResolveCanInteract at zero, negative, and positive.
	UFUNCTION()
	bool ResolveCanInteractFalseZeroBoundary()
	{
		if (ResolveCanInteract(0))
		{
			return false;
		}
		if (ResolveCanInteract(-1))
		{
			return false;
		}
		return ResolveCanInteract(3);
	}

	// Observe a zero-damage write through listener one.
	UFUNCTION()
	int HandleDamageOneZeroDamageBoundary()
	{
		HandleDamageOne(0.0, false, FVector::ZeroVector);
		return ListenerOneCount;
	}
}
/** @end */

/**
 * @begin executes-delegate-with-script-struct-value-argument
 * @summary A script USTRUCT value argument through Execute. RunScriptStructDelegate returns 42 (19+23). An empty payload sums to 0.
 * @topic Deferred
 */
USTRUCT()
struct FDelegateScriptStructPayload
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	int Bonus = 0;
}

// A unicast that takes a script struct payload by value.
delegate int FDelegateScriptStructSignal(FDelegateScriptStructPayload Payload);

UCLASS()
class UDelegateScriptStructReceiver : UObject
{
	// Returns Value plus Bonus.
	UFUNCTION()
	int HandlePayload(FDelegateScriptStructPayload Payload)
	{
		return Payload.Value + Payload.Bonus;
	}

	// Binds HandlePayload and executes a 19/23 payload.
	UFUNCTION()
	int RunScriptStructDelegate()
	{
		FDelegateScriptStructPayload Payload;
		Payload.Value = 19;
		Payload.Bonus = 23;

		FDelegateScriptStructSignal Signal;
		Signal.BindUFunction(this, n"HandlePayload");
		return Signal.Execute(Payload);
	}

	// Observe that an empty payload sums to 0.
	UFUNCTION()
	int PayloadDefaultZero()
	{
		FDelegateScriptStructPayload Payload;
		return Payload.Value + Payload.Bonus;
	}

	// Observe that copying a payload and clearing the copy leaves the original.
	UFUNCTION()
	bool PayloadCopyIndependence()
	{
		FDelegateScriptStructPayload Original;
		Original.Value = 19;
		Original.Bonus = 23;
		FDelegateScriptStructPayload Copy = Original;
		Copy.Value = 0;
		Copy.Bonus = 0;
		if (Original.Value != 19)
		{
			return false;
		}
		if (Original.Bonus != 23)
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.Bonus == 0;
	}

	// Observe that a null receiver handle is null.
	UFUNCTION()
	bool ReceiverNullBoundary()
	{
		UDelegateScriptStructReceiver Receiver = nullptr;
		return Receiver == nullptr;
	}
}
/** @end */

/**
 * @begin execute-with-bound-native-callback
 * @summary Unicast Execute of a bound native callback. Script only Executes if IsBound. The native bind is runner-owned. An unbound TriggerHealthChanged is a no-op.
 * @topic Deferred
 */
// A unicast that reports health and a label.
delegate void FOnHealthChanged(int32 NewHealth, const FString&in Label);

UCLASS()
class ATestDelegateUnicast : AActor
{
	UPROPERTY()
	FOnHealthChanged OnHealthChanged;

	// Executes OnHealthChanged when it is bound.
	UFUNCTION()
	void TriggerHealthChanged(int32 NewHealth, const FString&in Label)
	{
		if (OnHealthChanged.IsBound())
		{
			OnHealthChanged.Execute(NewHealth, Label);
		}
	}

	// Observe that OnHealthChanged starts unbound.
	UFUNCTION()
	bool DefaultUnbound()
	{
		return !OnHealthChanged.IsBound();
	}

	// Observe that triggering an unbound delegate is a no-op.
	UFUNCTION()
	void UnboundTriggerIsNoOp()
	{
		TriggerHealthChanged(77, "Unicast");
		TriggerHealthChanged(0, "");
	}

	// Observe that triggering this leaves Second unbound.
	UFUNCTION()
	bool TwoLocalsIndependent(ATestDelegateUnicast Second)
	{
		if (Second is null)
		{
			throw("ExecuteWithBoundNativeCallback setup: required Second is null");
		}
		TriggerHealthChanged(77, "Unicast");
		if (OnHealthChanged.IsBound())
		{
			return false;
		}
		return !Second.OnHealthChanged.IsBound();
	}
}
/** @end */

/**
 * @begin existing-compile-delegates-remain-compatible
 * @summary A compile-events compatibility carrier. The module compiles and UCompilationEventsDelegates.Entry() returns 13.
 */
UCLASS()
class UCompilationEventsDelegates : UObject
{
	// The C++ execution oracle.
	UFUNCTION()
	int Entry()
	{
		return 13;
	}

	// Observe that a default-constructed handle is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCompilationEventsDelegates Obj;
		return Obj == nullptr;
	}

	// Observe Entry on a runner-owned instance.
	UFUNCTION()
	int EntryOnThis()
	{
		return Entry();
	}
}
/** @end */

/**
 * @begin extended-map-bool-float-begin-play
 * @summary BeginPlay executes bool/float map delegates. BoolStructValueResult 2, BoolStructOutPreserved Score 122, StructFloatReturn 342.5f. Empty maps Num 0. False-key miss.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateExtendedMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateExtendedMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 887 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 887) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateExtendedMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

// Bool-to-struct map by-value unicast.
delegate int FBoolStructMapValueSignal(TMap<bool, FDelegateExtendedMapValue> Items);

// Bool-to-struct map const-&in unicast.
delegate int FBoolStructMapInSignal(const TMap<bool, FDelegateExtendedMapValue>&in Items);

// Bool-to-struct map &out unicast.
delegate void FBoolStructMapOutSignal(TMap<bool, FDelegateExtendedMapValue>&out Items);

// Bool-to-struct map &inout unicast.
delegate int FBoolStructMapInoutSignal(TMap<bool, FDelegateExtendedMapValue>&inout Items);

// Bool-to-struct map return unicast.
delegate TMap<bool, FDelegateExtendedMapValue> FBoolStructMapReturnSignal();

// Struct-to-bool map by-value unicast.
delegate int FStructBoolMapValueSignal(TMap<FDelegateExtendedMapKey, bool> Items);

// Struct-to-bool map const-&in unicast.
delegate int FStructBoolMapInSignal(const TMap<FDelegateExtendedMapKey, bool>&in Items);

// Struct-to-bool map &out unicast.
delegate void FStructBoolMapOutSignal(TMap<FDelegateExtendedMapKey, bool>&out Items);

// Struct-to-bool map &inout unicast.
delegate int FStructBoolMapInoutSignal(TMap<FDelegateExtendedMapKey, bool>&inout Items);

// Struct-to-bool map return unicast.
delegate TMap<FDelegateExtendedMapKey, bool> FStructBoolMapReturnSignal();

// Struct-to-float map by-value unicast.
delegate int FStructFloatMapValueSignal(TMap<FDelegateExtendedMapKey, float> Items);

// Struct-to-float map const-&in unicast.
delegate int FStructFloatMapInSignal(const TMap<FDelegateExtendedMapKey, float>&in Items);

// Struct-to-float map &out unicast.
delegate void FStructFloatMapOutSignal(TMap<FDelegateExtendedMapKey, float>&out Items);

// Struct-to-float map &inout unicast.
delegate int FStructFloatMapInoutSignal(TMap<FDelegateExtendedMapKey, float>&inout Items);

// Struct-to-float map return unicast.
delegate TMap<FDelegateExtendedMapKey, float> FStructFloatMapReturnSignal();

UCLASS()
class ACoverageStructExtendedMapDelegateActor : AActor
{
	UPROPERTY()
	FBoolStructMapValueSignal BoolStructValueSignal;

	UPROPERTY()
	FBoolStructMapInSignal BoolStructInSignal;

	UPROPERTY()
	FBoolStructMapOutSignal BoolStructOutSignal;

	UPROPERTY()
	FBoolStructMapInoutSignal BoolStructInoutSignal;

	UPROPERTY()
	FBoolStructMapReturnSignal BoolStructReturnSignal;

	UPROPERTY()
	FStructBoolMapValueSignal StructBoolValueSignal;

	UPROPERTY()
	FStructBoolMapInSignal StructBoolInSignal;

	UPROPERTY()
	FStructBoolMapOutSignal StructBoolOutSignal;

	UPROPERTY()
	FStructBoolMapInoutSignal StructBoolInoutSignal;

	UPROPERTY()
	FStructBoolMapReturnSignal StructBoolReturnSignal;

	UPROPERTY()
	FStructFloatMapValueSignal StructFloatValueSignal;

	UPROPERTY()
	FStructFloatMapInSignal StructFloatInSignal;

	UPROPERTY()
	FStructFloatMapOutSignal StructFloatOutSignal;

	UPROPERTY()
	FStructFloatMapInoutSignal StructFloatInoutSignal;

	UPROPERTY()
	FStructFloatMapReturnSignal StructFloatReturnSignal;

	UPROPERTY()
	int BoolStructValueResult = 0;

	UPROPERTY()
	int BoolStructInResult = 0;

	UPROPERTY()
	int BoolStructInoutResult = 0;

	UPROPERTY()
	TMap<bool, FDelegateExtendedMapValue> BoolStructOutResult;

	UPROPERTY()
	TMap<bool, FDelegateExtendedMapValue> BoolStructInoutResultItems;

	UPROPERTY()
	TMap<bool, FDelegateExtendedMapValue> BoolStructReturnResult;

	UPROPERTY()
	bool BoolStructValuePreserved = false;

	UPROPERTY()
	bool BoolStructInPreserved = false;

	UPROPERTY()
	bool BoolStructOutPreserved = false;

	UPROPERTY()
	bool BoolStructInoutPreserved = false;

	UPROPERTY()
	bool BoolStructReturnPreserved = false;

	UPROPERTY()
	int StructBoolValueResult = 0;

	UPROPERTY()
	int StructBoolInResult = 0;

	UPROPERTY()
	int StructBoolInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, bool> StructBoolOutResult;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, bool> StructBoolInoutResultItems;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, bool> StructBoolReturnResult;

	UPROPERTY()
	bool StructBoolValuePreserved = false;

	UPROPERTY()
	bool StructBoolInPreserved = false;

	UPROPERTY()
	bool StructBoolOutPreserved = false;

	UPROPERTY()
	bool StructBoolInoutPreserved = false;

	UPROPERTY()
	bool StructBoolReturnPreserved = false;

	UPROPERTY()
	int StructFloatValueResult = 0;

	UPROPERTY()
	int StructFloatInResult = 0;

	UPROPERTY()
	int StructFloatInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, float> StructFloatOutResult;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, float> StructFloatInoutResultItems;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, float> StructFloatReturnResult;

	UPROPERTY()
	bool StructFloatValuePreserved = false;

	UPROPERTY()
	bool StructFloatInPreserved = false;

	UPROPERTY()
	bool StructFloatOutPreserved = false;

	UPROPERTY()
	bool StructFloatInoutPreserved = false;

	UPROPERTY()
	bool StructFloatReturnPreserved = false;

	// Build an extended map key from an id and tag.
	FDelegateExtendedMapKey MakeKey(int ID, FName Tag)
	{
		FDelegateExtendedMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build an extended map value from a score and label.
	FDelegateExtendedMapValue MakeValue(int Score, FString Label)
	{
		FDelegateExtendedMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Count a bool-to-struct map by value and record Find(false) Score 102.
	UFUNCTION()
	int HandleBoolStructValue(TMap<bool, FDelegateExtendedMapValue> Items)
	{
		FDelegateExtendedMapValue Found;
		BoolStructValuePreserved = Items.Find(false, Found) && Found.Score == 102 && Found.Label == "BoolValueFalse";
		return Items.Num();
	}

	// Count a const bool-to-struct map as &in and record Find(true) Score 111.
	UFUNCTION()
	int HandleBoolStructIn(const TMap<bool, FDelegateExtendedMapValue>&in Items)
	{
		FDelegateExtendedMapValue Found;
		BoolStructInPreserved = Items.Find(true, Found) && Found.Score == 111 && Found.Label == "BoolInTrue";
		return Items.Num() + 10;
	}

	// Fill an &out bool-to-struct map with true/false values.
	UFUNCTION()
	void HandleBoolStructOut(TMap<bool, FDelegateExtendedMapValue>&out Items)
	{
		Items.Add(true, MakeValue(121, "BoolOutTrue"));
		Items.Add(false, MakeValue(122, "BoolOutFalse"));
	}

	// Mutate an &inout bool-to-struct map, rewriting true to Score 231.
	UFUNCTION()
	int HandleBoolStructInout(TMap<bool, FDelegateExtendedMapValue>&inout Items)
	{
		FDelegateExtendedMapValue Found;
		if (Items.Find(true, Found))
		{
			Found.Score += 100;
			Found.Label = "BoolInoutMutated";
			Items.Add(true, Found);
		}
		Items.Add(false, MakeValue(132, "BoolInoutAdded"));
		BoolStructInoutResultItems = Items;
		FDelegateExtendedMapValue Mutated;
		BoolStructInoutPreserved = Items.Find(true, Mutated) && Mutated.Score == 231 && Mutated.Label == "BoolInoutMutated";
		return Items.Num() + Mutated.Score;
	}

	// Return a bool-to-struct map of true/false values.
	UFUNCTION()
	TMap<bool, FDelegateExtendedMapValue> HandleBoolStructReturn()
	{
		TMap<bool, FDelegateExtendedMapValue> Items;
		Items.Add(true, MakeValue(141, "BoolReturnTrue"));
		Items.Add(false, MakeValue(142, "BoolReturnFalse"));
		return Items;
	}

	// Count a struct-to-bool map by value and record Find key 201 as false.
	UFUNCTION()
	int HandleStructBoolValue(TMap<FDelegateExtendedMapKey, bool> Items)
	{
		bool Found = true;
		StructBoolValuePreserved = Items.Find(MakeKey(201, n"StructBoolValueB"), Found) && !Found;
		return Items.Num();
	}

	// Count a const struct-to-bool map as &in and record Find key 211 as true.
	UFUNCTION()
	int HandleStructBoolIn(const TMap<FDelegateExtendedMapKey, bool>&in Items)
	{
		bool Found = false;
		StructBoolInPreserved = Items.Find(MakeKey(211, n"StructBoolInB"), Found) && Found;
		return Items.Num() + 20;
	}

	// Fill an &out struct-to-bool map with two keys.
	UFUNCTION()
	void HandleStructBoolOut(TMap<FDelegateExtendedMapKey, bool>&out Items)
	{
		Items.Add(MakeKey(220, n"StructBoolOutA"), true);
		Items.Add(MakeKey(221, n"StructBoolOutB"), false);
	}

	// Mutate an &inout struct-to-bool map, flipping key 230.
	UFUNCTION()
	int HandleStructBoolInout(TMap<FDelegateExtendedMapKey, bool>&inout Items)
	{
		FDelegateExtendedMapKey Existing = MakeKey(230, n"StructBoolInoutA");
		bool Found = false;
		if (Items.Find(Existing, Found))
		{
			Items.Add(Existing, !Found);
		}
		Items.Add(MakeKey(231, n"StructBoolInoutB"), true);
		StructBoolInoutResultItems = Items;
		bool Mutated = false;
		StructBoolInoutPreserved = Items.Find(Existing, Mutated) && !Mutated;
		return Items.Num() + (Mutated ? 40 : 50);
	}

	// Return a struct-to-bool map of two keys.
	UFUNCTION()
	TMap<FDelegateExtendedMapKey, bool> HandleStructBoolReturn()
	{
		TMap<FDelegateExtendedMapKey, bool> Items;
		Items.Add(MakeKey(240, n"StructBoolReturnA"), true);
		Items.Add(MakeKey(241, n"StructBoolReturnB"), false);
		return Items;
	}

	// Count a struct-to-float map by value and record Find 302.5f.
	UFUNCTION()
	int HandleStructFloatValue(TMap<FDelegateExtendedMapKey, float> Items)
	{
		float Found = 0.0f;
		StructFloatValuePreserved = Items.Find(MakeKey(301, n"StructFloatValueB"), Found) && Found == 302.5f;
		return Items.Num();
	}

	// Count a const struct-to-float map as &in and record Find 312.5f.
	UFUNCTION()
	int HandleStructFloatIn(const TMap<FDelegateExtendedMapKey, float>&in Items)
	{
		float Found = 0.0f;
		StructFloatInPreserved = Items.Find(MakeKey(311, n"StructFloatInB"), Found) && Found == 312.5f;
		return Items.Num() + 30;
	}

	// Fill an &out struct-to-float map with two keys.
	UFUNCTION()
	void HandleStructFloatOut(TMap<FDelegateExtendedMapKey, float>&out Items)
	{
		Items.Add(MakeKey(320, n"StructFloatOutA"), 321.5f);
		Items.Add(MakeKey(321, n"StructFloatOutB"), 322.5f);
	}

	// Mutate an &inout struct-to-float map, adding 100 to key 330.
	UFUNCTION()
	int HandleStructFloatInout(TMap<FDelegateExtendedMapKey, float>&inout Items)
	{
		FDelegateExtendedMapKey Existing = MakeKey(330, n"StructFloatInoutA");
		float Found = 0.0f;
		if (Items.Find(Existing, Found))
		{
			Items.Add(Existing, Found + 100.0f);
		}
		Items.Add(MakeKey(331, n"StructFloatInoutB"), 332.5f);
		StructFloatInoutResultItems = Items;
		float Mutated = 0.0f;
		StructFloatInoutPreserved = Items.Find(Existing, Mutated) && Mutated == 431.5f;
		return Items.Num() + int(Mutated);
	}

	// Return a struct-to-float map of two keys.
	UFUNCTION()
	TMap<FDelegateExtendedMapKey, float> HandleStructFloatReturn()
	{
		TMap<FDelegateExtendedMapKey, float> Items;
		Items.Add(MakeKey(340, n"StructFloatReturnA"), 341.5f);
		Items.Add(MakeKey(341, n"StructFloatReturnB"), 342.5f);
		return Items;
	}

	// WorldStory: BeginPlay binds and executes bool/float map delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BoolStructValueSignal.BindUFunction(this, n"HandleBoolStructValue");
		BoolStructInSignal.BindUFunction(this, n"HandleBoolStructIn");
		BoolStructOutSignal.BindUFunction(this, n"HandleBoolStructOut");
		BoolStructInoutSignal.BindUFunction(this, n"HandleBoolStructInout");
		BoolStructReturnSignal.BindUFunction(this, n"HandleBoolStructReturn");

		TMap<bool, FDelegateExtendedMapValue> BoolStructValueItems;
		BoolStructValueItems.Add(true, MakeValue(101, "BoolValueTrue"));
		BoolStructValueItems.Add(false, MakeValue(102, "BoolValueFalse"));
		BoolStructValueResult = BoolStructValueSignal.Execute(BoolStructValueItems);

		TMap<bool, FDelegateExtendedMapValue> BoolStructInItems;
		BoolStructInItems.Add(true, MakeValue(111, "BoolInTrue"));
		BoolStructInItems.Add(false, MakeValue(112, "BoolInFalse"));
		BoolStructInResult = BoolStructInSignal.Execute(BoolStructInItems);

		BoolStructOutSignal.Execute(BoolStructOutResult);
		FDelegateExtendedMapValue BoolStructOutFound;
		BoolStructOutPreserved =
			BoolStructOutResult.Find(false, BoolStructOutFound)
			&& BoolStructOutFound.Score == 122
			&& BoolStructOutFound.Label == "BoolOutFalse";

		BoolStructInoutResultItems.Add(true, MakeValue(131, "BoolInoutOriginal"));
		BoolStructInoutResult = BoolStructInoutSignal.Execute(BoolStructInoutResultItems);

		BoolStructReturnResult = BoolStructReturnSignal.Execute();
		FDelegateExtendedMapValue BoolStructReturnFound;
		BoolStructReturnPreserved =
			BoolStructReturnResult.Find(false, BoolStructReturnFound)
			&& BoolStructReturnFound.Score == 142
			&& BoolStructReturnFound.Label == "BoolReturnFalse";

		StructBoolValueSignal.BindUFunction(this, n"HandleStructBoolValue");
		StructBoolInSignal.BindUFunction(this, n"HandleStructBoolIn");
		StructBoolOutSignal.BindUFunction(this, n"HandleStructBoolOut");
		StructBoolInoutSignal.BindUFunction(this, n"HandleStructBoolInout");
		StructBoolReturnSignal.BindUFunction(this, n"HandleStructBoolReturn");

		TMap<FDelegateExtendedMapKey, bool> StructBoolValueItems;
		StructBoolValueItems.Add(MakeKey(200, n"StructBoolValueA"), true);
		StructBoolValueItems.Add(MakeKey(201, n"StructBoolValueB"), false);
		StructBoolValueResult = StructBoolValueSignal.Execute(StructBoolValueItems);

		TMap<FDelegateExtendedMapKey, bool> StructBoolInItems;
		StructBoolInItems.Add(MakeKey(210, n"StructBoolInA"), false);
		StructBoolInItems.Add(MakeKey(211, n"StructBoolInB"), true);
		StructBoolInResult = StructBoolInSignal.Execute(StructBoolInItems);

		StructBoolOutSignal.Execute(StructBoolOutResult);
		bool StructBoolOutFound = true;
		StructBoolOutPreserved =
			StructBoolOutResult.Find(MakeKey(221, n"StructBoolOutB"), StructBoolOutFound)
			&& !StructBoolOutFound;

		StructBoolInoutResultItems.Add(MakeKey(230, n"StructBoolInoutA"), true);
		StructBoolInoutResult = StructBoolInoutSignal.Execute(StructBoolInoutResultItems);

		StructBoolReturnResult = StructBoolReturnSignal.Execute();
		bool StructBoolReturnFound = true;
		StructBoolReturnPreserved =
			StructBoolReturnResult.Find(MakeKey(241, n"StructBoolReturnB"), StructBoolReturnFound)
			&& !StructBoolReturnFound;

		StructFloatValueSignal.BindUFunction(this, n"HandleStructFloatValue");
		StructFloatInSignal.BindUFunction(this, n"HandleStructFloatIn");
		StructFloatOutSignal.BindUFunction(this, n"HandleStructFloatOut");
		StructFloatInoutSignal.BindUFunction(this, n"HandleStructFloatInout");
		StructFloatReturnSignal.BindUFunction(this, n"HandleStructFloatReturn");

		TMap<FDelegateExtendedMapKey, float> StructFloatValueItems;
		StructFloatValueItems.Add(MakeKey(300, n"StructFloatValueA"), 301.5f);
		StructFloatValueItems.Add(MakeKey(301, n"StructFloatValueB"), 302.5f);
		StructFloatValueResult = StructFloatValueSignal.Execute(StructFloatValueItems);

		TMap<FDelegateExtendedMapKey, float> StructFloatInItems;
		StructFloatInItems.Add(MakeKey(310, n"StructFloatInA"), 311.5f);
		StructFloatInItems.Add(MakeKey(311, n"StructFloatInB"), 312.5f);
		StructFloatInResult = StructFloatInSignal.Execute(StructFloatInItems);

		StructFloatOutSignal.Execute(StructFloatOutResult);
		float StructFloatOutFound = 0.0f;
		StructFloatOutPreserved =
			StructFloatOutResult.Find(MakeKey(321, n"StructFloatOutB"), StructFloatOutFound)
			&& StructFloatOutFound == 322.5f;

		StructFloatInoutResultItems.Add(MakeKey(330, n"StructFloatInoutA"), 331.5f);
		StructFloatInoutResult = StructFloatInoutSignal.Execute(StructFloatInoutResultItems);

		StructFloatReturnResult = StructFloatReturnSignal.Execute();
		float StructFloatReturnFound = 0.0f;
		StructFloatReturnPreserved =
			StructFloatReturnResult.Find(MakeKey(341, n"StructFloatReturnB"), StructFloatReturnFound)
			&& StructFloatReturnFound == 342.5f;
	}

	// Observe the default BoolStructValueResult.
	UFUNCTION()
	int BoolStructValueResultDefaultZero()
	{
		return BoolStructValueResult;
	}

	// Observe empty bool-to-struct map Num.
	UFUNCTION()
	int EmptyBoolMapDefaultNum()
	{
		TMap<bool, FDelegateExtendedMapValue> Items;
		return Items.Num();
	}

	// Observe that mutating a value copy leaves the original.
	UFUNCTION()
	bool ValueCopyIndependence()
	{
		FDelegateExtendedMapValue Original;
		Original.Score = 102;
		Original.Label = "BoolValueFalse";
		FDelegateExtendedMapValue Copy = Original;
		Copy.Score = 0;
		if (Original.Score != 102)
		{
			return false;
		}
		return Copy.Score == 0;
	}
}
/** @end */

/**
 * @begin extended-map-bool-float-delegate-storage
 * @summary Bool/float map-delegate types and storage. Default BoolStructValueResult 0, empty maps, preserved flags false. Default key ID 0. Empty TMap Num 0.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateExtendedMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateExtendedMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 887 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 887) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateExtendedMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

// Bool-to-struct map by-value unicast.
delegate int FBoolStructMapValueSignal(TMap<bool, FDelegateExtendedMapValue> Items);

// Bool-to-struct map const-&in unicast.
delegate int FBoolStructMapInSignal(const TMap<bool, FDelegateExtendedMapValue>&in Items);

// Bool-to-struct map &out unicast.
delegate void FBoolStructMapOutSignal(TMap<bool, FDelegateExtendedMapValue>&out Items);

// Bool-to-struct map &inout unicast.
delegate int FBoolStructMapInoutSignal(TMap<bool, FDelegateExtendedMapValue>&inout Items);

// Bool-to-struct map return unicast.
delegate TMap<bool, FDelegateExtendedMapValue> FBoolStructMapReturnSignal();

// Struct-to-bool map by-value unicast.
delegate int FStructBoolMapValueSignal(TMap<FDelegateExtendedMapKey, bool> Items);

// Struct-to-bool map const-&in unicast.
delegate int FStructBoolMapInSignal(const TMap<FDelegateExtendedMapKey, bool>&in Items);

// Struct-to-bool map &out unicast.
delegate void FStructBoolMapOutSignal(TMap<FDelegateExtendedMapKey, bool>&out Items);

// Struct-to-bool map &inout unicast.
delegate int FStructBoolMapInoutSignal(TMap<FDelegateExtendedMapKey, bool>&inout Items);

// Struct-to-bool map return unicast.
delegate TMap<FDelegateExtendedMapKey, bool> FStructBoolMapReturnSignal();

// Struct-to-float map by-value unicast.
delegate int FStructFloatMapValueSignal(TMap<FDelegateExtendedMapKey, float> Items);

// Struct-to-float map const-&in unicast.
delegate int FStructFloatMapInSignal(const TMap<FDelegateExtendedMapKey, float>&in Items);

// Struct-to-float map &out unicast.
delegate void FStructFloatMapOutSignal(TMap<FDelegateExtendedMapKey, float>&out Items);

// Struct-to-float map &inout unicast.
delegate int FStructFloatMapInoutSignal(TMap<FDelegateExtendedMapKey, float>&inout Items);

// Struct-to-float map return unicast.
delegate TMap<FDelegateExtendedMapKey, float> FStructFloatMapReturnSignal();

UCLASS()
class ACoverageStructExtendedMapDelegateActor : AActor
{
	UPROPERTY()
	FBoolStructMapValueSignal BoolStructValueSignal;

	UPROPERTY()
	FBoolStructMapInSignal BoolStructInSignal;

	UPROPERTY()
	FBoolStructMapOutSignal BoolStructOutSignal;

	UPROPERTY()
	FBoolStructMapInoutSignal BoolStructInoutSignal;

	UPROPERTY()
	FBoolStructMapReturnSignal BoolStructReturnSignal;

	UPROPERTY()
	FStructBoolMapValueSignal StructBoolValueSignal;

	UPROPERTY()
	FStructBoolMapInSignal StructBoolInSignal;

	UPROPERTY()
	FStructBoolMapOutSignal StructBoolOutSignal;

	UPROPERTY()
	FStructBoolMapInoutSignal StructBoolInoutSignal;

	UPROPERTY()
	FStructBoolMapReturnSignal StructBoolReturnSignal;

	UPROPERTY()
	FStructFloatMapValueSignal StructFloatValueSignal;

	UPROPERTY()
	FStructFloatMapInSignal StructFloatInSignal;

	UPROPERTY()
	FStructFloatMapOutSignal StructFloatOutSignal;

	UPROPERTY()
	FStructFloatMapInoutSignal StructFloatInoutSignal;

	UPROPERTY()
	FStructFloatMapReturnSignal StructFloatReturnSignal;

	UPROPERTY()
	int BoolStructValueResult = 0;

	UPROPERTY()
	int BoolStructInResult = 0;

	UPROPERTY()
	int BoolStructInoutResult = 0;

	UPROPERTY()
	TMap<bool, FDelegateExtendedMapValue> BoolStructOutResult;

	UPROPERTY()
	TMap<bool, FDelegateExtendedMapValue> BoolStructInoutResultItems;

	UPROPERTY()
	TMap<bool, FDelegateExtendedMapValue> BoolStructReturnResult;

	UPROPERTY()
	bool BoolStructValuePreserved = false;

	UPROPERTY()
	bool BoolStructInPreserved = false;

	UPROPERTY()
	bool BoolStructOutPreserved = false;

	UPROPERTY()
	bool BoolStructInoutPreserved = false;

	UPROPERTY()
	bool BoolStructReturnPreserved = false;

	UPROPERTY()
	int StructBoolValueResult = 0;

	UPROPERTY()
	int StructBoolInResult = 0;

	UPROPERTY()
	int StructBoolInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, bool> StructBoolOutResult;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, bool> StructBoolInoutResultItems;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, bool> StructBoolReturnResult;

	UPROPERTY()
	bool StructBoolValuePreserved = false;

	UPROPERTY()
	bool StructBoolInPreserved = false;

	UPROPERTY()
	bool StructBoolOutPreserved = false;

	UPROPERTY()
	bool StructBoolInoutPreserved = false;

	UPROPERTY()
	bool StructBoolReturnPreserved = false;

	UPROPERTY()
	int StructFloatValueResult = 0;

	UPROPERTY()
	int StructFloatInResult = 0;

	UPROPERTY()
	int StructFloatInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, float> StructFloatOutResult;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, float> StructFloatInoutResultItems;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, float> StructFloatReturnResult;

	UPROPERTY()
	bool StructFloatValuePreserved = false;

	UPROPERTY()
	bool StructFloatInPreserved = false;

	UPROPERTY()
	bool StructFloatOutPreserved = false;

	UPROPERTY()
	bool StructFloatInoutPreserved = false;

	UPROPERTY()
	bool StructFloatReturnPreserved = false;

	// Observe the default BoolStructValueResult.
	UFUNCTION()
	int BoolStructValueResultDefaultZero()
	{
		return BoolStructValueResult;
	}

	// Observe a default key ID plus Hash.
	UFUNCTION()
	int KeyDefaultZero()
	{
		FDelegateExtendedMapKey Key;
		return Key.ID + Key.Hash();
	}

	// Observe empty bool-to-struct map Num.
	UFUNCTION()
	int EmptyBoolMapDefaultNum()
	{
		TMap<bool, FDelegateExtendedMapValue> Items;
		return Items.Num();
	}

	// Observe that mutating a value copy leaves the original.
	UFUNCTION()
	bool ValueCopyIndependence()
	{
		FDelegateExtendedMapValue Original;
		Original.Score = 102;
		Original.Label = "BoolValueFalse";
		FDelegateExtendedMapValue Copy = Original;
		Copy.Score = 0;
		Copy.Label = "";
		if (Original.Score != 102)
		{
			return false;
		}
		return Copy.Score == 0;
	}
}
/** @end */

/**
 * @begin extended-map-bool-struct-and-struct-bool-handlers
 * @summary Bool-struct and struct-bool handlers. HandleBoolStructValue preserves Score 102 / BoolValueFalse. HandleStructBoolValue !Found for false value. Empty map Num 0. False-key lookup.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateExtendedMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateExtendedMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 887 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 887) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateExtendedMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructExtendedMapDelegateActor : AActor
{
	UPROPERTY()
	bool BoolStructValuePreserved = false;

	UPROPERTY()
	bool BoolStructInPreserved = false;

	UPROPERTY()
	bool BoolStructInoutPreserved = false;

	UPROPERTY()
	int BoolStructInoutResult = 0;

	UPROPERTY()
	TMap<bool, FDelegateExtendedMapValue> BoolStructInoutResultItems;

	UPROPERTY()
	bool StructBoolValuePreserved = false;

	UPROPERTY()
	bool StructBoolInPreserved = false;

	UPROPERTY()
	bool StructBoolInoutPreserved = false;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, bool> StructBoolInoutResultItems;

	// Build an extended map key from an id and tag.
	FDelegateExtendedMapKey MakeKey(int ID, FName Tag)
	{
		FDelegateExtendedMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build an extended map value from a score and label.
	FDelegateExtendedMapValue MakeValue(int Score, FString Label)
	{
		FDelegateExtendedMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Count a bool-to-struct map by value and record Find(false) Score 102.
	UFUNCTION()
	int HandleBoolStructValue(TMap<bool, FDelegateExtendedMapValue> Items)
	{
		FDelegateExtendedMapValue Found;
		BoolStructValuePreserved =
			Items.Find(false, Found)
			&& Found.Score == 102
			&& Found.Label == "BoolValueFalse";
		return Items.Num();
	}

	// Count a const bool-to-struct map as &in and record Find(true) Score 111.
	UFUNCTION()
	int HandleBoolStructIn(const TMap<bool, FDelegateExtendedMapValue>&in Items)
	{
		FDelegateExtendedMapValue Found;
		BoolStructInPreserved =
			Items.Find(true, Found)
			&& Found.Score == 111
			&& Found.Label == "BoolInTrue";
		return Items.Num() + 10;
	}

	// Fill an &out bool-to-struct map with true/false values.
	UFUNCTION()
	void HandleBoolStructOut(TMap<bool, FDelegateExtendedMapValue>&out Items)
	{
		Items.Add(true, MakeValue(121, "BoolOutTrue"));
		Items.Add(false, MakeValue(122, "BoolOutFalse"));
	}

	// Mutate an &inout bool-to-struct map, rewriting true to Score 231.
	UFUNCTION()
	int HandleBoolStructInout(TMap<bool, FDelegateExtendedMapValue>&inout Items)
	{
		FDelegateExtendedMapValue Found;
		if (Items.Find(true, Found))
		{
			Found.Score += 100;
			Found.Label = "BoolInoutMutated";
			Items.Add(true, Found);
		}
		Items.Add(false, MakeValue(132, "BoolInoutAdded"));
		BoolStructInoutResultItems = Items;
		FDelegateExtendedMapValue Mutated;
		BoolStructInoutPreserved =
			Items.Find(true, Mutated)
			&& Mutated.Score == 231
			&& Mutated.Label == "BoolInoutMutated";
		return Items.Num() + Mutated.Score;
	}

	// Return a bool-to-struct map of true/false values.
	UFUNCTION()
	TMap<bool, FDelegateExtendedMapValue> HandleBoolStructReturn()
	{
		TMap<bool, FDelegateExtendedMapValue> Items;
		Items.Add(true, MakeValue(141, "BoolReturnTrue"));
		Items.Add(false, MakeValue(142, "BoolReturnFalse"));
		return Items;
	}

	// Count a struct-to-bool map by value and record Find key 201 as false.
	UFUNCTION()
	int HandleStructBoolValue(TMap<FDelegateExtendedMapKey, bool> Items)
	{
		bool Found = true;
		StructBoolValuePreserved =
			Items.Find(MakeKey(201, n"StructBoolValueB"), Found)
			&& !Found;
		return Items.Num();
	}

	// Count a const struct-to-bool map as &in and record Find key 211 as true.
	UFUNCTION()
	int HandleStructBoolIn(const TMap<FDelegateExtendedMapKey, bool>&in Items)
	{
		bool Found = false;
		StructBoolInPreserved =
			Items.Find(MakeKey(211, n"StructBoolInB"), Found)
			&& Found;
		return Items.Num() + 20;
	}

	// Fill an &out struct-to-bool map with two keys.
	UFUNCTION()
	void HandleStructBoolOut(TMap<FDelegateExtendedMapKey, bool>&out Items)
	{
		Items.Add(MakeKey(220, n"StructBoolOutA"), true);
		Items.Add(MakeKey(221, n"StructBoolOutB"), false);
	}

	// Mutate an &inout struct-to-bool map, flipping key 230.
	UFUNCTION()
	int HandleStructBoolInout(TMap<FDelegateExtendedMapKey, bool>&inout Items)
	{
		FDelegateExtendedMapKey Existing = MakeKey(230, n"StructBoolInoutA");
		bool Found = false;
		if (Items.Find(Existing, Found))
		{
			Items.Add(Existing, !Found);
		}
		Items.Add(MakeKey(231, n"StructBoolInoutB"), true);
		StructBoolInoutResultItems = Items;
		bool Mutated = false;
		StructBoolInoutPreserved =
			Items.Find(Existing, Mutated)
			&& !Mutated;
		return Items.Num() + (Mutated ? 40 : 50);
	}

	// Return a struct-to-bool map of two keys.
	UFUNCTION()
	TMap<FDelegateExtendedMapKey, bool> HandleStructBoolReturn()
	{
		TMap<FDelegateExtendedMapKey, bool> Items;
		Items.Add(MakeKey(240, n"StructBoolReturnA"), true);
		Items.Add(MakeKey(241, n"StructBoolReturnB"), false);
		return Items;
	}

	// Observe empty bool-to-struct map Num.
	UFUNCTION()
	int EmptyBoolMapDefaultNum()
	{
		TMap<bool, FDelegateExtendedMapValue> Items;
		return Items.Num();
	}

	// Observe MakeValue of Score 0 empty Label.
	UFUNCTION()
	int MakeValueZeroBoundary()
	{
		FDelegateExtendedMapValue Value = MakeValue(0, "");
		return Value.Score + Value.Label.Len();
	}

	// Observe Find(false) on an empty map.
	UFUNCTION()
	bool FalseKeyMissingBoundary()
	{
		TMap<bool, FDelegateExtendedMapValue> Items;
		FDelegateExtendedMapValue Found;
		if (Items.Find(false, Found))
		{
			return false;
		}
		return Found.Score == 0;
	}
}
/** @end */

/**
 * @begin extended-map-struct-float-handlers
 * @summary Struct-float map handlers. HandleStructFloatValue preserves 302.5f. Inout mutates 331.5f to 431.5f. Empty TMap Num 0. 0.0f key miss.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateExtendedMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateExtendedMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 887 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 887) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructExtendedMapDelegateActor : AActor
{
	UPROPERTY()
	bool StructFloatValuePreserved = false;

	UPROPERTY()
	bool StructFloatInPreserved = false;

	UPROPERTY()
	bool StructFloatInoutPreserved = false;

	UPROPERTY()
	TMap<FDelegateExtendedMapKey, float> StructFloatInoutResultItems;

	// Build an extended map key from an id and tag.
	FDelegateExtendedMapKey MakeKey(int ID, FName Tag)
	{
		FDelegateExtendedMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Count a struct-to-float map by value and record Find 302.5f.
	UFUNCTION()
	int HandleStructFloatValue(TMap<FDelegateExtendedMapKey, float> Items)
	{
		float Found = 0.0f;
		StructFloatValuePreserved =
			Items.Find(MakeKey(301, n"StructFloatValueB"), Found)
			&& Found == 302.5f;
		return Items.Num();
	}

	// Count a const struct-to-float map as &in and record Find 312.5f.
	UFUNCTION()
	int HandleStructFloatIn(const TMap<FDelegateExtendedMapKey, float>&in Items)
	{
		float Found = 0.0f;
		StructFloatInPreserved =
			Items.Find(MakeKey(311, n"StructFloatInB"), Found)
			&& Found == 312.5f;
		return Items.Num() + 30;
	}

	// Fill an &out struct-to-float map with two keys.
	UFUNCTION()
	void HandleStructFloatOut(TMap<FDelegateExtendedMapKey, float>&out Items)
	{
		Items.Add(MakeKey(320, n"StructFloatOutA"), 321.5f);
		Items.Add(MakeKey(321, n"StructFloatOutB"), 322.5f);
	}

	// Mutate an &inout struct-to-float map, adding 100 to key 330.
	UFUNCTION()
	int HandleStructFloatInout(TMap<FDelegateExtendedMapKey, float>&inout Items)
	{
		FDelegateExtendedMapKey Existing = MakeKey(330, n"StructFloatInoutA");
		float Found = 0.0f;
		if (Items.Find(Existing, Found))
		{
			Items.Add(Existing, Found + 100.0f);
		}
		Items.Add(MakeKey(331, n"StructFloatInoutB"), 332.5f);
		StructFloatInoutResultItems = Items;
		float Mutated = 0.0f;
		StructFloatInoutPreserved =
			Items.Find(Existing, Mutated)
			&& Mutated == 431.5f;
		return Items.Num() + int(Mutated);
	}

	// Return a struct-to-float map of two keys.
	UFUNCTION()
	TMap<FDelegateExtendedMapKey, float> HandleStructFloatReturn()
	{
		TMap<FDelegateExtendedMapKey, float> Items;
		Items.Add(MakeKey(340, n"StructFloatReturnA"), 341.5f);
		Items.Add(MakeKey(341, n"StructFloatReturnB"), 342.5f);
		return Items;
	}

	// Observe empty struct-to-float map Num.
	UFUNCTION()
	int EmptyFloatMapDefaultNum()
	{
		TMap<FDelegateExtendedMapKey, float> Items;
		return Items.Num();
	}

	// Observe MakeKey of ID 0 empty Tag.
	UFUNCTION()
	int MakeKeyZeroBoundary()
	{
		FDelegateExtendedMapKey Key = MakeKey(0, n"");
		return Key.ID;
	}

	// Observe Find of a zero key on an empty map.
	UFUNCTION()
	bool ZeroKeyMissingBoundary()
	{
		TMap<FDelegateExtendedMapKey, float> Items;
		FDelegateExtendedMapKey Zero;
		float Found = 0.0f;
		if (Items.Find(Zero, Found))
		{
			return false;
		}
		return Found == 0.0f;
	}
}
/** @end */

/**
 * @begin get-u-object-returns-target
 * @summary GetUObject is null when unbound and this when bound. RunGetUObjectTest returns 1. A second local stays unbound.
 * @topic Deferred
 */
// A parameterless void unicast.
delegate void FSimpleNotify();

UCLASS()
class ATestDelegateGetUObject : AActor
{
	UPROPERTY()
	FSimpleNotify OnNotify;

	// An empty named handler for BindUFunction.
	UFUNCTION()
	void HandleNotify()
	{
	}

	// Checks GetUObject unbound, then bound to this.
	UFUNCTION()
	int RunGetUObjectTest()
	{
		if (OnNotify.GetUObject() != nullptr)
		{
			return 10;
		}

		OnNotify.BindUFunction(this, n"HandleNotify");
		UObject Target = OnNotify.GetUObject();
		if (Target == nullptr)
		{
			return 20;
		}
		if (Target != this)
		{
			return 30;
		}

		return 1;
	}

	// Observe the GetUObject path.
	UFUNCTION()
	int GetUObjectPathReturnsOne()
	{
		return RunGetUObjectTest();
	}

	// Observe that GetUObject starts null.
	UFUNCTION()
	bool DefaultNull()
	{
		return OnNotify.GetUObject() == nullptr;
	}

	// Observe that binding this leaves Second unbound.
	UFUNCTION()
	bool TwoLocalsIndependent(ATestDelegateGetUObject Second)
	{
		if (Second is null)
		{
			throw("GetUObjectReturnsTarget setup: required Second is null");
		}
		int FirstResult = RunGetUObjectTest();
		if (FirstResult != 1)
		{
			return false;
		}
		return Second.OnNotify.GetUObject() == nullptr;
	}
}
/** @end */

/**
 * @begin is-bound-returns-false-when-unbound
 * @summary Unicast IsBound on an empty delegate. RunIsBoundTest returns 1 on the unbound path. A second local stays unbound.
 * @topic Deferred
 */
// A parameterless void unicast.
delegate void FSimpleNotify();

UCLASS()
class ATestDelegateIsBound : AActor
{
	UPROPERTY()
	FSimpleNotify OnNotify;

	// Returns 1 when OnNotify is unbound, otherwise 10.
	UFUNCTION()
	int RunIsBoundTest()
	{
		if (OnNotify.IsBound())
		{
			return 10;
		}
		return 1;
	}

	// Observe the unbound path.
	UFUNCTION()
	int UnboundReturnsOne()
	{
		return RunIsBoundTest();
	}

	// Observe that OnNotify starts unbound.
	UFUNCTION()
	bool DefaultUnbound()
	{
		return !OnNotify.IsBound();
	}

	// Observe that a second actor also takes the unbound path.
	UFUNCTION()
	bool TwoLocalsIndependent(ATestDelegateIsBound Second)
	{
		if (Second is null)
		{
			throw("IsBoundReturnsFalseWhenUnbound setup: required Second is null");
		}
		if (RunIsBoundTest() != 1)
		{
			return false;
		}
		return Second.RunIsBoundTest() == 1;
	}
}
/** @end */

/**
 * @begin map-float-to-struct-results
 * @summary Float-key map result storage. FloatStructValueResult defaults to 0, flags default false, and maps start empty. A 0.0f key misses.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	int FloatStructValueResult = 0;

	UPROPERTY()
	int FloatStructInResult = 0;

	UPROPERTY()
	int FloatStructInoutResult = 0;

	UPROPERTY()
	TMap<float, FDelegateKeyValueMapValue> FloatStructOutResult;

	UPROPERTY()
	TMap<float, FDelegateKeyValueMapValue> FloatStructInoutResultItems;

	UPROPERTY()
	TMap<float, FDelegateKeyValueMapValue> FloatStructReturnResult;

	UPROPERTY()
	bool FloatStructValuePreserved = false;

	UPROPERTY()
	bool FloatStructInPreserved = false;

	UPROPERTY()
	bool FloatStructOutPreserved = false;

	UPROPERTY()
	bool FloatStructInoutPreserved = false;

	UPROPERTY()
	bool FloatStructReturnPreserved = false;

	// Observe the default FloatStructValueResult.
	UFUNCTION()
	int FloatStructValueResultDefaultZero()
	{
		return FloatStructValueResult;
	}

	// Observe that an empty float-to-struct map has Num 0.
	UFUNCTION()
	int EmptyFloatMapDefaultNum()
	{
		TMap<float, FDelegateKeyValueMapValue> Items;
		return Items.Num();
	}

	// Observe that a 0.0f key is missing and Found.Score stays 0.
	UFUNCTION()
	bool ZeroFloatKeyMissingBoundary()
	{
		TMap<float, FDelegateKeyValueMapValue> Items;
		FDelegateKeyValueMapValue Found;
		if (Items.Find(0.0f, Found))
		{
			return false;
		}
		return Found.Score == 0;
	}
}
/** @end */

/**
 * @begin map-key-value-float-object-struct-begin-play
 * @summary BeginPlay float-struct and object-struct executes. FloatStructValueResult 2. FloatOutB Score 622. ObjectOutB Key.Value 722. Empty maps Num 0. 0.0f miss.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageStructDelegateMapKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

// Float-to-struct map by-value unicast.
delegate int FFloatStructMapValueSignal(TMap<float, FDelegateKeyValueMapValue> Items);

// Float-to-struct map const-&in unicast.
delegate int FFloatStructMapInSignal(const TMap<float, FDelegateKeyValueMapValue>&in Items);

// Float-to-struct map &out unicast.
delegate void FFloatStructMapOutSignal(TMap<float, FDelegateKeyValueMapValue>&out Items);

// Float-to-struct map &inout unicast.
delegate int FFloatStructMapInoutSignal(TMap<float, FDelegateKeyValueMapValue>&inout Items);

// Float-to-struct map return unicast.
delegate TMap<float, FDelegateKeyValueMapValue> FFloatStructMapReturnSignal();

// Object-to-struct map by-value unicast.
delegate int FObjectStructMapValueSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> Items);

// Object-to-struct map const-&in unicast.
delegate int FObjectStructMapInSignal(const TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&in Items);

// Object-to-struct map &out unicast.
delegate void FObjectStructMapOutSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&out Items);

// Object-to-struct map &inout unicast.
delegate int FObjectStructMapInoutSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&inout Items);

// Object-to-struct map return unicast.
delegate TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> FObjectStructMapReturnSignal();

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	FFloatStructMapValueSignal FloatStructValueSignal;

	UPROPERTY()
	FFloatStructMapInSignal FloatStructInSignal;

	UPROPERTY()
	FFloatStructMapOutSignal FloatStructOutSignal;

	UPROPERTY()
	FFloatStructMapInoutSignal FloatStructInoutSignal;

	UPROPERTY()
	FFloatStructMapReturnSignal FloatStructReturnSignal;

	UPROPERTY()
	FObjectStructMapValueSignal ObjectStructValueSignal;

	UPROPERTY()
	FObjectStructMapInSignal ObjectStructInSignal;

	UPROPERTY()
	FObjectStructMapOutSignal ObjectStructOutSignal;

	UPROPERTY()
	FObjectStructMapInoutSignal ObjectStructInoutSignal;

	UPROPERTY()
	FObjectStructMapReturnSignal ObjectStructReturnSignal;

	UPROPERTY()
	int FloatStructValueResult = 0;

	UPROPERTY()
	int FloatStructInResult = 0;

	UPROPERTY()
	int FloatStructInoutResult = 0;

	UPROPERTY()
	TMap<float, FDelegateKeyValueMapValue> FloatStructOutResult;

	UPROPERTY()
	TMap<float, FDelegateKeyValueMapValue> FloatStructInoutResultItems;

	UPROPERTY()
	TMap<float, FDelegateKeyValueMapValue> FloatStructReturnResult;

	UPROPERTY()
	bool FloatStructValuePreserved = false;

	UPROPERTY()
	bool FloatStructInPreserved = false;

	UPROPERTY()
	bool FloatStructOutPreserved = false;

	UPROPERTY()
	bool FloatStructInoutPreserved = false;

	UPROPERTY()
	bool FloatStructReturnPreserved = false;

	UPROPERTY()
	int ObjectStructValueResult = 0;

	UPROPERTY()
	int ObjectStructInResult = 0;

	UPROPERTY()
	int ObjectStructInoutResult = 0;

	UPROPERTY()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructOutResult;

	UPROPERTY()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructInoutResultItems;

	UPROPERTY()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructReturnResult;

	UPROPERTY()
	bool ObjectStructValuePreserved = false;

	UPROPERTY()
	bool ObjectStructInPreserved = false;

	UPROPERTY()
	bool ObjectStructOutPreserved = false;

	UPROPERTY()
	bool ObjectStructInoutPreserved = false;

	UPROPERTY()
	bool ObjectStructReturnPreserved = false;

	// Build a map value from a score and label.
	FDelegateKeyValueMapValue MakeValue(int Score, FString Label)
	{
		FDelegateKeyValueMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Build a UObject map key with Value.
	UCoverageStructDelegateMapKeyObject MakeKeyObject(int Value)
	{
		UCoverageStructDelegateMapKeyObject Object = Cast<UCoverageStructDelegateMapKeyObject>(NewObject(this, UCoverageStructDelegateMapKeyObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Count a float-to-struct map by value and record Find 602.5 Score 602.
	UFUNCTION()
	int HandleFloatStructValue(TMap<float, FDelegateKeyValueMapValue> Items)
	{
		FDelegateKeyValueMapValue Found;
		FloatStructValuePreserved = Items.Find(602.5f, Found) && Found.Score == 602 && Found.Label == "FloatValueB";
		return Items.Num();
	}

	// Count a const float-to-struct map as &in and record Find 612.5 Score 612.
	UFUNCTION()
	int HandleFloatStructIn(const TMap<float, FDelegateKeyValueMapValue>&in Items)
	{
		FDelegateKeyValueMapValue Found;
		FloatStructInPreserved = Items.Find(612.5f, Found) && Found.Score == 612 && Found.Label == "FloatInB";
		return Items.Num() + 30;
	}

	// Fill an &out float-to-struct map with two keys.
	UFUNCTION()
	void HandleFloatStructOut(TMap<float, FDelegateKeyValueMapValue>&out Items)
	{
		Items.Add(621.5f, MakeValue(621, "FloatOutA"));
		Items.Add(622.5f, MakeValue(622, "FloatOutB"));
	}

	// Mutate an &inout float-to-struct map, rewriting 631.5 to Score 731.
	UFUNCTION()
	int HandleFloatStructInout(TMap<float, FDelegateKeyValueMapValue>&inout Items)
	{
		FDelegateKeyValueMapValue Found;
		if (Items.Find(631.5f, Found))
		{
			Found.Score += 100;
			Found.Label = "FloatInoutMutated";
			Items.Add(631.5f, Found);
		}
		Items.Add(632.5f, MakeValue(632, "FloatInoutAdded"));
		FloatStructInoutResultItems = Items;
		FDelegateKeyValueMapValue Mutated;
		FloatStructInoutPreserved = Items.Find(631.5f, Mutated) && Mutated.Score == 731 && Mutated.Label == "FloatInoutMutated";
		return Items.Num() + Mutated.Score;
	}

	// Return a float-to-struct map of two keys.
	UFUNCTION()
	TMap<float, FDelegateKeyValueMapValue> HandleFloatStructReturn()
	{
		TMap<float, FDelegateKeyValueMapValue> Items;
		Items.Add(641.5f, MakeValue(641, "FloatReturnA"));
		Items.Add(642.5f, MakeValue(642, "FloatReturnB"));
		return Items;
	}

	// Count an object-to-struct map by value and record key Value 702 Score 702.
	UFUNCTION()
	int HandleObjectStructValue(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> Items)
	{
		ObjectStructValuePreserved = false;
		for (auto Element : Items)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 702 && Value.Score == 702 && Value.Label == "ObjectValueB")
			{
				ObjectStructValuePreserved = true;
			}
		}
		return Items.Num();
	}

	// Count a const object-to-struct map as &in and record key Value 712 Score 712.
	UFUNCTION()
	int HandleObjectStructIn(const TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&in Items)
	{
		ObjectStructInPreserved = false;
		for (auto Element : Items)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 712 && Value.Score == 712 && Value.Label == "ObjectInB")
			{
				ObjectStructInPreserved = true;
			}
		}
		return Items.Num() + 90;
	}

	// Fill an &out object-to-struct map with two keys.
	UFUNCTION()
	void HandleObjectStructOut(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&out Items)
	{
		Items.Add(MakeKeyObject(721), MakeValue(721, "ObjectOutA"));
		Items.Add(MakeKeyObject(722), MakeValue(722, "ObjectOutB"));
	}

	// Mutate an &inout object-to-struct map, rewriting key 731 to Score 831.
	UFUNCTION()
	int HandleObjectStructInout(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&inout Items)
	{
		for (auto Element : Items)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 731)
			{
				Value.Score += 100;
				Value.Label = "ObjectInoutMutated";
				Element.SetValue(Value);
			}
		}
		Items.Add(MakeKeyObject(732), MakeValue(732, "ObjectInoutAdded"));
		ObjectStructInoutResultItems = Items;
		ObjectStructInoutPreserved = false;
		for (auto Element : ObjectStructInoutResultItems)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 731 && Value.Score == 831 && Value.Label == "ObjectInoutMutated")
			{
				ObjectStructInoutPreserved = true;
			}
		}
		return Items.Num() + 100;
	}

	// Return an object-to-struct map of two keys.
	UFUNCTION()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> HandleObjectStructReturn()
	{
		TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> Items;
		Items.Add(MakeKeyObject(741), MakeValue(741, "ObjectReturnA"));
		Items.Add(MakeKeyObject(742), MakeValue(742, "ObjectReturnB"));
		return Items;
	}

	// WorldStory: BeginPlay binds and executes float-struct and object-struct delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FloatStructValueSignal.BindUFunction(this, n"HandleFloatStructValue");
		FloatStructInSignal.BindUFunction(this, n"HandleFloatStructIn");
		FloatStructOutSignal.BindUFunction(this, n"HandleFloatStructOut");
		FloatStructInoutSignal.BindUFunction(this, n"HandleFloatStructInout");
		FloatStructReturnSignal.BindUFunction(this, n"HandleFloatStructReturn");

		TMap<float, FDelegateKeyValueMapValue> FloatStructValueItems;
		FloatStructValueItems.Add(601.5f, MakeValue(601, "FloatValueA"));
		FloatStructValueItems.Add(602.5f, MakeValue(602, "FloatValueB"));
		FloatStructValueResult = FloatStructValueSignal.Execute(FloatStructValueItems);

		TMap<float, FDelegateKeyValueMapValue> FloatStructInItems;
		FloatStructInItems.Add(611.5f, MakeValue(611, "FloatInA"));
		FloatStructInItems.Add(612.5f, MakeValue(612, "FloatInB"));
		FloatStructInResult = FloatStructInSignal.Execute(FloatStructInItems);

		FloatStructOutSignal.Execute(FloatStructOutResult);
		FDelegateKeyValueMapValue FloatStructOutFound;
		FloatStructOutPreserved =
			FloatStructOutResult.Find(622.5f, FloatStructOutFound)
			&& FloatStructOutFound.Score == 622
			&& FloatStructOutFound.Label == "FloatOutB";

		FloatStructInoutResultItems.Add(631.5f, MakeValue(631, "FloatInoutA"));
		FloatStructInoutResult = FloatStructInoutSignal.Execute(FloatStructInoutResultItems);

		FloatStructReturnResult = FloatStructReturnSignal.Execute();
		FDelegateKeyValueMapValue FloatStructReturnFound;
		FloatStructReturnPreserved =
			FloatStructReturnResult.Find(642.5f, FloatStructReturnFound)
			&& FloatStructReturnFound.Score == 642
			&& FloatStructReturnFound.Label == "FloatReturnB";

		ObjectStructValueSignal.BindUFunction(this, n"HandleObjectStructValue");
		ObjectStructInSignal.BindUFunction(this, n"HandleObjectStructIn");
		ObjectStructOutSignal.BindUFunction(this, n"HandleObjectStructOut");
		ObjectStructInoutSignal.BindUFunction(this, n"HandleObjectStructInout");
		ObjectStructReturnSignal.BindUFunction(this, n"HandleObjectStructReturn");

		TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructValueItems;
		ObjectStructValueItems.Add(MakeKeyObject(701), MakeValue(701, "ObjectValueA"));
		ObjectStructValueItems.Add(MakeKeyObject(702), MakeValue(702, "ObjectValueB"));
		ObjectStructValueResult = ObjectStructValueSignal.Execute(ObjectStructValueItems);

		TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructInItems;
		ObjectStructInItems.Add(MakeKeyObject(711), MakeValue(711, "ObjectInA"));
		ObjectStructInItems.Add(MakeKeyObject(712), MakeValue(712, "ObjectInB"));
		ObjectStructInResult = ObjectStructInSignal.Execute(ObjectStructInItems);

		ObjectStructOutSignal.Execute(ObjectStructOutResult);
		ObjectStructOutPreserved = false;
		for (auto Element : ObjectStructOutResult)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr
				&& Key.Value == 722
				&& Value.Score == 722
				&& Value.Label == "ObjectOutB")
			{
				ObjectStructOutPreserved = true;
			}
		}

		ObjectStructInoutResultItems.Add(MakeKeyObject(731), MakeValue(731, "ObjectInoutA"));
		ObjectStructInoutResult = ObjectStructInoutSignal.Execute(ObjectStructInoutResultItems);

		ObjectStructReturnResult = ObjectStructReturnSignal.Execute();
		ObjectStructReturnPreserved = false;
		for (auto Element : ObjectStructReturnResult)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr
				&& Key.Value == 742
				&& Value.Score == 742
				&& Value.Label == "ObjectReturnB")
			{
				ObjectStructReturnPreserved = true;
			}
		}
	}

	// Observe the default FloatStructValueResult.
	UFUNCTION()
	int FloatStructValueResultDefaultZero()
	{
		return FloatStructValueResult;
	}

	// Observe empty float-to-struct map Num.
	UFUNCTION()
	int EmptyFloatMapDefaultNum()
	{
		TMap<float, FDelegateKeyValueMapValue> Items;
		return Items.Num();
	}

	// Observe a null object key.
	UFUNCTION()
	bool KeyObjectNullBoundary()
	{
		UCoverageStructDelegateMapKeyObject Key = nullptr;
		return Key == nullptr;
	}
}
/** @end */

/**
 * @begin map-key-value-float-struct-and-object-struct-handlers
 * @summary Float-struct and object-struct handlers. HandleFloatStructValue preserves 602.5f Score 602. HandleObjectStructValue Key.Value 702. Empty maps Num 0. 0.0f miss. Null key skip.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructDelegateMapKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	bool FloatStructValuePreserved = false;

	UPROPERTY()
	bool FloatStructInPreserved = false;

	UPROPERTY()
	bool FloatStructInoutPreserved = false;

	UPROPERTY()
	TMap<float, FDelegateKeyValueMapValue> FloatStructInoutResultItems;

	UPROPERTY()
	bool ObjectStructValuePreserved = false;

	UPROPERTY()
	bool ObjectStructInPreserved = false;

	UPROPERTY()
	bool ObjectStructInoutPreserved = false;

	UPROPERTY()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructInoutResultItems;

	// Build a map value from a score and label.
	FDelegateKeyValueMapValue MakeValue(int Score, FString Label)
	{
		FDelegateKeyValueMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Build a UObject map key with Value.
	UCoverageStructDelegateMapKeyObject MakeKeyObject(int Value)
	{
		UCoverageStructDelegateMapKeyObject Object = Cast<UCoverageStructDelegateMapKeyObject>(NewObject(this, UCoverageStructDelegateMapKeyObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Count a float-to-struct map by value and record Find 602.5 Score 602.
	UFUNCTION()
	int HandleFloatStructValue(TMap<float, FDelegateKeyValueMapValue> Items)
	{
		FDelegateKeyValueMapValue Found;
		FloatStructValuePreserved =
			Items.Find(602.5f, Found)
			&& Found.Score == 602
			&& Found.Label == "FloatValueB";
		return Items.Num();
	}

	// Count a const float-to-struct map as &in and record Find 612.5 Score 612.
	UFUNCTION()
	int HandleFloatStructIn(const TMap<float, FDelegateKeyValueMapValue>&in Items)
	{
		FDelegateKeyValueMapValue Found;
		FloatStructInPreserved =
			Items.Find(612.5f, Found)
			&& Found.Score == 612
			&& Found.Label == "FloatInB";
		return Items.Num() + 30;
	}

	// Fill an &out float-to-struct map with two keys.
	UFUNCTION()
	void HandleFloatStructOut(TMap<float, FDelegateKeyValueMapValue>&out Items)
	{
		Items.Add(621.5f, MakeValue(621, "FloatOutA"));
		Items.Add(622.5f, MakeValue(622, "FloatOutB"));
	}

	// Mutate an &inout float-to-struct map, rewriting 631.5 to Score 731.
	UFUNCTION()
	int HandleFloatStructInout(TMap<float, FDelegateKeyValueMapValue>&inout Items)
	{
		FDelegateKeyValueMapValue Found;
		if (Items.Find(631.5f, Found))
		{
			Found.Score += 100;
			Found.Label = "FloatInoutMutated";
			Items.Add(631.5f, Found);
		}
		Items.Add(632.5f, MakeValue(632, "FloatInoutAdded"));
		FloatStructInoutResultItems = Items;
		FDelegateKeyValueMapValue Mutated;
		FloatStructInoutPreserved =
			Items.Find(631.5f, Mutated)
			&& Mutated.Score == 731
			&& Mutated.Label == "FloatInoutMutated";
		return Items.Num() + Mutated.Score;
	}

	// Return a float-to-struct map of two keys.
	UFUNCTION()
	TMap<float, FDelegateKeyValueMapValue> HandleFloatStructReturn()
	{
		TMap<float, FDelegateKeyValueMapValue> Items;
		Items.Add(641.5f, MakeValue(641, "FloatReturnA"));
		Items.Add(642.5f, MakeValue(642, "FloatReturnB"));
		return Items;
	}

	// Count an object-to-struct map by value and record key Value 702 Score 702.
	UFUNCTION()
	int HandleObjectStructValue(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> Items)
	{
		ObjectStructValuePreserved = false;
		for (auto Element : Items)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr
				&& Key.Value == 702
				&& Value.Score == 702
				&& Value.Label == "ObjectValueB")
			{
				ObjectStructValuePreserved = true;
			}
		}
		return Items.Num();
	}

	// Count a const object-to-struct map as &in and record key Value 712 Score 712.
	UFUNCTION()
	int HandleObjectStructIn(const TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&in Items)
	{
		ObjectStructInPreserved = false;
		for (auto Element : Items)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr
				&& Key.Value == 712
				&& Value.Score == 712
				&& Value.Label == "ObjectInB")
			{
				ObjectStructInPreserved = true;
			}
		}
		return Items.Num() + 90;
	}

	// Fill an &out object-to-struct map with two keys.
	UFUNCTION()
	void HandleObjectStructOut(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&out Items)
	{
		Items.Add(MakeKeyObject(721), MakeValue(721, "ObjectOutA"));
		Items.Add(MakeKeyObject(722), MakeValue(722, "ObjectOutB"));
	}

	// Mutate an &inout object-to-struct map, rewriting key 731 to Score 831.
	UFUNCTION()
	int HandleObjectStructInout(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&inout Items)
	{
		for (auto Element : Items)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 731)
			{
				Value.Score += 100;
				Value.Label = "ObjectInoutMutated";
				Element.SetValue(Value);
			}
		}
		Items.Add(MakeKeyObject(732), MakeValue(732, "ObjectInoutAdded"));
		ObjectStructInoutResultItems = Items;
		ObjectStructInoutPreserved = false;
		for (auto Element : ObjectStructInoutResultItems)
		{
			UCoverageStructDelegateMapKeyObject Key = Element.GetKey();
			FDelegateKeyValueMapValue Value = Element.GetValue();
			if (Key != nullptr
				&& Key.Value == 731
				&& Value.Score == 831
				&& Value.Label == "ObjectInoutMutated")
			{
				ObjectStructInoutPreserved = true;
			}
		}
		return Items.Num() + 100;
	}

	// Return an object-to-struct map of two keys.
	UFUNCTION()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> HandleObjectStructReturn()
	{
		TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> Items;
		Items.Add(MakeKeyObject(741), MakeValue(741, "ObjectReturnA"));
		Items.Add(MakeKeyObject(742), MakeValue(742, "ObjectReturnB"));
		return Items;
	}

	// Observe empty float-to-struct map Num.
	UFUNCTION()
	int EmptyFloatMapDefaultNum()
	{
		TMap<float, FDelegateKeyValueMapValue> Items;
		return Items.Num();
	}

	// Observe Find of 0.0f on an empty map.
	UFUNCTION()
	bool ZeroFloatKeyMissingBoundary()
	{
		TMap<float, FDelegateKeyValueMapValue> Items;
		FDelegateKeyValueMapValue Found;
		if (Items.Find(0.0f, Found))
		{
			return false;
		}
		return Found.Score == 0;
	}

	// Observe a null object key.
	UFUNCTION()
	bool KeyObjectNullBoundary()
	{
		UCoverageStructDelegateMapKeyObject Key = nullptr;
		return Key == nullptr;
	}
}
/** @end */

/**
 * @begin map-key-value-make-helpers
 * @summary MakeKey, MakeValue, MakeKeyObject, and MakeObject helpers. MakeKey(0) has ID 0; MakeObject(0) has Value 0. A nullptr object is the null boundary.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructDelegateMapKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class UCoverageStructDelegateMapValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Equality of ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// A stable mix of ID and Tag.
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	// Builds a map key from ID and Tag.
	FDelegateKeyValueMapKey MakeKey(int ID, FName Tag)
	{
		FDelegateKeyValueMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Builds a map value from Score and Label.
	FDelegateKeyValueMapValue MakeValue(int Score, FString Label)
	{
		FDelegateKeyValueMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Builds a key object with Value.
	UCoverageStructDelegateMapKeyObject MakeKeyObject(int Value)
	{
		UCoverageStructDelegateMapKeyObject Object = Cast<UCoverageStructDelegateMapKeyObject>(NewObject(this, UCoverageStructDelegateMapKeyObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Builds a value object with Value.
	UCoverageStructDelegateMapValueObject MakeObject(int Value)
	{
		UCoverageStructDelegateMapValueObject Object = Cast<UCoverageStructDelegateMapValueObject>(NewObject(this, UCoverageStructDelegateMapValueObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Observe MakeKey(0, n"").
	UFUNCTION()
	int MakeKeyZeroBoundary()
	{
		FDelegateKeyValueMapKey Key = MakeKey(0, n"");
		return Key.ID;
	}

	// Observe MakeValue(0, "").
	UFUNCTION()
	int MakeValueZeroBoundary()
	{
		FDelegateKeyValueMapValue Value = MakeValue(0, "");
		return Value.Score + Value.Label.Len();
	}

	// Observe that a value object handle can be null.
	UFUNCTION()
	bool MakeObjectNullBoundary()
	{
		UCoverageStructDelegateMapValueObject Object = nullptr;
		return Object == nullptr;
	}

	// Observe that clearing a copy leaves the original key ID.
	UFUNCTION()
	bool KeyCopyIndependence()
	{
		FDelegateKeyValueMapKey Original;
		Original.ID = 301;
		Original.Tag = n"StructStringValueB";
		FDelegateKeyValueMapKey Copy = Original;
		Copy.ID = 0;
		if (Original.ID != 301)
		{
			return false;
		}
		return Copy.ID == 0;
	}
}
/** @end */

/**
 * @begin map-key-value-name-string-float-object-struct-delegate-types
 * @summary Name/string/float/object/struct map-delegate types. Default NameStructValueSignal unbound. Empty TMap Num 0.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructDelegateMapKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class UCoverageStructDelegateMapValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 929 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

// Name-to-struct map by-value unicast.
delegate int FNameStructMapValueSignal(TMap<FName, FDelegateKeyValueMapValue> Items);

// Name-to-struct map const-&in unicast.
delegate int FNameStructMapInSignal(const TMap<FName, FDelegateKeyValueMapValue>&in Items);

// Name-to-struct map &out unicast.
delegate void FNameStructMapOutSignal(TMap<FName, FDelegateKeyValueMapValue>&out Items);

// Name-to-struct map &inout unicast.
delegate int FNameStructMapInoutSignal(TMap<FName, FDelegateKeyValueMapValue>&inout Items);

// Name-to-struct map return unicast.
delegate TMap<FName, FDelegateKeyValueMapValue> FNameStructMapReturnSignal();

// String-to-struct map by-value unicast.
delegate int FStringStructMapValueSignal(TMap<FString, FDelegateKeyValueMapValue> Items);

// String-to-struct map const-&in unicast.
delegate int FStringStructMapInSignal(const TMap<FString, FDelegateKeyValueMapValue>&in Items);

// String-to-struct map &out unicast.
delegate void FStringStructMapOutSignal(TMap<FString, FDelegateKeyValueMapValue>&out Items);

// String-to-struct map &inout unicast.
delegate int FStringStructMapInoutSignal(TMap<FString, FDelegateKeyValueMapValue>&inout Items);

// String-to-struct map return unicast.
delegate TMap<FString, FDelegateKeyValueMapValue> FStringStructMapReturnSignal();

// Float-to-struct map by-value unicast.
delegate int FFloatStructMapValueSignal(TMap<float, FDelegateKeyValueMapValue> Items);

// Float-to-struct map const-&in unicast.
delegate int FFloatStructMapInSignal(const TMap<float, FDelegateKeyValueMapValue>&in Items);

// Float-to-struct map &out unicast.
delegate void FFloatStructMapOutSignal(TMap<float, FDelegateKeyValueMapValue>&out Items);

// Float-to-struct map &inout unicast.
delegate int FFloatStructMapInoutSignal(TMap<float, FDelegateKeyValueMapValue>&inout Items);

// Float-to-struct map return unicast.
delegate TMap<float, FDelegateKeyValueMapValue> FFloatStructMapReturnSignal();

// Object-to-struct map by-value unicast.
delegate int FObjectStructMapValueSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> Items);

// Object-to-struct map const-&in unicast.
delegate int FObjectStructMapInSignal(const TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&in Items);

// Object-to-struct map &out unicast.
delegate void FObjectStructMapOutSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&out Items);

// Object-to-struct map &inout unicast.
delegate int FObjectStructMapInoutSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&inout Items);

// Object-to-struct map return unicast.
delegate TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> FObjectStructMapReturnSignal();

// Struct-to-string map by-value unicast.
delegate int FStructStringMapValueSignal(TMap<FDelegateKeyValueMapKey, FString> Items);

// Struct-to-string map const-&in unicast.
delegate int FStructStringMapInSignal(const TMap<FDelegateKeyValueMapKey, FString>&in Items);

// Struct-to-string map &out unicast.
delegate void FStructStringMapOutSignal(TMap<FDelegateKeyValueMapKey, FString>&out Items);

// Struct-to-string map &inout unicast.
delegate int FStructStringMapInoutSignal(TMap<FDelegateKeyValueMapKey, FString>&inout Items);

// Struct-to-string map return unicast.
delegate TMap<FDelegateKeyValueMapKey, FString> FStructStringMapReturnSignal();

// Struct-to-name map by-value unicast.
delegate int FStructNameMapValueSignal(TMap<FDelegateKeyValueMapKey, FName> Items);

// Struct-to-name map const-&in unicast.
delegate int FStructNameMapInSignal(const TMap<FDelegateKeyValueMapKey, FName>&in Items);

// Struct-to-name map &out unicast.
delegate void FStructNameMapOutSignal(TMap<FDelegateKeyValueMapKey, FName>&out Items);

// Struct-to-name map &inout unicast.
delegate int FStructNameMapInoutSignal(TMap<FDelegateKeyValueMapKey, FName>&inout Items);

// Struct-to-name map return unicast.
delegate TMap<FDelegateKeyValueMapKey, FName> FStructNameMapReturnSignal();

// Struct-to-object map by-value unicast.
delegate int FStructObjectMapValueSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> Items);

// Struct-to-object map const-&in unicast.
delegate int FStructObjectMapInSignal(const TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&in Items);

// Struct-to-object map &out unicast.
delegate void FStructObjectMapOutSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&out Items);

// Struct-to-object map &inout unicast.
delegate int FStructObjectMapInoutSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&inout Items);

// Struct-to-object map return unicast.
delegate TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> FStructObjectMapReturnSignal();

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	FNameStructMapValueSignal NameStructValueSignal;

	UPROPERTY()
	FNameStructMapInSignal NameStructInSignal;

	UPROPERTY()
	FNameStructMapOutSignal NameStructOutSignal;

	UPROPERTY()
	FNameStructMapInoutSignal NameStructInoutSignal;

	UPROPERTY()
	FNameStructMapReturnSignal NameStructReturnSignal;

	UPROPERTY()
	FStringStructMapValueSignal StringStructValueSignal;

	UPROPERTY()
	FStringStructMapInSignal StringStructInSignal;

	UPROPERTY()
	FStringStructMapOutSignal StringStructOutSignal;

	UPROPERTY()
	FStringStructMapInoutSignal StringStructInoutSignal;

	UPROPERTY()
	FStringStructMapReturnSignal StringStructReturnSignal;

	// Observe empty name-to-struct map Num.
	UFUNCTION()
	int EmptyNameMapDefaultNum()
	{
		TMap<FName, FDelegateKeyValueMapValue> Items;
		return Items.Num();
	}

	// Observe that NameStructValueSignal starts unbound.
	UFUNCTION()
	bool NameSignalDefaultUnbound()
	{
		return !NameStructValueSignal.IsBound();
	}

	// Observe a default map value Score.
	UFUNCTION()
	int ValueDefaultZero()
	{
		FDelegateKeyValueMapValue Value;
		return Value.Score;
	}
}
/** @end */

/**
 * @begin map-key-value-name-struct-and-string-struct-handlers
 * @summary Name-struct and string-struct handlers. HandleNameStructValue preserves Score 102. Inout mutates 131 to 231. Empty TMap Num 0. Missing name Find false.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	bool NameStructValuePreserved = false;

	UPROPERTY()
	bool NameStructInPreserved = false;

	UPROPERTY()
	bool NameStructInoutPreserved = false;

	UPROPERTY()
	TMap<FName, FDelegateKeyValueMapValue> NameStructInoutResultItems;

	UPROPERTY()
	bool StringStructValuePreserved = false;

	UPROPERTY()
	bool StringStructInPreserved = false;

	UPROPERTY()
	bool StringStructInoutPreserved = false;

	UPROPERTY()
	TMap<FString, FDelegateKeyValueMapValue> StringStructInoutResultItems;

	// Build a map value from a score and label.
	FDelegateKeyValueMapValue MakeValue(int Score, FString Label)
	{
		FDelegateKeyValueMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Count a name-to-struct map by value and record Find NameValueB Score 102.
	UFUNCTION()
	int HandleNameStructValue(TMap<FName, FDelegateKeyValueMapValue> Items)
	{
		FDelegateKeyValueMapValue Found;
		NameStructValuePreserved =
			Items.Find(n"NameValueB", Found)
			&& Found.Score == 102
			&& Found.Label == "NameValueB";
		return Items.Num();
	}

	// Count a const name-to-struct map as &in and record Find NameInB Score 112.
	UFUNCTION()
	int HandleNameStructIn(const TMap<FName, FDelegateKeyValueMapValue>&in Items)
	{
		FDelegateKeyValueMapValue Found;
		NameStructInPreserved =
			Items.Find(n"NameInB", Found)
			&& Found.Score == 112
			&& Found.Label == "NameInB";
		return Items.Num() + 10;
	}

	// Fill an &out name-to-struct map with two names.
	UFUNCTION()
	void HandleNameStructOut(TMap<FName, FDelegateKeyValueMapValue>&out Items)
	{
		Items.Add(n"NameOutA", MakeValue(121, "NameOutA"));
		Items.Add(n"NameOutB", MakeValue(122, "NameOutB"));
	}

	// Mutate an &inout name-to-struct map, rewriting NameInoutA to Score 231.
	UFUNCTION()
	int HandleNameStructInout(TMap<FName, FDelegateKeyValueMapValue>&inout Items)
	{
		FDelegateKeyValueMapValue Found;
		if (Items.Find(n"NameInoutA", Found))
		{
			Found.Score += 100;
			Found.Label = "NameInoutMutated";
			Items.Add(n"NameInoutA", Found);
		}
		Items.Add(n"NameInoutB", MakeValue(132, "NameInoutAdded"));
		NameStructInoutResultItems = Items;
		FDelegateKeyValueMapValue Mutated;
		NameStructInoutPreserved =
			Items.Find(n"NameInoutA", Mutated)
			&& Mutated.Score == 231
			&& Mutated.Label == "NameInoutMutated";
		return Items.Num() + Mutated.Score;
	}

	// Return a name-to-struct map of two names.
	UFUNCTION()
	TMap<FName, FDelegateKeyValueMapValue> HandleNameStructReturn()
	{
		TMap<FName, FDelegateKeyValueMapValue> Items;
		Items.Add(n"NameReturnA", MakeValue(141, "NameReturnA"));
		Items.Add(n"NameReturnB", MakeValue(142, "NameReturnB"));
		return Items;
	}

	// Count a string-to-struct map by value and record Find StringValueB Score 202.
	UFUNCTION()
	int HandleStringStructValue(TMap<FString, FDelegateKeyValueMapValue> Items)
	{
		FDelegateKeyValueMapValue Found;
		StringStructValuePreserved =
			Items.Find("StringValueB", Found)
			&& Found.Score == 202
			&& Found.Label == "StringValueB";
		return Items.Num();
	}

	// Count a const string-to-struct map as &in and record Find StringInB Score 212.
	UFUNCTION()
	int HandleStringStructIn(const TMap<FString, FDelegateKeyValueMapValue>&in Items)
	{
		FDelegateKeyValueMapValue Found;
		StringStructInPreserved =
			Items.Find("StringInB", Found)
			&& Found.Score == 212
			&& Found.Label == "StringInB";
		return Items.Num() + 20;
	}

	// Fill an &out string-to-struct map with two strings.
	UFUNCTION()
	void HandleStringStructOut(TMap<FString, FDelegateKeyValueMapValue>&out Items)
	{
		Items.Add("StringOutA", MakeValue(221, "StringOutA"));
		Items.Add("StringOutB", MakeValue(222, "StringOutB"));
	}

	// Mutate an &inout string-to-struct map, rewriting StringInoutA to Score 331.
	UFUNCTION()
	int HandleStringStructInout(TMap<FString, FDelegateKeyValueMapValue>&inout Items)
	{
		FDelegateKeyValueMapValue Found;
		if (Items.Find("StringInoutA", Found))
		{
			Found.Score += 100;
			Found.Label = "StringInoutMutated";
			Items.Add("StringInoutA", Found);
		}
		Items.Add("StringInoutB", MakeValue(232, "StringInoutAdded"));
		StringStructInoutResultItems = Items;
		FDelegateKeyValueMapValue Mutated;
		StringStructInoutPreserved =
			Items.Find("StringInoutA", Mutated)
			&& Mutated.Score == 331
			&& Mutated.Label == "StringInoutMutated";
		return Items.Num() + Mutated.Score;
	}

	// Return a string-to-struct map of two strings.
	UFUNCTION()
	TMap<FString, FDelegateKeyValueMapValue> HandleStringStructReturn()
	{
		TMap<FString, FDelegateKeyValueMapValue> Items;
		Items.Add("StringReturnA", MakeValue(241, "StringReturnA"));
		Items.Add("StringReturnB", MakeValue(242, "StringReturnB"));
		return Items;
	}

	// Observe empty name-to-struct map Num.
	UFUNCTION()
	int EmptyNameMapDefaultNum()
	{
		TMap<FName, FDelegateKeyValueMapValue> Items;
		return Items.Num();
	}

	// Observe MakeValue of Score 0 empty Label.
	UFUNCTION()
	int MakeValueZeroBoundary()
	{
		FDelegateKeyValueMapValue Value = MakeValue(0, "");
		return Value.Score;
	}

	// Observe Find of a missing name.
	UFUNCTION()
	bool MissingNameFindBoundary()
	{
		TMap<FName, FDelegateKeyValueMapValue> Items;
		FDelegateKeyValueMapValue Found;
		if (Items.Find(n"NameValueB", Found))
		{
			return false;
		}
		return Found.Score == 0;
	}
}
/** @end */

/**
 * @begin map-key-value-object-string-name-object-value-storage
 * @summary Object/string/name/object-value map storage. ObjectStructValueResult 0, flags false, empty maps. Empty TMap Num 0. Null object boundary.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructDelegateMapKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class UCoverageStructDelegateMapValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 929 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	int ObjectStructValueResult = 0;

	UPROPERTY()
	int ObjectStructInResult = 0;

	UPROPERTY()
	int ObjectStructInoutResult = 0;

	UPROPERTY()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructOutResult;

	UPROPERTY()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructInoutResultItems;

	UPROPERTY()
	TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> ObjectStructReturnResult;

	UPROPERTY()
	bool ObjectStructValuePreserved = false;

	UPROPERTY()
	bool ObjectStructInPreserved = false;

	UPROPERTY()
	bool ObjectStructOutPreserved = false;

	UPROPERTY()
	bool ObjectStructInoutPreserved = false;

	UPROPERTY()
	bool ObjectStructReturnPreserved = false;

	UPROPERTY()
	int StructStringValueResult = 0;

	UPROPERTY()
	int StructStringInResult = 0;

	UPROPERTY()
	int StructStringInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FString> StructStringOutResult;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FString> StructStringInoutResultItems;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FString> StructStringReturnResult;

	UPROPERTY()
	bool StructStringValuePreserved = false;

	UPROPERTY()
	bool StructStringInPreserved = false;

	UPROPERTY()
	bool StructStringOutPreserved = false;

	UPROPERTY()
	bool StructStringInoutPreserved = false;

	UPROPERTY()
	bool StructStringReturnPreserved = false;

	UPROPERTY()
	int StructNameValueResult = 0;

	UPROPERTY()
	int StructNameInResult = 0;

	UPROPERTY()
	int StructNameInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FName> StructNameOutResult;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FName> StructNameInoutResultItems;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FName> StructNameReturnResult;

	UPROPERTY()
	bool StructNameValuePreserved = false;

	UPROPERTY()
	bool StructNameInPreserved = false;

	UPROPERTY()
	bool StructNameOutPreserved = false;

	UPROPERTY()
	bool StructNameInoutPreserved = false;

	UPROPERTY()
	bool StructNameReturnPreserved = false;

	UPROPERTY()
	int StructObjectValueResult = 0;

	UPROPERTY()
	int StructObjectInResult = 0;

	UPROPERTY()
	int StructObjectInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectOutResult;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectInoutResultItems;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectReturnResult;

	UPROPERTY()
	bool StructObjectValuePreserved = false;

	UPROPERTY()
	bool StructObjectInPreserved = false;

	UPROPERTY()
	bool StructObjectOutPreserved = false;

	UPROPERTY()
	bool StructObjectInoutPreserved = false;

	UPROPERTY()
	bool StructObjectReturnPreserved = false;

	// Observe default object/string/name/object value results.
	UFUNCTION()
	int ObjectStructValueResultDefaultZero()
	{
		return ObjectStructValueResult + StructStringValueResult + StructNameValueResult + StructObjectValueResult;
	}

	// Observe empty object-to-struct map Num.
	UFUNCTION()
	int EmptyObjectMapDefaultNum()
	{
		TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> Items;
		return Items.Num();
	}

	// Observe a null value object.
	UFUNCTION()
	bool ValueObjectNullBoundary()
	{
		UCoverageStructDelegateMapValueObject Object = nullptr;
		return Object == nullptr;
	}
}
/** @end */

/**
 * @begin map-key-value-remaining-signals-and-name-string-results
 * @summary Remaining signals plus name/string result storage. Defaults NameStructValueResult 0, flags false, empty maps. Empty TMap Num 0.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructDelegateMapKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class UCoverageStructDelegateMapValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 929 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

// Float-to-struct map by-value unicast.
delegate int FFloatStructMapValueSignal(TMap<float, FDelegateKeyValueMapValue> Items);

// Float-to-struct map const-&in unicast.
delegate int FFloatStructMapInSignal(const TMap<float, FDelegateKeyValueMapValue>&in Items);

// Float-to-struct map &out unicast.
delegate void FFloatStructMapOutSignal(TMap<float, FDelegateKeyValueMapValue>&out Items);

// Float-to-struct map &inout unicast.
delegate int FFloatStructMapInoutSignal(TMap<float, FDelegateKeyValueMapValue>&inout Items);

// Float-to-struct map return unicast.
delegate TMap<float, FDelegateKeyValueMapValue> FFloatStructMapReturnSignal();

// Object-to-struct map by-value unicast.
delegate int FObjectStructMapValueSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> Items);

// Object-to-struct map const-&in unicast.
delegate int FObjectStructMapInSignal(const TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&in Items);

// Object-to-struct map &out unicast.
delegate void FObjectStructMapOutSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&out Items);

// Object-to-struct map &inout unicast.
delegate int FObjectStructMapInoutSignal(TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue>&inout Items);

// Object-to-struct map return unicast.
delegate TMap<UCoverageStructDelegateMapKeyObject, FDelegateKeyValueMapValue> FObjectStructMapReturnSignal();

// Struct-to-string map by-value unicast.
delegate int FStructStringMapValueSignal(TMap<FDelegateKeyValueMapKey, FString> Items);

// Struct-to-string map const-&in unicast.
delegate int FStructStringMapInSignal(const TMap<FDelegateKeyValueMapKey, FString>&in Items);

// Struct-to-string map &out unicast.
delegate void FStructStringMapOutSignal(TMap<FDelegateKeyValueMapKey, FString>&out Items);

// Struct-to-string map &inout unicast.
delegate int FStructStringMapInoutSignal(TMap<FDelegateKeyValueMapKey, FString>&inout Items);

// Struct-to-string map return unicast.
delegate TMap<FDelegateKeyValueMapKey, FString> FStructStringMapReturnSignal();

// Struct-to-name map by-value unicast.
delegate int FStructNameMapValueSignal(TMap<FDelegateKeyValueMapKey, FName> Items);

// Struct-to-name map const-&in unicast.
delegate int FStructNameMapInSignal(const TMap<FDelegateKeyValueMapKey, FName>&in Items);

// Struct-to-name map &out unicast.
delegate void FStructNameMapOutSignal(TMap<FDelegateKeyValueMapKey, FName>&out Items);

// Struct-to-name map &inout unicast.
delegate int FStructNameMapInoutSignal(TMap<FDelegateKeyValueMapKey, FName>&inout Items);

// Struct-to-name map return unicast.
delegate TMap<FDelegateKeyValueMapKey, FName> FStructNameMapReturnSignal();

// Struct-to-object map by-value unicast.
delegate int FStructObjectMapValueSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> Items);

// Struct-to-object map const-&in unicast.
delegate int FStructObjectMapInSignal(const TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&in Items);

// Struct-to-object map &out unicast.
delegate void FStructObjectMapOutSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&out Items);

// Struct-to-object map &inout unicast.
delegate int FStructObjectMapInoutSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&inout Items);

// Struct-to-object map return unicast.
delegate TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> FStructObjectMapReturnSignal();

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	FFloatStructMapValueSignal FloatStructValueSignal;

	UPROPERTY()
	FFloatStructMapInSignal FloatStructInSignal;

	UPROPERTY()
	FFloatStructMapOutSignal FloatStructOutSignal;

	UPROPERTY()
	FFloatStructMapInoutSignal FloatStructInoutSignal;

	UPROPERTY()
	FFloatStructMapReturnSignal FloatStructReturnSignal;

	UPROPERTY()
	FObjectStructMapValueSignal ObjectStructValueSignal;

	UPROPERTY()
	FObjectStructMapInSignal ObjectStructInSignal;

	UPROPERTY()
	FObjectStructMapOutSignal ObjectStructOutSignal;

	UPROPERTY()
	FObjectStructMapInoutSignal ObjectStructInoutSignal;

	UPROPERTY()
	FObjectStructMapReturnSignal ObjectStructReturnSignal;

	UPROPERTY()
	FStructStringMapValueSignal StructStringValueSignal;

	UPROPERTY()
	FStructStringMapInSignal StructStringInSignal;

	UPROPERTY()
	FStructStringMapOutSignal StructStringOutSignal;

	UPROPERTY()
	FStructStringMapInoutSignal StructStringInoutSignal;

	UPROPERTY()
	FStructStringMapReturnSignal StructStringReturnSignal;

	UPROPERTY()
	FStructNameMapValueSignal StructNameValueSignal;

	UPROPERTY()
	FStructNameMapInSignal StructNameInSignal;

	UPROPERTY()
	FStructNameMapOutSignal StructNameOutSignal;

	UPROPERTY()
	FStructNameMapInoutSignal StructNameInoutSignal;

	UPROPERTY()
	FStructNameMapReturnSignal StructNameReturnSignal;

	UPROPERTY()
	FStructObjectMapValueSignal StructObjectValueSignal;

	UPROPERTY()
	FStructObjectMapInSignal StructObjectInSignal;

	UPROPERTY()
	FStructObjectMapOutSignal StructObjectOutSignal;

	UPROPERTY()
	FStructObjectMapInoutSignal StructObjectInoutSignal;

	UPROPERTY()
	FStructObjectMapReturnSignal StructObjectReturnSignal;

	UPROPERTY()
	int NameStructValueResult = 0;

	UPROPERTY()
	int NameStructInResult = 0;

	UPROPERTY()
	int NameStructInoutResult = 0;

	UPROPERTY()
	TMap<FName, FDelegateKeyValueMapValue> NameStructOutResult;

	UPROPERTY()
	TMap<FName, FDelegateKeyValueMapValue> NameStructInoutResultItems;

	UPROPERTY()
	TMap<FName, FDelegateKeyValueMapValue> NameStructReturnResult;

	UPROPERTY()
	bool NameStructValuePreserved = false;

	UPROPERTY()
	bool NameStructInPreserved = false;

	UPROPERTY()
	bool NameStructOutPreserved = false;

	UPROPERTY()
	bool NameStructInoutPreserved = false;

	UPROPERTY()
	bool NameStructReturnPreserved = false;

	UPROPERTY()
	int StringStructValueResult = 0;

	UPROPERTY()
	int StringStructInResult = 0;

	UPROPERTY()
	int StringStructInoutResult = 0;

	UPROPERTY()
	TMap<FString, FDelegateKeyValueMapValue> StringStructOutResult;

	UPROPERTY()
	TMap<FString, FDelegateKeyValueMapValue> StringStructInoutResultItems;

	UPROPERTY()
	TMap<FString, FDelegateKeyValueMapValue> StringStructReturnResult;

	UPROPERTY()
	bool StringStructValuePreserved = false;

	UPROPERTY()
	bool StringStructInPreserved = false;

	UPROPERTY()
	bool StringStructOutPreserved = false;

	UPROPERTY()
	bool StringStructInoutPreserved = false;

	UPROPERTY()
	bool StringStructReturnPreserved = false;

	// Observe the default NameStructValueResult.
	UFUNCTION()
	int NameStructValueResultDefaultZero()
	{
		return NameStructValueResult;
	}

	// Observe the default NameStructOutResult Num.
	UFUNCTION()
	int NameStructOutResultDefaultNum()
	{
		return NameStructOutResult.Num();
	}

	// Observe the default NameStructValuePreserved.
	UFUNCTION()
	bool NameStructValuePreservedDefaultFalse()
	{
		return !NameStructValuePreserved;
	}
}
/** @end */

/**
 * @begin map-key-value-struct-and-object-types
 * @summary Map-key UObject and hashable key/value structs. Defaults are key ID 0, value Score 0, and object Value 0. Copies of Score are independent.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructDelegateMapKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;

	// Observe the default object Value.
	UFUNCTION()
	int KeyObjectDefaultZero()
	{
		return Value;
	}

	// Observe that assigning nullptr yields a null handle.
	UFUNCTION()
	bool KeyObjectNullBoundary()
	{
		UCoverageStructDelegateMapKeyObject Object = nullptr;
		return Object == nullptr;
	}
}

UCLASS()
class UCoverageStructDelegateMapValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Equality of ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// A stable mix of ID and Tag.
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	// Observe that a default key has ID 0.
	UFUNCTION()
	int KeyDefaultZero()
	{
		FDelegateKeyValueMapKey Key;
		return Key.ID;
	}

	// Observe that a default value sums Score and Label length to 0.
	UFUNCTION()
	int ValueDefaultZero()
	{
		FDelegateKeyValueMapValue Value;
		return Value.Score + Value.Label.Len();
	}

	// Observe that clearing a copy leaves the original Score.
	UFUNCTION()
	bool ValueCopyIndependence()
	{
		FDelegateKeyValueMapValue Original;
		Original.Score = 102;
		Original.Label = "NameValueB";
		FDelegateKeyValueMapValue Copy = Original;
		Copy.Score = 0;
		Copy.Label = "";
		if (Original.Score != 102)
		{
			return false;
		}
		return Copy.Score == 0;
	}
}
/** @end */

/**
 * @begin map-key-value-struct-name-and-struct-object-begin-play
 * @summary BeginPlay struct-name and struct-object executes. StructNameValueResult 2. StructNameOutB preserved. StructObjectOutB Value 522. StructObjectInout mutated 631. StructObjectReturnB 542. Empty maps Num 0. Null object miss.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageStructDelegateMapValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 929 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

// Struct-to-name map by-value unicast.
delegate int FStructNameMapValueSignal(TMap<FDelegateKeyValueMapKey, FName> Items);

// Struct-to-name map const-&in unicast.
delegate int FStructNameMapInSignal(const TMap<FDelegateKeyValueMapKey, FName>&in Items);

// Struct-to-name map &out unicast.
delegate void FStructNameMapOutSignal(TMap<FDelegateKeyValueMapKey, FName>&out Items);

// Struct-to-name map &inout unicast.
delegate int FStructNameMapInoutSignal(TMap<FDelegateKeyValueMapKey, FName>&inout Items);

// Struct-to-name map return unicast.
delegate TMap<FDelegateKeyValueMapKey, FName> FStructNameMapReturnSignal();

// Struct-to-object map by-value unicast.
delegate int FStructObjectMapValueSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> Items);

// Struct-to-object map const-&in unicast.
delegate int FStructObjectMapInSignal(const TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&in Items);

// Struct-to-object map &out unicast.
delegate void FStructObjectMapOutSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&out Items);

// Struct-to-object map &inout unicast.
delegate int FStructObjectMapInoutSignal(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&inout Items);

// Struct-to-object map return unicast.
delegate TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> FStructObjectMapReturnSignal();

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	FStructNameMapValueSignal StructNameValueSignal;

	UPROPERTY()
	FStructNameMapInSignal StructNameInSignal;

	UPROPERTY()
	FStructNameMapOutSignal StructNameOutSignal;

	UPROPERTY()
	FStructNameMapInoutSignal StructNameInoutSignal;

	UPROPERTY()
	FStructNameMapReturnSignal StructNameReturnSignal;

	UPROPERTY()
	FStructObjectMapValueSignal StructObjectValueSignal;

	UPROPERTY()
	FStructObjectMapInSignal StructObjectInSignal;

	UPROPERTY()
	FStructObjectMapOutSignal StructObjectOutSignal;

	UPROPERTY()
	FStructObjectMapInoutSignal StructObjectInoutSignal;

	UPROPERTY()
	FStructObjectMapReturnSignal StructObjectReturnSignal;

	UPROPERTY()
	int StructNameValueResult = 0;

	UPROPERTY()
	int StructNameInResult = 0;

	UPROPERTY()
	int StructNameInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FName> StructNameOutResult;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FName> StructNameInoutResultItems;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FName> StructNameReturnResult;

	UPROPERTY()
	bool StructNameValuePreserved = false;

	UPROPERTY()
	bool StructNameInPreserved = false;

	UPROPERTY()
	bool StructNameOutPreserved = false;

	UPROPERTY()
	bool StructNameInoutPreserved = false;

	UPROPERTY()
	bool StructNameReturnPreserved = false;

	UPROPERTY()
	int StructObjectValueResult = 0;

	UPROPERTY()
	int StructObjectInResult = 0;

	UPROPERTY()
	int StructObjectInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectOutResult;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectInoutResultItems;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectReturnResult;

	UPROPERTY()
	bool StructObjectValuePreserved = false;

	UPROPERTY()
	bool StructObjectInPreserved = false;

	UPROPERTY()
	bool StructObjectOutPreserved = false;

	UPROPERTY()
	bool StructObjectInoutPreserved = false;

	UPROPERTY()
	bool StructObjectReturnPreserved = false;

	// Build a map key from an id and tag.
	FDelegateKeyValueMapKey MakeKey(int ID, FName Tag)
	{
		FDelegateKeyValueMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a UObject map value with Value.
	UCoverageStructDelegateMapValueObject MakeObject(int Value)
	{
		UCoverageStructDelegateMapValueObject Object = Cast<UCoverageStructDelegateMapValueObject>(NewObject(this, UCoverageStructDelegateMapValueObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Count a struct-to-name map by value and record Find StructNameValueB.
	UFUNCTION()
	int HandleStructNameValue(TMap<FDelegateKeyValueMapKey, FName> Items)
	{
		FName Found;
		StructNameValuePreserved = Items.Find(MakeKey(401, n"StructNameValueB"), Found) && Found == n"StructNameValueB";
		return Items.Num();
	}

	// Count a const struct-to-name map as &in and record Find StructNameInB.
	UFUNCTION()
	int HandleStructNameIn(const TMap<FDelegateKeyValueMapKey, FName>&in Items)
	{
		FName Found;
		StructNameInPreserved = Items.Find(MakeKey(411, n"StructNameInB"), Found) && Found == n"StructNameInB";
		return Items.Num() + 50;
	}

	// Fill an &out struct-to-name map with two keys.
	UFUNCTION()
	void HandleStructNameOut(TMap<FDelegateKeyValueMapKey, FName>&out Items)
	{
		Items.Add(MakeKey(420, n"StructNameOutA"), n"StructNameOutA");
		Items.Add(MakeKey(421, n"StructNameOutB"), n"StructNameOutB");
	}

	// Mutate an &inout struct-to-name map, rewriting key 430.
	UFUNCTION()
	int HandleStructNameInout(TMap<FDelegateKeyValueMapKey, FName>&inout Items)
	{
		FDelegateKeyValueMapKey Existing = MakeKey(430, n"StructNameInoutA");
		FName Found;
		if (Items.Find(Existing, Found))
		{
			Items.Add(Existing, n"StructNameInoutMutated");
		}
		Items.Add(MakeKey(431, n"StructNameInoutB"), n"StructNameInoutAdded");
		StructNameInoutResultItems = Items;
		FName Mutated;
		StructNameInoutPreserved = Items.Find(Existing, Mutated) && Mutated == n"StructNameInoutMutated";
		return Items.Num() + 60;
	}

	// Return a struct-to-name map of two keys.
	UFUNCTION()
	TMap<FDelegateKeyValueMapKey, FName> HandleStructNameReturn()
	{
		TMap<FDelegateKeyValueMapKey, FName> Items;
		Items.Add(MakeKey(440, n"StructNameReturnA"), n"StructNameReturnA");
		Items.Add(MakeKey(441, n"StructNameReturnB"), n"StructNameReturnB");
		return Items;
	}

	// Count a struct-to-object map by value and record Find key 501 Value 502.
	UFUNCTION()
	int HandleStructObjectValue(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> Items)
	{
		UCoverageStructDelegateMapValueObject Found = nullptr;
		StructObjectValuePreserved = Items.Find(MakeKey(501, n"StructObjectValueB"), Found) && Found != nullptr && Found.Value == 502;
		return Items.Num();
	}

	// Count a const struct-to-object map as &in and record Find key 511 Value 512.
	UFUNCTION()
	int HandleStructObjectIn(const TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&in Items)
	{
		UCoverageStructDelegateMapValueObject Found = nullptr;
		StructObjectInPreserved = Items.Find(MakeKey(511, n"StructObjectInB"), Found) && Found != nullptr && Found.Value == 512;
		return Items.Num() + 70;
	}

	// Fill an &out struct-to-object map with two keys.
	UFUNCTION()
	void HandleStructObjectOut(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&out Items)
	{
		Items.Add(MakeKey(520, n"StructObjectOutA"), MakeObject(521));
		Items.Add(MakeKey(521, n"StructObjectOutB"), MakeObject(522));
	}

	// Mutate an &inout struct-to-object map, rewriting key 530 to Value 631.
	UFUNCTION()
	int HandleStructObjectInout(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&inout Items)
	{
		FDelegateKeyValueMapKey Existing = MakeKey(530, n"StructObjectInoutA");
		UCoverageStructDelegateMapValueObject Found = nullptr;
		if (Items.Find(Existing, Found) && Found != nullptr)
		{
			Items.Add(Existing, MakeObject(Found.Value + 100));
		}
		Items.Add(MakeKey(531, n"StructObjectInoutB"), MakeObject(532));
		StructObjectInoutResultItems = Items;
		UCoverageStructDelegateMapValueObject Mutated = nullptr;
		StructObjectInoutPreserved = Items.Find(Existing, Mutated) && Mutated != nullptr && Mutated.Value == 631;
		return Items.Num() + 80;
	}

	// Return a struct-to-object map of two keys.
	UFUNCTION()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> HandleStructObjectReturn()
	{
		TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> Items;
		Items.Add(MakeKey(540, n"StructObjectReturnA"), MakeObject(541));
		Items.Add(MakeKey(541, n"StructObjectReturnB"), MakeObject(542));
		return Items;
	}

	// WorldStory: BeginPlay binds and executes struct-name and struct-object delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StructNameValueSignal.BindUFunction(this, n"HandleStructNameValue");
		StructNameInSignal.BindUFunction(this, n"HandleStructNameIn");
		StructNameOutSignal.BindUFunction(this, n"HandleStructNameOut");
		StructNameInoutSignal.BindUFunction(this, n"HandleStructNameInout");
		StructNameReturnSignal.BindUFunction(this, n"HandleStructNameReturn");

		TMap<FDelegateKeyValueMapKey, FName> StructNameValueItems;
		StructNameValueItems.Add(MakeKey(400, n"StructNameValueA"), n"StructNameValueA");
		StructNameValueItems.Add(MakeKey(401, n"StructNameValueB"), n"StructNameValueB");
		StructNameValueResult = StructNameValueSignal.Execute(StructNameValueItems);

		TMap<FDelegateKeyValueMapKey, FName> StructNameInItems;
		StructNameInItems.Add(MakeKey(410, n"StructNameInA"), n"StructNameInA");
		StructNameInItems.Add(MakeKey(411, n"StructNameInB"), n"StructNameInB");
		StructNameInResult = StructNameInSignal.Execute(StructNameInItems);

		StructNameOutSignal.Execute(StructNameOutResult);
		FName StructNameOutFound;
		StructNameOutPreserved =
			StructNameOutResult.Find(MakeKey(421, n"StructNameOutB"), StructNameOutFound)
			&& StructNameOutFound == n"StructNameOutB";

		StructNameInoutResultItems.Add(MakeKey(430, n"StructNameInoutA"), n"StructNameInoutA");
		StructNameInoutResult = StructNameInoutSignal.Execute(StructNameInoutResultItems);

		StructNameReturnResult = StructNameReturnSignal.Execute();
		FName StructNameReturnFound;
		StructNameReturnPreserved =
			StructNameReturnResult.Find(MakeKey(441, n"StructNameReturnB"), StructNameReturnFound)
			&& StructNameReturnFound == n"StructNameReturnB";

		StructObjectValueSignal.BindUFunction(this, n"HandleStructObjectValue");
		StructObjectInSignal.BindUFunction(this, n"HandleStructObjectIn");
		StructObjectOutSignal.BindUFunction(this, n"HandleStructObjectOut");
		StructObjectInoutSignal.BindUFunction(this, n"HandleStructObjectInout");
		StructObjectReturnSignal.BindUFunction(this, n"HandleStructObjectReturn");

		TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectValueItems;
		StructObjectValueItems.Add(MakeKey(500, n"StructObjectValueA"), MakeObject(501));
		StructObjectValueItems.Add(MakeKey(501, n"StructObjectValueB"), MakeObject(502));
		StructObjectValueResult = StructObjectValueSignal.Execute(StructObjectValueItems);

		TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectInItems;
		StructObjectInItems.Add(MakeKey(510, n"StructObjectInA"), MakeObject(511));
		StructObjectInItems.Add(MakeKey(511, n"StructObjectInB"), MakeObject(512));
		StructObjectInResult = StructObjectInSignal.Execute(StructObjectInItems);

		StructObjectOutSignal.Execute(StructObjectOutResult);
		UCoverageStructDelegateMapValueObject StructObjectOutFound = nullptr;
		StructObjectOutPreserved =
			StructObjectOutResult.Find(MakeKey(521, n"StructObjectOutB"), StructObjectOutFound)
			&& StructObjectOutFound != nullptr
			&& StructObjectOutFound.Value == 522;

		StructObjectInoutResultItems.Add(MakeKey(530, n"StructObjectInoutA"), MakeObject(531));
		StructObjectInoutResult = StructObjectInoutSignal.Execute(StructObjectInoutResultItems);

		StructObjectReturnResult = StructObjectReturnSignal.Execute();
		UCoverageStructDelegateMapValueObject StructObjectReturnFound = nullptr;
		StructObjectReturnPreserved =
			StructObjectReturnResult.Find(MakeKey(541, n"StructObjectReturnB"), StructObjectReturnFound)
			&& StructObjectReturnFound != nullptr
			&& StructObjectReturnFound.Value == 542;
	}

	// Observe the default StructNameValueResult.
	UFUNCTION()
	int StructNameValueResultDefaultZero()
	{
		return StructNameValueResult;
	}

	// Observe empty struct-to-name map Num.
	UFUNCTION()
	int EmptyNameMapDefaultNum()
	{
		TMap<FDelegateKeyValueMapKey, FName> Items;
		return Items.Num();
	}

	// Observe a null value object.
	UFUNCTION()
	bool ValueObjectNullBoundary()
	{
		UCoverageStructDelegateMapValueObject Object = nullptr;
		return Object == nullptr;
	}
}
/** @end */

/**
 * @begin map-key-value-struct-object-handlers-and-name-string-begin-play
 * @summary Struct-object handlers plus name/string BeginPlay. HandleStructObjectValue Found.Value 502. NameStructValueResult 2. NameOutB Score 122. Empty maps Num 0. Null object miss.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageStructDelegateMapValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 929 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FDelegateKeyValueMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

// Name-to-struct map by-value unicast.
delegate int FNameStructMapValueSignal(TMap<FName, FDelegateKeyValueMapValue> Items);

// Name-to-struct map const-&in unicast.
delegate int FNameStructMapInSignal(const TMap<FName, FDelegateKeyValueMapValue>&in Items);

// Name-to-struct map &out unicast.
delegate void FNameStructMapOutSignal(TMap<FName, FDelegateKeyValueMapValue>&out Items);

// Name-to-struct map &inout unicast.
delegate int FNameStructMapInoutSignal(TMap<FName, FDelegateKeyValueMapValue>&inout Items);

// Name-to-struct map return unicast.
delegate TMap<FName, FDelegateKeyValueMapValue> FNameStructMapReturnSignal();

// String-to-struct map by-value unicast.
delegate int FStringStructMapValueSignal(TMap<FString, FDelegateKeyValueMapValue> Items);

// String-to-struct map const-&in unicast.
delegate int FStringStructMapInSignal(const TMap<FString, FDelegateKeyValueMapValue>&in Items);

// String-to-struct map &out unicast.
delegate void FStringStructMapOutSignal(TMap<FString, FDelegateKeyValueMapValue>&out Items);

// String-to-struct map &inout unicast.
delegate int FStringStructMapInoutSignal(TMap<FString, FDelegateKeyValueMapValue>&inout Items);

// String-to-struct map return unicast.
delegate TMap<FString, FDelegateKeyValueMapValue> FStringStructMapReturnSignal();

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	FNameStructMapValueSignal NameStructValueSignal;

	UPROPERTY()
	FNameStructMapInSignal NameStructInSignal;

	UPROPERTY()
	FNameStructMapOutSignal NameStructOutSignal;

	UPROPERTY()
	FNameStructMapInoutSignal NameStructInoutSignal;

	UPROPERTY()
	FNameStructMapReturnSignal NameStructReturnSignal;

	UPROPERTY()
	FStringStructMapValueSignal StringStructValueSignal;

	UPROPERTY()
	FStringStructMapInSignal StringStructInSignal;

	UPROPERTY()
	FStringStructMapOutSignal StringStructOutSignal;

	UPROPERTY()
	FStringStructMapInoutSignal StringStructInoutSignal;

	UPROPERTY()
	FStringStructMapReturnSignal StringStructReturnSignal;

	UPROPERTY()
	bool StructObjectValuePreserved = false;

	UPROPERTY()
	bool StructObjectInPreserved = false;

	UPROPERTY()
	bool StructObjectInoutPreserved = false;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> StructObjectInoutResultItems;

	UPROPERTY()
	int NameStructValueResult = 0;

	UPROPERTY()
	int NameStructInResult = 0;

	UPROPERTY()
	int NameStructInoutResult = 0;

	UPROPERTY()
	TMap<FName, FDelegateKeyValueMapValue> NameStructOutResult;

	UPROPERTY()
	TMap<FName, FDelegateKeyValueMapValue> NameStructInoutResultItems;

	UPROPERTY()
	TMap<FName, FDelegateKeyValueMapValue> NameStructReturnResult;

	UPROPERTY()
	bool NameStructValuePreserved = false;

	UPROPERTY()
	bool NameStructInPreserved = false;

	UPROPERTY()
	bool NameStructOutPreserved = false;

	UPROPERTY()
	bool NameStructInoutPreserved = false;

	UPROPERTY()
	bool NameStructReturnPreserved = false;

	UPROPERTY()
	int StringStructValueResult = 0;

	UPROPERTY()
	int StringStructInResult = 0;

	UPROPERTY()
	int StringStructInoutResult = 0;

	UPROPERTY()
	TMap<FString, FDelegateKeyValueMapValue> StringStructOutResult;

	UPROPERTY()
	TMap<FString, FDelegateKeyValueMapValue> StringStructInoutResultItems;

	UPROPERTY()
	TMap<FString, FDelegateKeyValueMapValue> StringStructReturnResult;

	UPROPERTY()
	bool StringStructValuePreserved = false;

	UPROPERTY()
	bool StringStructInPreserved = false;

	UPROPERTY()
	bool StringStructOutPreserved = false;

	UPROPERTY()
	bool StringStructInoutPreserved = false;

	UPROPERTY()
	bool StringStructReturnPreserved = false;

	// Build a map key from an id and tag.
	FDelegateKeyValueMapKey MakeKey(int ID, FName Tag)
	{
		FDelegateKeyValueMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a map value from a score and label.
	FDelegateKeyValueMapValue MakeValue(int Score, FString Label)
	{
		FDelegateKeyValueMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Build a UObject map value with Value.
	UCoverageStructDelegateMapValueObject MakeObject(int Value)
	{
		UCoverageStructDelegateMapValueObject Object = Cast<UCoverageStructDelegateMapValueObject>(NewObject(this, UCoverageStructDelegateMapValueObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Count a struct-to-object map by value and record Find key 501 Value 502.
	UFUNCTION()
	int HandleStructObjectValue(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> Items)
	{
		UCoverageStructDelegateMapValueObject Found = nullptr;
		StructObjectValuePreserved =
			Items.Find(MakeKey(501, n"StructObjectValueB"), Found)
			&& Found != nullptr
			&& Found.Value == 502;
		return Items.Num();
	}

	// Count a const struct-to-object map as &in and record Find key 511 Value 512.
	UFUNCTION()
	int HandleStructObjectIn(const TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&in Items)
	{
		UCoverageStructDelegateMapValueObject Found = nullptr;
		StructObjectInPreserved =
			Items.Find(MakeKey(511, n"StructObjectInB"), Found)
			&& Found != nullptr
			&& Found.Value == 512;
		return Items.Num() + 70;
	}

	// Fill an &out struct-to-object map with two keys.
	UFUNCTION()
	void HandleStructObjectOut(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&out Items)
	{
		Items.Add(MakeKey(520, n"StructObjectOutA"), MakeObject(521));
		Items.Add(MakeKey(521, n"StructObjectOutB"), MakeObject(522));
	}

	// Mutate an &inout struct-to-object map, rewriting key 530 to Value 631.
	UFUNCTION()
	int HandleStructObjectInout(TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject>&inout Items)
	{
		FDelegateKeyValueMapKey Existing = MakeKey(530, n"StructObjectInoutA");
		UCoverageStructDelegateMapValueObject Found = nullptr;
		if (Items.Find(Existing, Found) && Found != nullptr)
		{
			Items.Add(Existing, MakeObject(Found.Value + 100));
		}
		Items.Add(MakeKey(531, n"StructObjectInoutB"), MakeObject(532));
		StructObjectInoutResultItems = Items;
		UCoverageStructDelegateMapValueObject Mutated = nullptr;
		StructObjectInoutPreserved =
			Items.Find(Existing, Mutated)
			&& Mutated != nullptr
			&& Mutated.Value == 631;
		return Items.Num() + 80;
	}

	// Return a struct-to-object map of two keys.
	UFUNCTION()
	TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> HandleStructObjectReturn()
	{
		TMap<FDelegateKeyValueMapKey, UCoverageStructDelegateMapValueObject> Items;
		Items.Add(MakeKey(540, n"StructObjectReturnA"), MakeObject(541));
		Items.Add(MakeKey(541, n"StructObjectReturnB"), MakeObject(542));
		return Items;
	}

	// Count a name-to-struct map by value and record Find NameValueB Score 102.
	UFUNCTION()
	int HandleNameStructValue(TMap<FName, FDelegateKeyValueMapValue> Items)
	{
		FDelegateKeyValueMapValue Found;
		NameStructValuePreserved = Items.Find(n"NameValueB", Found) && Found.Score == 102 && Found.Label == "NameValueB";
		return Items.Num();
	}

	// Count a const name-to-struct map as &in and record Find NameInB Score 112.
	UFUNCTION()
	int HandleNameStructIn(const TMap<FName, FDelegateKeyValueMapValue>&in Items)
	{
		FDelegateKeyValueMapValue Found;
		NameStructInPreserved = Items.Find(n"NameInB", Found) && Found.Score == 112 && Found.Label == "NameInB";
		return Items.Num() + 10;
	}

	// Fill an &out name-to-struct map with two names.
	UFUNCTION()
	void HandleNameStructOut(TMap<FName, FDelegateKeyValueMapValue>&out Items)
	{
		Items.Add(n"NameOutA", MakeValue(121, "NameOutA"));
		Items.Add(n"NameOutB", MakeValue(122, "NameOutB"));
	}

	// Mutate an &inout name-to-struct map, rewriting NameInoutA to Score 231.
	UFUNCTION()
	int HandleNameStructInout(TMap<FName, FDelegateKeyValueMapValue>&inout Items)
	{
		FDelegateKeyValueMapValue Found;
		if (Items.Find(n"NameInoutA", Found))
		{
			Found.Score += 100;
			Found.Label = "NameInoutMutated";
			Items.Add(n"NameInoutA", Found);
		}
		Items.Add(n"NameInoutB", MakeValue(132, "NameInoutAdded"));
		NameStructInoutResultItems = Items;
		FDelegateKeyValueMapValue Mutated;
		NameStructInoutPreserved = Items.Find(n"NameInoutA", Mutated) && Mutated.Score == 231 && Mutated.Label == "NameInoutMutated";
		return Items.Num() + Mutated.Score;
	}

	// Return a name-to-struct map of two names.
	UFUNCTION()
	TMap<FName, FDelegateKeyValueMapValue> HandleNameStructReturn()
	{
		TMap<FName, FDelegateKeyValueMapValue> Items;
		Items.Add(n"NameReturnA", MakeValue(141, "NameReturnA"));
		Items.Add(n"NameReturnB", MakeValue(142, "NameReturnB"));
		return Items;
	}

	// Count a string-to-struct map by value and record Find StringValueB Score 202.
	UFUNCTION()
	int HandleStringStructValue(TMap<FString, FDelegateKeyValueMapValue> Items)
	{
		FDelegateKeyValueMapValue Found;
		StringStructValuePreserved = Items.Find("StringValueB", Found) && Found.Score == 202 && Found.Label == "StringValueB";
		return Items.Num();
	}

	// Count a const string-to-struct map as &in and record Find StringInB Score 212.
	UFUNCTION()
	int HandleStringStructIn(const TMap<FString, FDelegateKeyValueMapValue>&in Items)
	{
		FDelegateKeyValueMapValue Found;
		StringStructInPreserved = Items.Find("StringInB", Found) && Found.Score == 212 && Found.Label == "StringInB";
		return Items.Num() + 20;
	}

	// Fill an &out string-to-struct map with two strings.
	UFUNCTION()
	void HandleStringStructOut(TMap<FString, FDelegateKeyValueMapValue>&out Items)
	{
		Items.Add("StringOutA", MakeValue(221, "StringOutA"));
		Items.Add("StringOutB", MakeValue(222, "StringOutB"));
	}

	// Mutate an &inout string-to-struct map, rewriting StringInoutA to Score 331.
	UFUNCTION()
	int HandleStringStructInout(TMap<FString, FDelegateKeyValueMapValue>&inout Items)
	{
		FDelegateKeyValueMapValue Found;
		if (Items.Find("StringInoutA", Found))
		{
			Found.Score += 100;
			Found.Label = "StringInoutMutated";
			Items.Add("StringInoutA", Found);
		}
		Items.Add("StringInoutB", MakeValue(232, "StringInoutAdded"));
		StringStructInoutResultItems = Items;
		FDelegateKeyValueMapValue Mutated;
		StringStructInoutPreserved = Items.Find("StringInoutA", Mutated) && Mutated.Score == 331 && Mutated.Label == "StringInoutMutated";
		return Items.Num() + Mutated.Score;
	}

	// Return a string-to-struct map of two strings.
	UFUNCTION()
	TMap<FString, FDelegateKeyValueMapValue> HandleStringStructReturn()
	{
		TMap<FString, FDelegateKeyValueMapValue> Items;
		Items.Add("StringReturnA", MakeValue(241, "StringReturnA"));
		Items.Add("StringReturnB", MakeValue(242, "StringReturnB"));
		return Items;
	}

	// WorldStory: BeginPlay binds and executes name-struct and string-struct delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		NameStructValueSignal.BindUFunction(this, n"HandleNameStructValue");
		NameStructInSignal.BindUFunction(this, n"HandleNameStructIn");
		NameStructOutSignal.BindUFunction(this, n"HandleNameStructOut");
		NameStructInoutSignal.BindUFunction(this, n"HandleNameStructInout");
		NameStructReturnSignal.BindUFunction(this, n"HandleNameStructReturn");

		TMap<FName, FDelegateKeyValueMapValue> NameStructValueItems;
		NameStructValueItems.Add(n"NameValueA", MakeValue(101, "NameValueA"));
		NameStructValueItems.Add(n"NameValueB", MakeValue(102, "NameValueB"));
		NameStructValueResult = NameStructValueSignal.Execute(NameStructValueItems);

		TMap<FName, FDelegateKeyValueMapValue> NameStructInItems;
		NameStructInItems.Add(n"NameInA", MakeValue(111, "NameInA"));
		NameStructInItems.Add(n"NameInB", MakeValue(112, "NameInB"));
		NameStructInResult = NameStructInSignal.Execute(NameStructInItems);

		NameStructOutSignal.Execute(NameStructOutResult);
		FDelegateKeyValueMapValue NameStructOutFound;
		NameStructOutPreserved =
			NameStructOutResult.Find(n"NameOutB", NameStructOutFound)
			&& NameStructOutFound.Score == 122
			&& NameStructOutFound.Label == "NameOutB";

		NameStructInoutResultItems.Add(n"NameInoutA", MakeValue(131, "NameInoutA"));
		NameStructInoutResult = NameStructInoutSignal.Execute(NameStructInoutResultItems);

		NameStructReturnResult = NameStructReturnSignal.Execute();
		FDelegateKeyValueMapValue NameStructReturnFound;
		NameStructReturnPreserved =
			NameStructReturnResult.Find(n"NameReturnB", NameStructReturnFound)
			&& NameStructReturnFound.Score == 142
			&& NameStructReturnFound.Label == "NameReturnB";

		StringStructValueSignal.BindUFunction(this, n"HandleStringStructValue");
		StringStructInSignal.BindUFunction(this, n"HandleStringStructIn");
		StringStructOutSignal.BindUFunction(this, n"HandleStringStructOut");
		StringStructInoutSignal.BindUFunction(this, n"HandleStringStructInout");
		StringStructReturnSignal.BindUFunction(this, n"HandleStringStructReturn");

		TMap<FString, FDelegateKeyValueMapValue> StringStructValueItems;
		StringStructValueItems.Add("StringValueA", MakeValue(201, "StringValueA"));
		StringStructValueItems.Add("StringValueB", MakeValue(202, "StringValueB"));
		StringStructValueResult = StringStructValueSignal.Execute(StringStructValueItems);

		TMap<FString, FDelegateKeyValueMapValue> StringStructInItems;
		StringStructInItems.Add("StringInA", MakeValue(211, "StringInA"));
		StringStructInItems.Add("StringInB", MakeValue(212, "StringInB"));
		StringStructInResult = StringStructInSignal.Execute(StringStructInItems);

		StringStructOutSignal.Execute(StringStructOutResult);
		FDelegateKeyValueMapValue StringStructOutFound;
		StringStructOutPreserved =
			StringStructOutResult.Find("StringOutB", StringStructOutFound)
			&& StringStructOutFound.Score == 222
			&& StringStructOutFound.Label == "StringOutB";

		StringStructInoutResultItems.Add("StringInoutA", MakeValue(231, "StringInoutA"));
		StringStructInoutResult = StringStructInoutSignal.Execute(StringStructInoutResultItems);

		StringStructReturnResult = StringStructReturnSignal.Execute();
		FDelegateKeyValueMapValue StringStructReturnFound;
		StringStructReturnPreserved =
			StringStructReturnResult.Find("StringReturnB", StringStructReturnFound)
			&& StringStructReturnFound.Score == 242
			&& StringStructReturnFound.Label == "StringReturnB";
	}

	// Observe the default NameStructValueResult.
	UFUNCTION()
	int NameStructValueResultDefaultZero()
	{
		return NameStructValueResult;
	}

	// Observe empty name-to-struct map Num.
	UFUNCTION()
	int EmptyNameMapDefaultNum()
	{
		TMap<FName, FDelegateKeyValueMapValue> Items;
		return Items.Num();
	}

	// Observe a null value object.
	UFUNCTION()
	bool ValueObjectNullBoundary()
	{
		UCoverageStructDelegateMapValueObject Object = nullptr;
		return Object == nullptr;
	}
}
/** @end */

/**
 * @begin map-key-value-struct-string-and-struct-name-handlers
 * @summary Struct-string and struct-name handlers. HandleStructStringValue preserves StructStringValueB. HandleStructNameValue preserves StructNameValueB. Empty TMap Num 0. Zero-key miss.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 929 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	bool StructStringValuePreserved = false;

	UPROPERTY()
	bool StructStringInPreserved = false;

	UPROPERTY()
	bool StructStringInoutPreserved = false;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FString> StructStringInoutResultItems;

	UPROPERTY()
	bool StructNameValuePreserved = false;

	UPROPERTY()
	bool StructNameInPreserved = false;

	UPROPERTY()
	bool StructNameInoutPreserved = false;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FName> StructNameInoutResultItems;

	// Build a map key from an id and tag.
	FDelegateKeyValueMapKey MakeKey(int ID, FName Tag)
	{
		FDelegateKeyValueMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Count a struct-to-string map by value and record Find StructStringValueB.
	UFUNCTION()
	int HandleStructStringValue(TMap<FDelegateKeyValueMapKey, FString> Items)
	{
		FString Found;
		StructStringValuePreserved =
			Items.Find(MakeKey(301, n"StructStringValueB"), Found)
			&& Found == "StructStringValueB";
		return Items.Num();
	}

	// Count a const struct-to-string map as &in and record Find StructStringInB.
	UFUNCTION()
	int HandleStructStringIn(const TMap<FDelegateKeyValueMapKey, FString>&in Items)
	{
		FString Found;
		StructStringInPreserved =
			Items.Find(MakeKey(311, n"StructStringInB"), Found)
			&& Found == "StructStringInB";
		return Items.Num() + 30;
	}

	// Fill an &out struct-to-string map with two keys.
	UFUNCTION()
	void HandleStructStringOut(TMap<FDelegateKeyValueMapKey, FString>&out Items)
	{
		Items.Add(MakeKey(320, n"StructStringOutA"), "StructStringOutA");
		Items.Add(MakeKey(321, n"StructStringOutB"), "StructStringOutB");
	}

	// Mutate an &inout struct-to-string map, rewriting key 330.
	UFUNCTION()
	int HandleStructStringInout(TMap<FDelegateKeyValueMapKey, FString>&inout Items)
	{
		FDelegateKeyValueMapKey Existing = MakeKey(330, n"StructStringInoutA");
		FString Found;
		if (Items.Find(Existing, Found))
		{
			Items.Add(Existing, "StructStringInoutMutated");
		}
		Items.Add(MakeKey(331, n"StructStringInoutB"), "StructStringInoutAdded");
		StructStringInoutResultItems = Items;
		FString Mutated;
		StructStringInoutPreserved =
			Items.Find(Existing, Mutated)
			&& Mutated == "StructStringInoutMutated";
		return Items.Num() + 40;
	}

	// Return a struct-to-string map of two keys.
	UFUNCTION()
	TMap<FDelegateKeyValueMapKey, FString> HandleStructStringReturn()
	{
		TMap<FDelegateKeyValueMapKey, FString> Items;
		Items.Add(MakeKey(340, n"StructStringReturnA"), "StructStringReturnA");
		Items.Add(MakeKey(341, n"StructStringReturnB"), "StructStringReturnB");
		return Items;
	}

	// Count a struct-to-name map by value and record Find StructNameValueB.
	UFUNCTION()
	int HandleStructNameValue(TMap<FDelegateKeyValueMapKey, FName> Items)
	{
		FName Found;
		StructNameValuePreserved =
			Items.Find(MakeKey(401, n"StructNameValueB"), Found)
			&& Found == n"StructNameValueB";
		return Items.Num();
	}

	// Count a const struct-to-name map as &in and record Find StructNameInB.
	UFUNCTION()
	int HandleStructNameIn(const TMap<FDelegateKeyValueMapKey, FName>&in Items)
	{
		FName Found;
		StructNameInPreserved =
			Items.Find(MakeKey(411, n"StructNameInB"), Found)
			&& Found == n"StructNameInB";
		return Items.Num() + 50;
	}

	// Fill an &out struct-to-name map with two keys.
	UFUNCTION()
	void HandleStructNameOut(TMap<FDelegateKeyValueMapKey, FName>&out Items)
	{
		Items.Add(MakeKey(420, n"StructNameOutA"), n"StructNameOutA");
		Items.Add(MakeKey(421, n"StructNameOutB"), n"StructNameOutB");
	}

	// Mutate an &inout struct-to-name map, rewriting key 430.
	UFUNCTION()
	int HandleStructNameInout(TMap<FDelegateKeyValueMapKey, FName>&inout Items)
	{
		FDelegateKeyValueMapKey Existing = MakeKey(430, n"StructNameInoutA");
		FName Found;
		if (Items.Find(Existing, Found))
		{
			Items.Add(Existing, n"StructNameInoutMutated");
		}
		Items.Add(MakeKey(431, n"StructNameInoutB"), n"StructNameInoutAdded");
		StructNameInoutResultItems = Items;
		FName Mutated;
		StructNameInoutPreserved =
			Items.Find(Existing, Mutated)
			&& Mutated == n"StructNameInoutMutated";
		return Items.Num() + 60;
	}

	// Return a struct-to-name map of two keys.
	UFUNCTION()
	TMap<FDelegateKeyValueMapKey, FName> HandleStructNameReturn()
	{
		TMap<FDelegateKeyValueMapKey, FName> Items;
		Items.Add(MakeKey(440, n"StructNameReturnA"), n"StructNameReturnA");
		Items.Add(MakeKey(441, n"StructNameReturnB"), n"StructNameReturnB");
		return Items;
	}

	// Observe empty struct-to-string map Num.
	UFUNCTION()
	int EmptyStringMapDefaultNum()
	{
		TMap<FDelegateKeyValueMapKey, FString> Items;
		return Items.Num();
	}

	// Observe MakeKey of ID 0 empty Tag.
	UFUNCTION()
	int MakeKeyZeroBoundary()
	{
		FDelegateKeyValueMapKey Key = MakeKey(0, n"");
		return Key.ID;
	}

	// Observe Find of a zero key on an empty map.
	UFUNCTION()
	bool ZeroKeyMissingBoundary()
	{
		TMap<FDelegateKeyValueMapKey, FString> Items;
		FDelegateKeyValueMapKey Zero;
		FString Found;
		if (Items.Find(Zero, Found))
		{
			return false;
		}
		return Found.Len() == 0;
	}
}
/** @end */

/**
 * @begin map-key-value-struct-string-begin-play
 * @summary BeginPlay struct-string map executes. StructStringValueResult 2. StructStringOutB preserved. Empty TMap Num 0. Zero-key miss.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateKeyValueMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FDelegateKeyValueMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 929 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 929) + Tag.GetHash();
	}
}

// Struct-to-string map by-value unicast.
delegate int FStructStringMapValueSignal(TMap<FDelegateKeyValueMapKey, FString> Items);

// Struct-to-string map const-&in unicast.
delegate int FStructStringMapInSignal(const TMap<FDelegateKeyValueMapKey, FString>&in Items);

// Struct-to-string map &out unicast.
delegate void FStructStringMapOutSignal(TMap<FDelegateKeyValueMapKey, FString>&out Items);

// Struct-to-string map &inout unicast.
delegate int FStructStringMapInoutSignal(TMap<FDelegateKeyValueMapKey, FString>&inout Items);

// Struct-to-string map return unicast.
delegate TMap<FDelegateKeyValueMapKey, FString> FStructStringMapReturnSignal();

UCLASS()
class ACoverageStructMapKeyValueDelegateActor : AActor
{
	UPROPERTY()
	FStructStringMapValueSignal StructStringValueSignal;

	UPROPERTY()
	FStructStringMapInSignal StructStringInSignal;

	UPROPERTY()
	FStructStringMapOutSignal StructStringOutSignal;

	UPROPERTY()
	FStructStringMapInoutSignal StructStringInoutSignal;

	UPROPERTY()
	FStructStringMapReturnSignal StructStringReturnSignal;

	UPROPERTY()
	int StructStringValueResult = 0;

	UPROPERTY()
	int StructStringInResult = 0;

	UPROPERTY()
	int StructStringInoutResult = 0;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FString> StructStringOutResult;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FString> StructStringInoutResultItems;

	UPROPERTY()
	TMap<FDelegateKeyValueMapKey, FString> StructStringReturnResult;

	UPROPERTY()
	bool StructStringValuePreserved = false;

	UPROPERTY()
	bool StructStringInPreserved = false;

	UPROPERTY()
	bool StructStringOutPreserved = false;

	UPROPERTY()
	bool StructStringInoutPreserved = false;

	UPROPERTY()
	bool StructStringReturnPreserved = false;

	// Build a map key from an id and tag.
	FDelegateKeyValueMapKey MakeKey(int ID, FName Tag)
	{
		FDelegateKeyValueMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Count a struct-to-string map by value and record Find StructStringValueB.
	UFUNCTION()
	int HandleStructStringValue(TMap<FDelegateKeyValueMapKey, FString> Items)
	{
		FString Found;
		StructStringValuePreserved = Items.Find(MakeKey(301, n"StructStringValueB"), Found) && Found == "StructStringValueB";
		return Items.Num();
	}

	// Count a const struct-to-string map as &in and record Find StructStringInB.
	UFUNCTION()
	int HandleStructStringIn(const TMap<FDelegateKeyValueMapKey, FString>&in Items)
	{
		FString Found;
		StructStringInPreserved = Items.Find(MakeKey(311, n"StructStringInB"), Found) && Found == "StructStringInB";
		return Items.Num() + 30;
	}

	// Fill an &out struct-to-string map with two keys.
	UFUNCTION()
	void HandleStructStringOut(TMap<FDelegateKeyValueMapKey, FString>&out Items)
	{
		Items.Add(MakeKey(320, n"StructStringOutA"), "StructStringOutA");
		Items.Add(MakeKey(321, n"StructStringOutB"), "StructStringOutB");
	}

	// Mutate an &inout struct-to-string map, rewriting key 330.
	UFUNCTION()
	int HandleStructStringInout(TMap<FDelegateKeyValueMapKey, FString>&inout Items)
	{
		FDelegateKeyValueMapKey Existing = MakeKey(330, n"StructStringInoutA");
		FString Found;
		if (Items.Find(Existing, Found))
		{
			Items.Add(Existing, "StructStringInoutMutated");
		}
		Items.Add(MakeKey(331, n"StructStringInoutB"), "StructStringInoutAdded");
		StructStringInoutResultItems = Items;
		FString Mutated;
		StructStringInoutPreserved = Items.Find(Existing, Mutated) && Mutated == "StructStringInoutMutated";
		return Items.Num() + 40;
	}

	// Return a struct-to-string map of two keys.
	UFUNCTION()
	TMap<FDelegateKeyValueMapKey, FString> HandleStructStringReturn()
	{
		TMap<FDelegateKeyValueMapKey, FString> Items;
		Items.Add(MakeKey(340, n"StructStringReturnA"), "StructStringReturnA");
		Items.Add(MakeKey(341, n"StructStringReturnB"), "StructStringReturnB");
		return Items;
	}

	// WorldStory: BeginPlay binds and executes the struct-string map delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StructStringValueSignal.BindUFunction(this, n"HandleStructStringValue");
		StructStringInSignal.BindUFunction(this, n"HandleStructStringIn");
		StructStringOutSignal.BindUFunction(this, n"HandleStructStringOut");
		StructStringInoutSignal.BindUFunction(this, n"HandleStructStringInout");
		StructStringReturnSignal.BindUFunction(this, n"HandleStructStringReturn");

		TMap<FDelegateKeyValueMapKey, FString> StructStringValueItems;
		StructStringValueItems.Add(MakeKey(300, n"StructStringValueA"), "StructStringValueA");
		StructStringValueItems.Add(MakeKey(301, n"StructStringValueB"), "StructStringValueB");
		StructStringValueResult = StructStringValueSignal.Execute(StructStringValueItems);

		TMap<FDelegateKeyValueMapKey, FString> StructStringInItems;
		StructStringInItems.Add(MakeKey(310, n"StructStringInA"), "StructStringInA");
		StructStringInItems.Add(MakeKey(311, n"StructStringInB"), "StructStringInB");
		StructStringInResult = StructStringInSignal.Execute(StructStringInItems);

		StructStringOutSignal.Execute(StructStringOutResult);
		FString StructStringOutFound;
		StructStringOutPreserved =
			StructStringOutResult.Find(MakeKey(321, n"StructStringOutB"), StructStringOutFound)
			&& StructStringOutFound == "StructStringOutB";

		StructStringInoutResultItems.Add(MakeKey(330, n"StructStringInoutA"), "StructStringInoutA");
		StructStringInoutResult = StructStringInoutSignal.Execute(StructStringInoutResultItems);

		StructStringReturnResult = StructStringReturnSignal.Execute();
		FString StructStringReturnFound;
		StructStringReturnPreserved =
			StructStringReturnResult.Find(MakeKey(341, n"StructStringReturnB"), StructStringReturnFound)
			&& StructStringReturnFound == "StructStringReturnB";
	}

	// Observe the default StructStringValueResult.
	UFUNCTION()
	int StructStringValueResultDefaultZero()
	{
		return StructStringValueResult;
	}

	// Observe empty struct-to-string map Num.
	UFUNCTION()
	int EmptyStringMapDefaultNum()
	{
		TMap<FDelegateKeyValueMapKey, FString> Items;
		return Items.Num();
	}

	// Observe Find of a zero key on an empty map.
	UFUNCTION()
	bool ZeroKeyMissingBoundary()
	{
		TMap<FDelegateKeyValueMapKey, FString> Items;
		FDelegateKeyValueMapKey Zero;
		FString Found;
		if (Items.Find(Zero, Found))
		{
			return false;
		}
		return Found.Len() == 0;
	}
}
/** @end */

/**
 * @begin multicast-basics
 * @summary Multicast IsBound, AddUFunction, Broadcast, and Clear. After BeginPlay, Counter is 4. Before BeginPlay, Counter is 0 and the event is unbound.
 * @topic BeginPlay, Deferred
 */
// A parameterless multicast event.
event void FCoverageMulticastBasicsSignal();

UCLASS()
class ACoverageMulticastBasicsActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	FCoverageMulticastBasicsSignal OnMulticast;

	// Walks IsBound, AddUFunction, Broadcast, and Clear.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (!OnMulticast.IsBound())
		{
			Counter = 1;
		}

		OnMulticast.AddUFunction(this, n"HandleMulticast");

		if (OnMulticast.IsBound())
		{
			Counter = 2;
		}

		OnMulticast.Broadcast();

		OnMulticast.Clear();
		if (!OnMulticast.IsBound())
		{
			Counter = 4;
		}
	}

	// Sets Counter to 3 when the broadcast runs.
	UFUNCTION()
	void HandleMulticast()
	{
		Counter = 3;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefaultZero()
	{
		return Counter;
	}

	// Observe that OnMulticast starts unbound.
	UFUNCTION()
	bool OnMulticastDefaultUnbound()
	{
		return !OnMulticast.IsBound();
	}
}
/** @end */

/**
 * @begin multicast-clear
 * @summary Multicast Clear drops every listener. After BeginPlay, Counter is 1111. Before BeginPlay, Counter is 0 and the event is unbound.
 * @topic BeginPlay, Deferred
 */
// A parameterless multicast event.
event void FCoverageMulticastClearSignal();

UCLASS()
class ACoverageMulticastClearActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	FCoverageMulticastClearSignal OnMulticast;

	// Adds three listeners, broadcasts, clears, and broadcasts again.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnMulticast.AddUFunction(this, n"Listener1");
		OnMulticast.AddUFunction(this, n"Listener2");
		OnMulticast.AddUFunction(this, n"Listener3");

		OnMulticast.Broadcast();

		OnMulticast.Clear();

		OnMulticast.Broadcast();

		if (!OnMulticast.IsBound())
		{
			Counter += 1000;
		}
	}

	// Adds 1 to Counter.
	UFUNCTION()
	void Listener1()
	{
		Counter += 1;
	}

	// Adds 10 to Counter.
	UFUNCTION()
	void Listener2()
	{
		Counter += 10;
	}

	// Adds 100 to Counter.
	UFUNCTION()
	void Listener3()
	{
		Counter += 100;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefaultZero()
	{
		return Counter;
	}

	// Observe that OnMulticast starts unbound.
	UFUNCTION()
	bool OnMulticastDefaultUnbound()
	{
		return !OnMulticast.IsBound();
	}
}
/** @end */

/**
 * @begin multicast-event-declaration-metadata
 * @summary Event declarations register multicast metadata. FCoverageMetadataEvent and FCoverageMetadataValueEvent are multicast; OnNoParam and OnValue are FMulticastDelegateProperty.
 * @topic Deferred
 */
// A parameterless multicast event.
event void FCoverageMetadataEvent();

// A multicast event carrying an int payload.
event void FCoverageMetadataValueEvent(int Value);

UCLASS()
class ACoverageMulticastMetadataActor : AActor
{
	UPROPERTY()
	FCoverageMetadataEvent OnNoParam;

	UPROPERTY()
	FCoverageMetadataValueEvent OnValue;

	// Observe that a default-constructed actor handle is non-null.
	UFUNCTION()
	bool DefaultNonNull()
	{
		ACoverageMulticastMetadataActor Actor;
		return Actor != nullptr;
	}

	// Observe that assigning nullptr yields a null handle.
	UFUNCTION()
	bool NullBoundary()
	{
		ACoverageMulticastMetadataActor Actor = nullptr;
		return Actor == nullptr;
	}
}
/** @end */

/**
 * @begin multicast-event-parameter-type-matrix
 * @summary Multicast event parameter type matrix. After BeginPlay, PrimitiveScore is 132 (7+100+25), TextResult Score_handled, NameResult ReadyTag, VectorValueResult (11,12,13), VectorRefResult (8,10,12), bObjectMatched true.
 * @topic BeginPlay, Deferred
 */
// A multicast of int, bool, and float.
event void FCoveragePrimitiveSignal(int Value, bool bEnabled, float Scale);

// A multicast of const string &in and name.
event void FCoverageTextSignal(const FString&in Text, FName Tag);

// A multicast of a vector by value.
event void FCoverageVectorValueSignal(FVector Location);

// A multicast of a const vector &in.
event void FCoverageVectorRefSignal(const FVector&in Direction);

// A multicast of an actor.
event void FCoverageObjectSignal(AActor ActorValue);

UCLASS()
class ACoverageMulticastParameterTypeMatrixActor : AActor
{
	UPROPERTY()
	int PrimitiveScore = 0;

	UPROPERTY()
	FString TextResult;

	UPROPERTY()
	FName NameResult;

	UPROPERTY()
	FVector VectorValueResult;

	UPROPERTY()
	FVector VectorRefResult;

	UPROPERTY()
	bool bObjectMatched = false;

	UPROPERTY()
	FCoveragePrimitiveSignal OnPrimitive;

	UPROPERTY()
	FCoverageTextSignal OnText;

	UPROPERTY()
	FCoverageVectorValueSignal OnVectorValue;

	UPROPERTY()
	FCoverageVectorRefSignal OnVectorRef;

	UPROPERTY()
	FCoverageObjectSignal OnObject;

	// WorldStory: BeginPlay binds handlers and broadcasts the type matrix.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnPrimitive.AddUFunction(this, n"HandlePrimitive");
		OnText.AddUFunction(this, n"HandleText");
		OnVectorValue.AddUFunction(this, n"HandleVectorValue");
		OnVectorRef.AddUFunction(this, n"HandleVectorRef");
		OnObject.AddUFunction(this, n"HandleObject");

		OnPrimitive.Broadcast(7, true, 2.5f);
		OnText.Broadcast("Score", n"ReadyTag");
		OnVectorValue.Broadcast(FVector(1.0, 2.0, 3.0));
		OnVectorRef.Broadcast(FVector(4.0, 5.0, 6.0));
		OnObject.Broadcast(this);
	}

	// Score Value plus 100 when enabled plus Scale*10.
	UFUNCTION()
	void HandlePrimitive(int Value, bool bEnabled, float Scale)
	{
		PrimitiveScore = Value;
		if (bEnabled)
		{
			PrimitiveScore += 100;
		}
		PrimitiveScore += int(Scale * 10.0);
	}

	// Write Text_handled and Tag.
	UFUNCTION()
	void HandleText(const FString&in Text, FName Tag)
	{
		TextResult = Text + "_handled";
		NameResult = Tag;
	}

	// Write Location plus (10,10,10).
	UFUNCTION()
	void HandleVectorValue(FVector Location)
	{
		VectorValueResult = Location + FVector(10.0, 10.0, 10.0);
	}

	// Write Direction * 2.
	UFUNCTION()
	void HandleVectorRef(const FVector&in Direction)
	{
		VectorRefResult = Direction * 2.0;
	}

	// Mark bObjectMatched when ActorValue is this.
	UFUNCTION()
	void HandleObject(AActor ActorValue)
	{
		bObjectMatched = ActorValue == this;
	}

	// Observe the default PrimitiveScore.
	UFUNCTION()
	int PrimitiveScoreDefaultZero()
	{
		return PrimitiveScore;
	}

	// Observe default TextResult and bObjectMatched.
	UFUNCTION()
	bool TextAndMatchDefaults()
	{
		if (TextResult.Len() != 0)
		{
			return false;
		}
		return !bObjectMatched;
	}

	// Observe that mutating a vector copy leaves the original.
	UFUNCTION()
	bool VectorCopyIndependence()
	{
		FVector Original = FVector(1.0, 2.0, 3.0);
		FVector Copy = Original;
		Copy = Copy + FVector(10.0, 10.0, 10.0);
		if (Original.X != 1.0)
		{
			return false;
		}
		return Copy.X == 11.0;
	}

	// Observe PrimitiveScore with bEnabled false and Scale 0.
	UFUNCTION()
	int PrimitiveFalseScaleBoundary()
	{
		int Score = 7;
		bool bEnabled = false;
		float Scale = 0.0f;
		if (bEnabled)
		{
			Score += 100;
		}
		Score += int(Scale * 10.0);
		return Score;
	}
}
/** @end */

/**
 * @begin multicast-mixed-u-function-listeners
 * @summary Mixed UFUNCTION listeners then a targeted Unbind. After BeginPlay, Counter is 21 (1+10, then Handler2 only +10). Before BeginPlay, Counter is 0 and the event is unbound.
 * @topic BeginPlay, Deferred
 */
// A parameterless multicast event.
event void FCoverageMixedUFunctionSignal();

UCLASS()
class ACoverageMulticastMixedUFunctionActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	FCoverageMixedUFunctionSignal OnMulticast;

	// Adds two handlers, broadcasts, unbinds Handler, and broadcasts again.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnMulticast.AddUFunction(this, n"Handler");
		OnMulticast.AddUFunction(this, n"Handler2");
		OnMulticast.Broadcast();

		OnMulticast.Unbind(this, n"Handler");
		OnMulticast.Broadcast();
	}

	// Adds 1 to Counter.
	UFUNCTION()
	void Handler()
	{
		Counter += 1;
	}

	// Adds 10 to Counter.
	UFUNCTION()
	void Handler2()
	{
		Counter += 10;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefaultZero()
	{
		return Counter;
	}

	// Observe that OnMulticast starts unbound.
	UFUNCTION()
	bool OnMulticastDefaultUnbound()
	{
		return !OnMulticast.IsBound();
	}
}
/** @end */

/**
 * @begin multicast-multiple-listeners
 * @summary Three multicast listeners run in add order. After BeginPlay, Counter is 111 and Result is "ABC". Before BeginPlay, Counter is 0 and Result is empty.
 * @topic BeginPlay, Deferred
 */
// A parameterless multicast event.
event void FCoverageMulticastMultipleSignal();

UCLASS()
class ACoverageMulticastMultipleActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	FString Result;

	UPROPERTY()
	FCoverageMulticastMultipleSignal OnMulticast;

	// Adds three listeners and broadcasts once.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnMulticast.AddUFunction(this, n"Listener1");
		OnMulticast.AddUFunction(this, n"Listener2");
		OnMulticast.AddUFunction(this, n"Listener3");

		OnMulticast.Broadcast();
	}

	// Adds 1 and appends A.
	UFUNCTION()
	void Listener1()
	{
		Counter += 1;
		Result += "A";
	}

	// Adds 10 and appends B.
	UFUNCTION()
	void Listener2()
	{
		Counter += 10;
		Result += "B";
	}

	// Adds 100 and appends C.
	UFUNCTION()
	void Listener3()
	{
		Counter += 100;
		Result += "C";
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefaultZero()
	{
		return Counter;
	}

	// Observe that Result starts empty.
	UFUNCTION()
	bool ResultDefaultEmpty()
	{
		return Result.Len() == 0;
	}

	// Observe that appending to a copy leaves the original string.
	UFUNCTION()
	bool StringCopyIndependence()
	{
		FString Original = "ABC";
		FString Copy = Original;
		Copy += "X";
		if (Original != "ABC")
		{
			return false;
		}
		return Copy == "ABCX";
	}
}
/** @end */

/**
 * @begin multicast-parameters
 * @summary Multicast broadcasts of int and FString payloads. After BeginPlay, IntSum is 190 and ConcatenatedString is "TestTest".
 * @topic BeginPlay, Deferred
 */
// A multicast that takes one int.
event void FCoverageMcIntSignal(int Value);

// A multicast that takes an int and an FString.
event void FCoverageMcIntStringSignal(int IntValue, FString StringValue);

UCLASS()
class ACoverageMulticastParamsActor : AActor
{
	UPROPERTY()
	int IntSum = 0;

	UPROPERTY()
	FString ConcatenatedString;

	UPROPERTY()
	FCoverageMcIntSignal OnIntMulticast;

	UPROPERTY()
	FCoverageMcIntStringSignal OnIntStringMulticast;

	// Binds two int listeners and two int/string listeners, then broadcasts.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// One parameter
		OnIntMulticast.AddUFunction(this, n"HandleInt1");
		OnIntMulticast.AddUFunction(this, n"HandleInt2");
		OnIntMulticast.Broadcast(50);

		// Two parameters
		OnIntStringMulticast.AddUFunction(this, n"HandleIntString1");
		OnIntStringMulticast.AddUFunction(this, n"HandleIntString2");
		OnIntStringMulticast.Broadcast(10, "Test");
	}

	// Adds Value to IntSum.
	UFUNCTION()
	void HandleInt1(int Value)
	{
		IntSum += Value;
	}

	// Adds Value * 2 to IntSum.
	UFUNCTION()
	void HandleInt2(int Value)
	{
		IntSum += Value * 2;
	}

	// Adds IntValue and appends StringValue.
	UFUNCTION()
	void HandleIntString1(int IntValue, FString StringValue)
	{
		IntSum += IntValue;
		ConcatenatedString += StringValue;
	}

	// Adds IntValue * 3 and appends StringValue.
	UFUNCTION()
	void HandleIntString2(int IntValue, FString StringValue)
	{
		IntSum += IntValue * 3;
		ConcatenatedString += StringValue;
	}

	// Observe the default IntSum.
	UFUNCTION()
	int IntSumDefaultZero()
	{
		return IntSum;
	}

	// Observe that ConcatenatedString starts empty.
	UFUNCTION()
	bool ConcatenatedStringDefaultEmpty()
	{
		return ConcatenatedString.Len() == 0;
	}

	// Observe that appending to a copy leaves the original "Test".
	UFUNCTION()
	bool StringCopyIndependence()
	{
		FString Original = "Test";
		FString Copy = Original;
		Copy += "Test";
		if (Original != "Test")
		{
			return false;
		}
		return Copy == "TestTest";
	}
}
/** @end */

/**
 * @begin multicast-remove-all
 * @summary Unbind removes one (object, function) pair. After BeginPlay, Counter is 201 (Handler once plus OtherHandler twice; AddUFunction is unique). Before BeginPlay, Counter is 0 and the event is unbound.
 * @topic BeginPlay, Deferred
 */
// A parameterless multicast event.
event void FCoverageMulticastRemoveAllSignal();

UCLASS()
class ACoverageMulticastRemoveAllActor : AActor
{
	UPROPERTY()
	int Counter = 0;

	UPROPERTY()
	FCoverageMulticastRemoveAllSignal OnMulticast;

	// Adds Handler uniquely, adds OtherHandler, broadcasts, unbinds Handler, and broadcasts again.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnMulticast.AddUFunction(this, n"Handler");
		OnMulticast.AddUFunction(this, n"Handler");
		OnMulticast.AddUFunction(this, n"Handler");

		OnMulticast.AddUFunction(this, n"OtherHandler");

		OnMulticast.Broadcast();

		OnMulticast.Unbind(this, n"Handler");

		OnMulticast.Broadcast();
	}

	// Adds 1 to Counter.
	UFUNCTION()
	void Handler()
	{
		Counter += 1;
	}

	// Adds 100 to Counter.
	UFUNCTION()
	void OtherHandler()
	{
		Counter += 100;
	}

	// Observe the pre-BeginPlay Counter.
	UFUNCTION()
	int CounterDefaultZero()
	{
		return Counter;
	}

	// Observe that OnMulticast starts unbound.
	UFUNCTION()
	bool OnMulticastDefaultUnbound()
	{
		return !OnMulticast.IsBound();
	}
}
/** @end */

/**
 * @begin multicast-unbind-object-removes-target-listeners
 * @summary UnbindObject removes every listener on the target. After BeginPlay, WasBoundBeforeUnbind is true, WasBoundAfterUnbind is false, and CountA/B/C are each 1 because the second broadcast is a no-op.
 * @topic BeginPlay, Deferred
 */
// A parameterless multicast event.
event void FCoverageUnbindObjectSignal();

UCLASS()
class ACoverageMulticastUnbindObjectActor : AActor
{
	UPROPERTY()
	int CountA = 0;

	UPROPERTY()
	int CountB = 0;

	UPROPERTY()
	int CountC = 0;

	UPROPERTY()
	bool WasBoundBeforeUnbind = false;

	UPROPERTY()
	bool WasBoundAfterUnbind = true;

	UPROPERTY()
	FCoverageUnbindObjectSignal OnSignal;

	// Adds three handlers, broadcasts, UnbindObject, then broadcasts again.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnSignal.AddUFunction(this, n"HandlerA");
		OnSignal.AddUFunction(this, n"HandlerB");
		OnSignal.AddUFunction(this, n"HandlerC");
		WasBoundBeforeUnbind = OnSignal.IsBound();

		OnSignal.Broadcast();
		OnSignal.UnbindObject(this);
		WasBoundAfterUnbind = OnSignal.IsBound();
		OnSignal.Broadcast();
	}

	// Increments CountA.
	UFUNCTION()
	void HandlerA()
	{
		CountA += 1;
	}

	// Increments CountB.
	UFUNCTION()
	void HandlerB()
	{
		CountB += 1;
	}

	// Increments CountC.
	UFUNCTION()
	void HandlerC()
	{
		CountC += 1;
	}

	// Observe the default handler counts.
	UFUNCTION()
	int CountsDefaultZero()
	{
		return CountA + CountB + CountC;
	}

	// Observe the declared bound-flag defaults.
	UFUNCTION()
	bool BoundFlagsDefaults()
	{
		if (WasBoundBeforeUnbind)
		{
			return false;
		}
		return WasBoundAfterUnbind;
	}
}
/** @end */

/**
 * @begin multiple-subscribers
 * @summary Two multicast subscribers both fire on each Broadcast. C++ executes RunMultiSubTest, so that name is part of the contract and is kept verbatim.
 * @topic Deferred
 */
// Multicast tick event used by the multi-subscriber test.
event void FOnTick();

UCLASS()
class ATestDelegateMultiSub : AActor
{
	UPROPERTY()
	FOnTick OnTick;

	UPROPERTY()
	int CountA = 0;

	UPROPERTY()
	int CountB = 0;

	// Increment CountA when the multicast fires.
	UFUNCTION()
	void HandlerA()
	{
		CountA += 1;
	}

	// Increment CountB when the multicast fires.
	UFUNCTION()
	void HandlerB()
	{
		CountB += 1;
	}

	// Bind two handlers and broadcast twice. Counts must be 1 then 2.
	UFUNCTION()
	int RunMultiSubTest()
	{
		OnTick.AddUFunction(this, n"HandlerA");
		OnTick.AddUFunction(this, n"HandlerB");

		OnTick.Broadcast();

		if (CountA != 1)
		{
			return 10;
		}
		if (CountB != 1)
		{
			return 20;
		}

		OnTick.Broadcast();
		if (CountA != 2)
		{
			return 30;
		}
		if (CountB != 2)
		{
			return 40;
		}

		return 1;
	}

	// Observe that RunMultiSubTest returns success.
	UFUNCTION()
	int Nominal()
	{
		return RunMultiSubTest();
	}

	// Observe that an untouched actor has both counts at 0.
	UFUNCTION()
	int DefaultEmpty()
	{
		return CountA + CountB;
	}
}
/** @end */

/**
 * @begin net-multicast-declaration-compiles
 * @summary A NetMulticast RPC declaration. The class compiles and MulticastBroadcastEvent carries FUNC_Net, FUNC_NetMulticast, and FUNC_NetReliable. An empty multicast body is a no-op.
 * @topic Deferred
 */
UCLASS()
class AMulticastRPCTestActor : AActor
{
	default SetReplicates(true);

	// A reliable NetMulticast RPC with an empty body.
	UFUNCTION(NetMulticast)
	void MulticastBroadcastEvent()
	{
	}

	// Observe a local construct of the actor.
	UFUNCTION()
	void LocalConstruct()
	{
		AMulticastRPCTestActor Actor;
	}

	// Observe that calling the empty multicast body is a no-op.
	UFUNCTION()
	void EmptyCallIsNoOp()
	{
		MulticastBroadcastEvent();
	}

	// Observe that a second local handle stays distinct after a multicast on this.
	UFUNCTION()
	bool TwoLocalsIndependent()
	{
		AMulticastRPCTestActor Second;
		MulticastBroadcastEvent();
		if (this == nullptr)
		{
			return false;
		}
		if (Second == nullptr)
		{
			return false;
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin script-delegate-reflects-u-delegate-function
 * @summary A script delegate materializes a UDelegateFunction. FCoverageMacroSignal is single-cast; Signal is an FDelegateProperty whose signature exposes int Value.
 * @topic Deferred
 */
// A unicast that carries an int payload.
delegate void FCoverageMacroSignal(int Value);

UCLASS()
class ACoverageMacrosDelegateActor : AActor
{
	UPROPERTY()
	FCoverageMacroSignal Signal;

	// Observe that a default-constructed actor handle is non-null.
	UFUNCTION()
	bool DefaultNonNull()
	{
		ACoverageMacrosDelegateActor Actor;
		return Actor != nullptr;
	}

	// Observe that assigning nullptr yields a null handle.
	UFUNCTION()
	bool NullBoundary()
	{
		ACoverageMacrosDelegateActor Actor = nullptr;
		return Actor == nullptr;
	}
}
/** @end */

/**
 * @begin signature-mismatch-does-not-invoke
 * @summary C++ compiles this harness then binds a mismatched native. TriggerHealthChanged with a zero-arg native does not set bNativeFlag. This is a runtime signature mismatch, not a compile-fail.
 * @topic Deferred
 */
// A unicast that reports health and a label.
delegate void FOnHealthChanged(int32 NewHealth, const FString&in Label);

UCLASS()
class ATestDelegateUnicastSigMismatch : AActor
{
	UPROPERTY()
	FOnHealthChanged OnHealthChanged;

	// Executes OnHealthChanged when it is bound.
	UFUNCTION()
	void TriggerHealthChanged(int32 NewHealth, const FString&in Label)
	{
		if (OnHealthChanged.IsBound())
		{
			OnHealthChanged.Execute(NewHealth, Label);
		}
	}

	// Observe that OnHealthChanged starts unbound.
	UFUNCTION()
	bool DefaultUnbound()
	{
		return !OnHealthChanged.IsBound();
	}

	// Observe that triggering an unbound mismatch harness is a no-op.
	UFUNCTION()
	void UnboundTriggerIsNoOp()
	{
		TriggerHealthChanged(91, "UnicastMismatch");
		TriggerHealthChanged(0, "");
	}

	// Observe that triggering this leaves Second unbound.
	UFUNCTION()
	bool TwoLocalsIndependent(ATestDelegateUnicastSigMismatch Second)
	{
		if (Second is null)
		{
			throw("SignatureMismatchDoesNotInvoke setup: required Second is null");
		}
		TriggerHealthChanged(91, "UnicastMismatch");
		if (OnHealthChanged.IsBound())
		{
			return false;
		}
		return !Second.OnHealthChanged.IsBound();
	}
}
/** @end */

/**
 * @begin signature-mismatch-does-not-invoke-multicast
 * @summary C++ compiles this multicast harness then binds a mismatched native. TriggerDamaged with a zero-arg native does not set bNativeFlag. This is a runtime signature mismatch, not a compile-fail.
 * @topic Deferred
 */
// A multicast event that reports health and a label.
event void FOnDamaged(int32 NewHealth, const FString&in Label);

UCLASS()
class ATestDelegateMulticastSigMismatch : AActor
{
	UPROPERTY()
	FOnDamaged OnDamaged;

	// Broadcasts OnDamaged.
	UFUNCTION()
	void TriggerDamaged(int32 NewHealth, const FString&in Label)
	{
		OnDamaged.Broadcast(NewHealth, Label);
	}

	// Observe that OnDamaged starts unbound.
	UFUNCTION()
	bool DefaultUnbound()
	{
		return !OnDamaged.IsBound();
	}

	// Observe that broadcasting on an unbound mismatch harness is a no-op.
	UFUNCTION()
	void UnboundBroadcastIsNoOp()
	{
		TriggerDamaged(0, "");
		TriggerDamaged(91, "MulticastMismatch");
	}

	// Observe that broadcasting on this leaves Second unbound.
	UFUNCTION()
	bool TwoLocalsIndependent(ATestDelegateMulticastSigMismatch Second)
	{
		if (Second is null)
		{
			throw("SignatureMismatchDoesNotInvokeMulticast setup: required Second is null");
		}
		TriggerDamaged(91, "MulticastMismatch");
		if (OnDamaged.IsBound())
		{
			return false;
		}
		return !Second.OnDamaged.IsBound();
	}
}
/** @end */

/**
 * @begin u-class-delegate-container-payload-member-matrix
 * @summary TArray/TMap/TSet payloads through delegates. After BeginPlay, ComputeValueCount/VectorCount/ScoreCount/TagCount 2, bComputeHasReadyTag true, ComputeResult 129 (5+6+1+2+7+8+100), SignalValueCount 2, SignalScoreCount 2.
 * @topic BeginPlay, Deferred
 */
// A unicast of array/map/set payloads that returns int.
delegate int FUClassPropertyContainerComputeDelegate(TArray<int> Values, TArray<FVector> Vectors, TMap<FString, int> Scores, TSet<FName> Tags);

// A multicast of array and map payloads.
event void FUClassPropertyContainerEvent(TArray<int> Values, TMap<FName, int> Scores);

UCLASS()
class ACoverageUClassDelegateContainerPayloadActor : AActor
{
	UPROPERTY()
	FUClassPropertyContainerComputeDelegate OnContainerCompute;

	UPROPERTY()
	FUClassPropertyContainerEvent OnContainerSignal;

	UPROPERTY()
	bool bContainerComputeBound = false;

	UPROPERTY()
	bool bContainerSignalBound = false;

	UPROPERTY()
	int ComputeValueCount = 0;

	UPROPERTY()
	int ComputeVectorCount = 0;

	UPROPERTY()
	int ComputeScoreCount = 0;

	UPROPERTY()
	int ComputeTagCount = 0;

	UPROPERTY()
	bool bComputeHasReadyTag = false;

	UPROPERTY()
	int ComputeResult = 0;

	UPROPERTY()
	int SignalValueCount = 0;

	UPROPERTY()
	int SignalScoreCount = 0;

	UPROPERTY()
	int SignalScoreValue = 0;

	UPROPERTY()
	int SignalTotal = 0;

	// WorldStory: BeginPlay binds and executes/broadcasts container payloads.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TArray<int> Values;
		Values.Add(5);
		Values.Add(6);

		TArray<FVector> Vectors;
		Vectors.Add(FVector(1, 0, 0));
		Vectors.Add(FVector(0, 2, 0));

		TMap<FString, int> Scores;
		Scores.Add("Alpha", 7);
		Scores.Add("Beta", 8);

		TSet<FName> Tags;
		Tags.Add(n"Ready");
		Tags.Add(n"Live");

		OnContainerCompute.BindUFunction(this, n"HandleContainerCompute");
		bContainerComputeBound = OnContainerCompute.IsBound();
		ComputeResult = OnContainerCompute.Execute(Values, Vectors, Scores, Tags);

		TMap<FName, int> SignalScores;
		SignalScores.Add(n"First", 13);
		SignalScores.Add(n"Second", 17);

		OnContainerSignal.AddUFunction(this, n"HandleContainerSignal");
		bContainerSignalBound = OnContainerSignal.IsBound();
		OnContainerSignal.Broadcast(Values, SignalScores);
	}

	// Score array/map/set payloads and record Ready.
	UFUNCTION()
	int HandleContainerCompute(TArray<int> Values, TArray<FVector> Vectors, TMap<FString, int> Scores, TSet<FName> Tags)
	{
		ComputeValueCount = Values.Num();
		ComputeVectorCount = Vectors.Num();
		ComputeScoreCount = Scores.Num();
		ComputeTagCount = Tags.Num();
		bComputeHasReadyTag = Tags.Contains(n"Ready");

		int AlphaScore = 0;
		int BetaScore = 0;
		Scores.Find("Alpha", AlphaScore);
		Scores.Find("Beta", BetaScore);

		return Values[0] + Values[1] + int(Vectors[0].X) + int(Vectors[1].Y) + AlphaScore + BetaScore + (bComputeHasReadyTag ? 100 : 0);
	}

	// Score array and map payloads into SignalTotal.
	UFUNCTION()
	void HandleContainerSignal(TArray<int> Values, TMap<FName, int> Scores)
	{
		SignalValueCount = Values.Num();
		SignalScoreCount = Scores.Num();
		Scores.Find(n"Second", SignalScoreValue);
		SignalTotal = Values[0] + Values[1] + SignalScoreValue;
	}

	// Observe empty container Num sums.
	UFUNCTION()
	int EmptyContainersDefaultNum()
	{
		TArray<int> Values;
		TArray<FVector> Vectors;
		TMap<FString, int> Scores;
		TSet<FName> Tags;
		return Values.Num() + Vectors.Num() + Scores.Num() + Tags.Num();
	}

	// Observe the default ComputeResult.
	UFUNCTION()
	int ComputeResultDefaultZero()
	{
		return ComputeResult;
	}

	// Observe that mutating an array copy leaves the original.
	UFUNCTION()
	bool ArrayCopyIndependence()
	{
		TArray<int> Original;
		Original.Add(5);
		TArray<int> Copy = Original;
		Copy.Add(6);
		if (Original.Num() != 1)
		{
			return false;
		}
		return Copy.Num() == 2;
	}

	// Observe that an empty set does not contain Ready.
	UFUNCTION()
	bool EmptySetMissingReadyTag()
	{
		TSet<FName> Tags;
		return !Tags.Contains(n"Ready");
	}
}
/** @end */

/**
 * @begin u-class-delegate-member-matrix
 * @summary UCLASS single-cast and multicast member delegates. After BeginPlay, bComputeBound true, ComputeInput 5, ComputeResult 42, bPlainSignalBound true, PlainSignalCount 2, bSignalBound true, SignalCountA 3, SignalCountB 30.
 * @topic BeginPlay, Deferred
 */
// A unicast that computes from an int.
delegate int FUClassPropertyComputeDelegate(int Value);

// A multicast that signals an int.
event void FUClassPropertySignalEvent(int Value);

UCLASS()
class ACoverageUClassDelegateMemberActor : AActor
{
	UPROPERTY()
	FUClassPropertyComputeDelegate OnCompute;

	UPROPERTY()
	FUClassPropertySignalEvent OnPlainSignal;

	UPROPERTY()
	FUClassPropertySignalEvent OnSignal;

	UPROPERTY()
	FUClassPropertySignalEvent OnCallableSignal;

	UPROPERTY()
	bool bComputeBound = false;

	UPROPERTY()
	bool bPlainSignalBound = false;

	UPROPERTY()
	bool bSignalBound = false;

	UPROPERTY()
	bool bCallableSignalBound = false;

	UPROPERTY()
	int ComputeInput = 0;

	UPROPERTY()
	int ComputeResult = 0;

	UPROPERTY()
	int PlainSignalCount = 0;

	UPROPERTY()
	int SignalCountA = 0;

	UPROPERTY()
	int SignalCountB = 0;

	UPROPERTY()
	int SignalTotal = 0;

	UPROPERTY()
	int CallableSignalCount = 0;

	// WorldStory: BeginPlay binds compute and signal members and broadcasts.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnCompute.BindUFunction(this, n"HandleCompute");
		bComputeBound = OnCompute.IsBound();
		ComputeResult = OnCompute.Execute(5);

		OnPlainSignal.AddUFunction(this, n"HandlePlainSignal");
		bPlainSignalBound = OnPlainSignal.IsBound();
		OnPlainSignal.Broadcast(2);

		OnSignal.AddUFunction(this, n"HandleSignalA");
		OnSignal.AddUFunction(this, n"HandleSignalB");
		bSignalBound = OnSignal.IsBound();
		OnSignal.Broadcast(3);
		SignalTotal = SignalCountA + SignalCountB;

		OnCallableSignal.AddUFunction(this, n"HandleCallableSignal");
		bCallableSignalBound = OnCallableSignal.IsBound();
		OnCallableSignal.Broadcast(4);
	}

	// Store ComputeInput and return Value + 37.
	UFUNCTION()
	int HandleCompute(int Value)
	{
		ComputeInput = Value;
		return Value + 37;
	}

	// Add Value to SignalCountA.
	UFUNCTION()
	void HandleSignalA(int Value)
	{
		SignalCountA += Value;
	}

	// Add Value to PlainSignalCount.
	UFUNCTION()
	void HandlePlainSignal(int Value)
	{
		PlainSignalCount += Value;
	}

	// Add Value * 10 to SignalCountB.
	UFUNCTION()
	void HandleSignalB(int Value)
	{
		SignalCountB += Value * 10;
	}

	// Add Value * 100 to CallableSignalCount.
	UFUNCTION()
	void HandleCallableSignal(int Value)
	{
		CallableSignalCount += Value * 100;
	}

	// Observe the default ComputeResult.
	UFUNCTION()
	int ComputeResultDefaultZero()
	{
		return ComputeResult;
	}

	// Observe default bound flags.
	UFUNCTION()
	bool BoundFlagsDefaultFalse()
	{
		if (bComputeBound)
		{
			return false;
		}
		if (bPlainSignalBound)
		{
			return false;
		}
		if (bSignalBound)
		{
			return false;
		}
		return !bCallableSignalBound;
	}

	// Observe HandleCompute of 0.
	UFUNCTION()
	int ComputeZeroBoundary()
	{
		return 0 + 37;
	}
}
/** @end */

/**
 * @begin u-class-delegate-parameter-member-matrix
 * @summary Delegate members passed by value and const-ref. After BeginPlay, ValueParameterResult 25 (11+"ValueParameter".Len()), ConstRefParameterResult 34, CopiedCallbackResult 25, HandlerInputTotal 39, LastHandlerLabel.
 * @topic BeginPlay, Deferred
 */
// A unicast that computes from a value and a label.
delegate int FUClassPropertyDelegateParameterCallback(int Value, FString Label);

UCLASS()
class ACoverageUClassDelegateParameterActor : AActor
{
	UPROPERTY()
	FUClassPropertyDelegateParameterCallback StoredCallback;

	UPROPERTY()
	FUClassPropertyDelegateParameterCallback CopiedCallback;

	UPROPERTY()
	int ValueParameterResult = 0;

	UPROPERTY()
	int ConstRefParameterResult = 0;

	UPROPERTY()
	int CopiedCallbackResult = 0;

	UPROPERTY()
	int HandlerInputTotal = 0;

	UPROPERTY()
	FString LastHandlerLabel;

	// WorldStory: BeginPlay binds StoredCallback, copies it, and consumes by value and const-ref.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StoredCallback.BindUFunction(this, n"HandleCallback");
		CopiedCallback = StoredCallback;
		ValueParameterResult = ConsumeCallbackByValue(StoredCallback);
		ConstRefParameterResult = ConsumeCallbackByConstRef(StoredCallback);
		CopiedCallbackResult = ConsumeCallbackByValue(CopiedCallback);
	}

	// Execute Callback with 11 / ValueParameter, or -1 when unbound.
	UFUNCTION(BlueprintCallable)
	int ConsumeCallbackByValue(FUClassPropertyDelegateParameterCallback Callback)
	{
		if (!Callback.IsBound())
		{
			return -1;
		}

		return Callback.Execute(11, "ValueParameter");
	}

	// Execute Callback with 17 / ConstRefParameter, or -2 when unbound.
	UFUNCTION(BlueprintCallable)
	int ConsumeCallbackByConstRef(const FUClassPropertyDelegateParameterCallback&in Callback)
	{
		if (!Callback.IsBound())
		{
			return -2;
		}

		return Callback.Execute(17, "ConstRefParameter");
	}

	// Consume an unbound callback by value.
	UFUNCTION(BlueprintCallable)
	int ExerciseUnboundCallback()
	{
		FUClassPropertyDelegateParameterCallback EmptyCallback;
		return ConsumeCallbackByValue(EmptyCallback);
	}

	// Add Value to HandlerInputTotal and return Value + Label.Len().
	UFUNCTION()
	int HandleCallback(int Value, FString Label)
	{
		HandlerInputTotal += Value;
		LastHandlerLabel = Label;
		return Value + Label.Len();
	}

	// Observe the default ValueParameterResult.
	UFUNCTION()
	int ValueParameterResultDefaultZero()
	{
		return ValueParameterResult;
	}

	// Observe the default LastHandlerLabel.
	UFUNCTION()
	bool LastHandlerLabelDefaultEmpty()
	{
		return LastHandlerLabel.Len() == 0;
	}

	// Observe an unbound empty callback.
	UFUNCTION()
	int UnboundCallbackEmptyBoundary()
	{
		FUClassPropertyDelegateParameterCallback EmptyCallback;
		if (!EmptyCallback.IsBound())
		{
			return -1;
		}
		return 0;
	}

	// Observe that mutating a string copy leaves the original.
	UFUNCTION()
	bool StringCopyIndependence()
	{
		FString Original = "ValueParameter";
		FString Copy = Original;
		Copy = "ConstRefParameter";
		if (Original != "ValueParameter")
		{
			return false;
		}
		return Copy == "ConstRefParameter";
	}
}
/** @end */

/**
 * @begin u-class-delegate-return-member-matrix
 * @summary UCLASS delegate members returning typed values. After BeginPlay, bBoolReturnValue true, IntReturnInput 12, IntReturnValue 36, FloatReturnInput 2.0, FloatReturnValue 2.75, StringReturnValue UClassDelegateString.
 * @topic BeginPlay, Deferred
 */
// A unicast that returns bool.
delegate bool FUClassPropertyBoolReturnDelegate();

// A unicast that returns int from a value.
delegate int FUClassPropertyIntReturnDelegate(int Value);

// A unicast that returns float from a value.
delegate float FUClassPropertyFloatReturnDelegate(float Value);

// A unicast that returns a string.
delegate FString FUClassPropertyStringReturnDelegate();

// A unicast that returns a vector.
delegate FVector FUClassPropertyVectorReturnDelegate();

UCLASS()
class ACoverageUClassDelegateReturnActor : AActor
{
	UPROPERTY()
	FUClassPropertyBoolReturnDelegate BoolReturn;

	UPROPERTY()
	FUClassPropertyIntReturnDelegate IntReturn;

	UPROPERTY()
	FUClassPropertyFloatReturnDelegate FloatReturn;

	UPROPERTY()
	FUClassPropertyStringReturnDelegate StringReturn;

	UPROPERTY()
	FUClassPropertyVectorReturnDelegate VectorReturn;

	UPROPERTY()
	bool bBoolReturnBound = false;

	UPROPERTY()
	bool bBoolReturnValue = false;

	UPROPERTY()
	bool bIntReturnBound = false;

	UPROPERTY()
	int IntReturnInput = 0;

	UPROPERTY()
	int IntReturnValue = 0;

	UPROPERTY()
	bool bFloatReturnBound = false;

	UPROPERTY()
	float FloatReturnInput = 0.0f;

	UPROPERTY()
	float FloatReturnValue = 0.0f;

	UPROPERTY()
	bool bStringReturnBound = false;

	UPROPERTY()
	FString StringReturnValue;

	UPROPERTY()
	bool bVectorReturnBound = false;

	UPROPERTY()
	FVector VectorReturnValue;

	// WorldStory: BeginPlay binds and executes typed return delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BoolReturn.BindUFunction(this, n"HandleBoolReturn");
		bBoolReturnBound = BoolReturn.IsBound();
		bBoolReturnValue = BoolReturn.Execute();

		IntReturn.BindUFunction(this, n"HandleIntReturn");
		bIntReturnBound = IntReturn.IsBound();
		IntReturnValue = IntReturn.Execute(12);

		FloatReturn.BindUFunction(this, n"HandleFloatReturn");
		bFloatReturnBound = FloatReturn.IsBound();
		FloatReturnValue = FloatReturn.Execute(2.0f);

		StringReturn.BindUFunction(this, n"HandleStringReturn");
		bStringReturnBound = StringReturn.IsBound();
		StringReturnValue = StringReturn.Execute();

		VectorReturn.BindUFunction(this, n"HandleVectorReturn");
		bVectorReturnBound = VectorReturn.IsBound();
		VectorReturnValue = VectorReturn.Execute();
	}

	// Return true.
	UFUNCTION()
	bool HandleBoolReturn()
	{
		return true;
	}

	// Store IntReturnInput and return Value * 3.
	UFUNCTION()
	int HandleIntReturn(int Value)
	{
		IntReturnInput = Value;
		return Value * 3;
	}

	// Store FloatReturnInput and return Value + 0.75.
	UFUNCTION()
	float HandleFloatReturn(float Value)
	{
		FloatReturnInput = Value;
		return Value + 0.75f;
	}

	// Return UClassDelegateString.
	UFUNCTION()
	FString HandleStringReturn()
	{
		return "UClassDelegateString";
	}

	// Return (7,8,9).
	UFUNCTION()
	FVector HandleVectorReturn()
	{
		return FVector(7.0f, 8.0f, 9.0f);
	}

	// Observe the default bBoolReturnValue.
	UFUNCTION()
	bool BoolReturnValueDefaultFalse()
	{
		return !bBoolReturnValue;
	}

	// Observe the default IntReturnValue.
	UFUNCTION()
	int IntReturnValueDefaultZero()
	{
		return IntReturnValue;
	}

	// Observe the default StringReturnValue.
	UFUNCTION()
	bool StringReturnValueDefaultEmpty()
	{
		return StringReturnValue.Len() == 0;
	}

	// Observe the default VectorReturnValue.
	UFUNCTION()
	FVector VectorReturnValueDefaultZero()
	{
		return VectorReturnValue;
	}

	// Observe that mutating a vector copy leaves the original.
	UFUNCTION()
	bool VectorCopyIndependence()
	{
		FVector Original = FVector(7.0f, 8.0f, 9.0f);
		FVector Copy = Original;
		Copy = FVector(0.0f, 0.0f, 0.0f);
		if (Original.X != 7.0f)
		{
			return false;
		}
		return Copy.X == 0.0f;
	}
}
/** @end */

/**
 * @begin u-class-delegate-struct-payload-member-matrix
 * @summary USTRUCT payload through compute and multicast. After BeginPlay, bPayloadComputeBound true, ComputePayloadValue 19, Bonus 23, Tag Compute, ComputePayloadResult 42; signal Value 29 Bonus 31 Tag Signal Result 60. Default.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FUClassPropertyDelegatePayload
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	int Bonus = 0;

	UPROPERTY()
	FName Tag;
}

// A unicast that computes from a struct payload.
delegate int FUClassPropertyPayloadComputeDelegate(FUClassPropertyDelegatePayload Payload);

// A multicast that signals a struct payload.
event void FUClassPropertyPayloadEvent(FUClassPropertyDelegatePayload Payload);

UCLASS()
class ACoverageUClassDelegateStructPayloadActor : AActor
{
	UPROPERTY()
	FUClassPropertyPayloadComputeDelegate OnPayloadCompute;

	UPROPERTY()
	FUClassPropertyPayloadEvent OnPayloadSignal;

	UPROPERTY()
	bool bPayloadComputeBound = false;

	UPROPERTY()
	bool bPayloadSignalBound = false;

	UPROPERTY()
	int ComputePayloadValue = 0;

	UPROPERTY()
	int ComputePayloadBonus = 0;

	UPROPERTY()
	FName ComputePayloadTag;

	UPROPERTY()
	int ComputePayloadResult = 0;

	UPROPERTY()
	int SignalPayloadValue = 0;

	UPROPERTY()
	int SignalPayloadBonus = 0;

	UPROPERTY()
	FName SignalPayloadTag;

	UPROPERTY()
	int SignalPayloadResult = 0;

	// Build a payload from value, bonus, and tag.
	FUClassPropertyDelegatePayload MakePayload(int Value, int Bonus, FName Tag)
	{
		FUClassPropertyDelegatePayload Payload;
		Payload.Value = Value;
		Payload.Bonus = Bonus;
		Payload.Tag = Tag;
		return Payload;
	}

	// WorldStory: BeginPlay binds and executes/broadcasts struct payloads.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnPayloadCompute.BindUFunction(this, n"HandlePayloadCompute");
		bPayloadComputeBound = OnPayloadCompute.IsBound();
		ComputePayloadResult = OnPayloadCompute.Execute(MakePayload(19, 23, n"Compute"));

		OnPayloadSignal.AddUFunction(this, n"HandlePayloadSignal");
		bPayloadSignalBound = OnPayloadSignal.IsBound();
		OnPayloadSignal.Broadcast(MakePayload(29, 31, n"Signal"));
	}

	// Store compute payload fields and return Value + Bonus.
	UFUNCTION()
	int HandlePayloadCompute(FUClassPropertyDelegatePayload Payload)
	{
		ComputePayloadValue = Payload.Value;
		ComputePayloadBonus = Payload.Bonus;
		ComputePayloadTag = Payload.Tag;
		return Payload.Value + Payload.Bonus;
	}

	// Store signal payload fields and write SignalPayloadResult.
	UFUNCTION()
	void HandlePayloadSignal(FUClassPropertyDelegatePayload Payload)
	{
		SignalPayloadValue = Payload.Value;
		SignalPayloadBonus = Payload.Bonus;
		SignalPayloadTag = Payload.Tag;
		SignalPayloadResult = Payload.Value + Payload.Bonus;
	}

	// Observe a default payload Value + Bonus.
	UFUNCTION()
	int PayloadDefaultZero()
	{
		FUClassPropertyDelegatePayload Payload;
		return Payload.Value + Payload.Bonus;
	}

	// Observe the default ComputePayloadResult.
	UFUNCTION()
	int ComputePayloadResultDefaultZero()
	{
		return ComputePayloadResult;
	}

	// Observe that mutating a payload copy leaves the original.
	UFUNCTION()
	bool PayloadCopyIndependence()
	{
		FUClassPropertyDelegatePayload Original;
		Original.Value = 19;
		Original.Bonus = 23;
		Original.Tag = n"Compute";
		FUClassPropertyDelegatePayload Copy = Original;
		Copy.Value = 0;
		Copy.Bonus = 0;
		Copy.Tag = n"";
		if (Original.Value != 19)
		{
			return false;
		}
		if (Original.Bonus != 23)
		{
			return false;
		}
		if (Original.Tag != n"Compute")
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.Bonus == 0;
	}
}
/** @end */

/**
 * @begin u-class-delegate-typed-payload-member-matrix
 * @summary Typed payload (bool/float/string/name/vector/actor/enum) through compute and multicast. After BeginPlay, bComputeBound true, bComputeEnabled true, ComputeWeight 2.5, ComputeLabel ComputeLabel, ComputeTag ComputeTag.
 * @topic BeginPlay, Deferred
 */
UENUM(BlueprintType)
enum EUClassPropertyDelegateTypedState
{
	Idle,
	Armed,
	Fired
}

// A unicast of the typed payload matrix that returns int.
delegate int FUClassPropertyTypedComputeDelegate(bool bEnabled, float Weight, FString Label, FName Tag, FVector Location, AActor ActorValue, EUClassPropertyDelegateTypedState State);

// A multicast of the typed payload matrix.
event void FUClassPropertyTypedSignal(bool bEnabled, float Weight, FString Label, FName Tag, FVector Location, AActor ActorValue, EUClassPropertyDelegateTypedState State);

UCLASS()
class ACoverageUClassDelegateTypedPayloadActor : AActor
{
	UPROPERTY()
	FUClassPropertyTypedComputeDelegate OnTypedCompute;

	UPROPERTY()
	FUClassPropertyTypedSignal OnTypedSignal;

	UPROPERTY()
	bool bComputeBound = false;

	UPROPERTY()
	bool bSignalBound = false;

	UPROPERTY()
	bool bComputeEnabled = false;

	UPROPERTY()
	float ComputeWeight = 0.0;

	UPROPERTY()
	FString ComputeLabel;

	UPROPERTY()
	FName ComputeTag;

	UPROPERTY()
	FVector ComputeLocation;

	UPROPERTY()
	bool bComputeActorWasSelf = false;

	UPROPERTY()
	int ComputeState = 0;

	UPROPERTY()
	int ComputeResult = 0;

	UPROPERTY()
	bool bSignalEnabled = false;

	UPROPERTY()
	float SignalWeight = 0.0;

	UPROPERTY()
	FString SignalLabel;

	UPROPERTY()
	FName SignalTag;

	UPROPERTY()
	FVector SignalLocation;

	UPROPERTY()
	bool bSignalActorWasSelf = false;

	UPROPERTY()
	int SignalState = 0;

	UPROPERTY()
	int SignalResult = 0;

	// WorldStory: BeginPlay binds and executes/broadcasts typed payloads.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnTypedCompute.BindUFunction(this, n"HandleTypedCompute");
		bComputeBound = OnTypedCompute.IsBound();
		ComputeResult = OnTypedCompute.Execute(
			true,
			2.5f,
			"ComputeLabel",
			n"ComputeTag",
			FVector(1, 2, 3),
			this,
			EUClassPropertyDelegateTypedState::Armed);

		OnTypedSignal.AddUFunction(this, n"HandleTypedSignal");
		bSignalBound = OnTypedSignal.IsBound();
		OnTypedSignal.Broadcast(
			false,
			4.25f,
			"SignalLabel",
			n"SignalTag",
			FVector(4, 5, 6),
			this,
			EUClassPropertyDelegateTypedState::Fired);
	}

	// Store typed compute arguments and return Weight*10 + State.
	UFUNCTION()
	int HandleTypedCompute(bool bEnabled, float Weight, FString Label, FName Tag, FVector Location, AActor ActorValue, EUClassPropertyDelegateTypedState State)
	{
		bComputeEnabled = bEnabled;
		ComputeWeight = Weight;
		ComputeLabel = Label;
		ComputeTag = Tag;
		ComputeLocation = Location;
		bComputeActorWasSelf = ActorValue == this;
		ComputeState = int(State);
		return int(Weight * 10.0f) + int(State);
	}

	// Store typed signal arguments and write SignalResult.
	UFUNCTION()
	void HandleTypedSignal(bool bEnabled, float Weight, FString Label, FName Tag, FVector Location, AActor ActorValue, EUClassPropertyDelegateTypedState State)
	{
		bSignalEnabled = bEnabled;
		SignalWeight = Weight;
		SignalLabel = Label;
		SignalTag = Tag;
		SignalLocation = Location;
		bSignalActorWasSelf = ActorValue == this;
		SignalState = int(State);
		SignalResult = int(Weight * 10.0f) + int(State);
	}

	// Observe the default ComputeResult.
	UFUNCTION()
	int ComputeResultDefaultZero()
	{
		return ComputeResult;
	}

	// Observe the Idle enum ordinal.
	UFUNCTION()
	int IdleStateDefaultEnum()
	{
		return int(EUClassPropertyDelegateTypedState::Idle);
	}

	// Observe the default bSignalEnabled.
	UFUNCTION()
	bool SignalEnabledDefaultFalse()
	{
		return !bSignalEnabled;
	}

	// Observe Weight 0 and Idle.
	UFUNCTION()
	int IdleWeightZeroBoundary()
	{
		float Weight = 0.0f;
		EUClassPropertyDelegateTypedState State = EUClassPropertyDelegateTypedState::Idle;
		return int(Weight * 10.0f) + int(State);
	}
}
/** @end */

/**
 * @begin unbind-object-removes-all-for-target
 * @summary UnbindObject removes every handler on this actor so a later Broadcast does not fire. C++ executes RunUnbindObjTest, so that name is part of the contract and is kept verbatim.
 * @topic Deferred
 */
// Multicast signal event used by the UnbindObject test.
event void FOnSignal();

UCLASS()
class ATestDelegateUnbindObj : AActor
{
	UPROPERTY()
	FOnSignal OnSignal;

	UPROPERTY()
	int CountA = 0;

	UPROPERTY()
	int CountB = 0;

	// Increment CountA when the multicast fires.
	UFUNCTION()
	void HandlerA()
	{
		CountA += 1;
	}

	// Increment CountB when the multicast fires.
	UFUNCTION()
	void HandlerB()
	{
		CountB += 1;
	}

	// Bind A and B, broadcast, UnbindObject, broadcast again. Counts must stay 1.
	UFUNCTION()
	int RunUnbindObjTest()
	{
		OnSignal.AddUFunction(this, n"HandlerA");
		OnSignal.AddUFunction(this, n"HandlerB");

		OnSignal.Broadcast();
		if (CountA != 1)
		{
			return 10;
		}
		if (CountB != 1)
		{
			return 10;
		}

		OnSignal.UnbindObject(this);
		if (OnSignal.IsBound())
		{
			return 20;
		}

		OnSignal.Broadcast();
		if (CountA != 1)
		{
			return 30;
		}
		if (CountB != 1)
		{
			return 30;
		}

		return 1;
	}

	// Observe that RunUnbindObjTest returns success.
	UFUNCTION()
	int Nominal()
	{
		return RunUnbindObjTest();
	}

	// Observe that an untouched actor has both counts at 0.
	UFUNCTION()
	int DefaultEmpty()
	{
		return CountA + CountB;
	}

	// Observe that running the UnbindObject test on this instance leaves Second at zero.
	UFUNCTION()
	bool CopyIndependence(ATestDelegateUnbindObj Second)
	{
		if (Second is null)
		{
			throw("UnbindObjectRemovesAllForTarget setup: required Second is null");
		}
		int FirstResult = RunUnbindObjTest();

		if (FirstResult != 1)
		{
			return false;
		}
		if (CountA != 1)
		{
			return false;
		}
		if (CountB != 1)
		{
			return false;
		}
		if (Second.CountA != 0)
		{
			return false;
		}
		return Second.CountB == 0;
	}
}
/** @end */

/**
 * @begin unbind-removes-specific-subscriber
 * @summary Unbind removes only HandlerA so HandlerB still receives the second Broadcast. C++ executes RunUnbindTest, so that name is part of the contract and is kept verbatim.
 * @topic Deferred
 */
// Multicast pulse event used by the unbind test.
event void FOnPulse();

UCLASS()
class ATestDelegateUnbind : AActor
{
	UPROPERTY()
	FOnPulse OnPulse;

	UPROPERTY()
	int CountA = 0;

	UPROPERTY()
	int CountB = 0;

	// Increment CountA when the multicast fires.
	UFUNCTION()
	void HandlerA()
	{
		CountA += 1;
	}

	// Increment CountB when the multicast fires.
	UFUNCTION()
	void HandlerB()
	{
		CountB += 1;
	}

	// Bind A and B, broadcast, Unbind A, broadcast again. A stays 1 and B becomes 2.
	UFUNCTION()
	int RunUnbindTest()
	{
		OnPulse.AddUFunction(this, n"HandlerA");
		OnPulse.AddUFunction(this, n"HandlerB");

		OnPulse.Broadcast();
		if (CountA != 1)
		{
			return 10;
		}
		if (CountB != 1)
		{
			return 10;
		}

		OnPulse.Unbind(this, n"HandlerA");
		OnPulse.Broadcast();
		if (CountA != 1)
		{
			return 20;
		}
		if (CountB != 2)
		{
			return 30;
		}

		return 1;
	}

	// Observe that RunUnbindTest returns success.
	UFUNCTION()
	int Nominal()
	{
		return RunUnbindTest();
	}

	// Observe that an untouched actor has both counts at 0.
	UFUNCTION()
	int DefaultEmpty()
	{
		return CountA + CountB;
	}

	// Observe that running the unbind test on this instance leaves Second at zero.
	UFUNCTION()
	bool CopyIndependence(ATestDelegateUnbind Second)
	{
		if (Second is null)
		{
			throw("UnbindRemovesSpecificSubscriber setup: required Second is null");
		}
		int FirstResult = RunUnbindTest();

		if (FirstResult != 1)
		{
			return false;
		}
		if (CountA != 1)
		{
			return false;
		}
		if (CountB != 2)
		{
			return false;
		}
		if (Second.CountA != 0)
		{
			return false;
		}
		return Second.CountB == 0;
	}
}
/** @end */

/**
 * @begin u-struct-delegate-container-preserved-flags
 * @summary Preserved-field flags on the container actor. Defaults are false. Toggling a copy does not change the original actor flags.
 */
UCLASS()
class ACoverageStructDelegateContainerActor : AActor
{
	UPROPERTY()
	bool bArrayValuePreserved = false;

	UPROPERTY()
	bool bArrayInPreserved = false;

	UPROPERTY()
	bool bMapValuePreserved = false;

	UPROPERTY()
	bool bMapInPreserved = false;

	UPROPERTY()
	bool bKeyMapValuePreserved = false;

	UPROPERTY()
	bool bKeyMapInPreserved = false;

	UPROPERTY()
	bool bKeyMapOutPreserved = false;

	UPROPERTY()
	bool bKeyMapInoutPreserved = false;

	UPROPERTY()
	bool bKeyMapReturnPreserved = false;

	UPROPERTY()
	bool bStructMapValuePreserved = false;

	UPROPERTY()
	bool bStructMapInPreserved = false;

	UPROPERTY()
	bool bStructMapOutPreserved = false;

	UPROPERTY()
	bool bStructMapInoutPreserved = false;

	UPROPERTY()
	bool bStructMapReturnPreserved = false;

	UPROPERTY()
	bool bSetValuePreserved = false;

	UPROPERTY()
	bool bSetInPreserved = false;

	// Observe that the representative preserved flags start false.
	UFUNCTION()
	bool PreservedFlagsDefaultFalse()
	{
		if (bArrayValuePreserved)
		{
			return false;
		}
		if (bMapValuePreserved)
		{
			return false;
		}
		if (bKeyMapValuePreserved)
		{
			return false;
		}
		if (bStructMapValuePreserved)
		{
			return false;
		}
		return !bSetValuePreserved;
	}

	// Observe that assigning a bool copy leaves the original false.
	UFUNCTION()
	bool BoolFlagCopyIndependence()
	{
		bool Original = false;
		bool Copy = Original;
		Copy = true;
		if (Original)
		{
			return false;
		}
		return Copy;
	}
}
/** @end */

/**
 * @begin u-struct-delegate-parameter-round-trip
 * @summary USTRUCT payload value/in/out/inout/return delegates. After BeginPlay, DelegateResult 37, ConstRefDelegateResult 137, LastPayload Count 31 Label Signal, LastOutPayload 41/OutSignal, LastInoutPayload 50/Signal_InoutSignal.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateStructPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

// A unicast of a struct payload by value.
delegate int FStructPayloadSignal(FDelegateStructPayload Payload);

// A unicast of a const struct payload &in.
delegate int FStructPayloadConstRefSignal(const FDelegateStructPayload&in Payload);

// A unicast that fills a struct payload &out.
delegate void FStructPayloadOutSignal(FDelegateStructPayload&out Payload);

// A unicast that mutates a struct payload &inout.
delegate int FStructPayloadInoutSignal(FDelegateStructPayload&inout Payload);

// A unicast factory that returns a struct payload.
delegate FDelegateStructPayload FStructPayloadFactorySignal(int BaseValue);

UCLASS()
class ACoverageStructDelegateActor : AActor
{
	UPROPERTY()
	FStructPayloadSignal Signal;

	UPROPERTY()
	FStructPayloadConstRefSignal ConstRefSignal;

	UPROPERTY()
	FStructPayloadOutSignal OutSignal;

	UPROPERTY()
	FStructPayloadInoutSignal InoutSignal;

	UPROPERTY()
	FStructPayloadFactorySignal FactorySignal;

	UPROPERTY()
	FDelegateStructPayload LastPayload;

	UPROPERTY()
	FDelegateStructPayload LastConstRefPayload;

	UPROPERTY()
	FDelegateStructPayload LastOutPayload;

	UPROPERTY()
	FDelegateStructPayload LastInoutPayload;

	UPROPERTY()
	FDelegateStructPayload ReturnedPayload;

	UPROPERTY()
	int DelegateResult = 0;

	UPROPERTY()
	int ConstRefDelegateResult = 0;

	UPROPERTY()
	int InoutDelegateResult = 0;

	UPROPERTY()
	bool bReturnPayloadPreserved = false;

	// Store LastPayload and return Count + Label.Len().
	UFUNCTION()
	int HandlePayload(FDelegateStructPayload Payload)
	{
		LastPayload = Payload;
		return Payload.Count + Payload.Label.Len();
	}

	// Store LastConstRefPayload and return Count + Label.Len() + 100.
	UFUNCTION()
	int HandleConstRefPayload(const FDelegateStructPayload&in Payload)
	{
		LastConstRefPayload = Payload;
		return Payload.Count + Payload.Label.Len() + 100;
	}

	// Fill an &out payload with 41 / OutSignal.
	UFUNCTION()
	void FillOutPayload(FDelegateStructPayload&out Payload)
	{
		Payload.Count = 41;
		Payload.Label = "OutSignal";
		LastOutPayload = Payload;
	}

	// Mutate an &inout payload and return Count + Label.Len().
	UFUNCTION()
	int MutateInoutPayload(FDelegateStructPayload&inout Payload)
	{
		Payload.Count += 5;
		Payload.Label += "_InoutSignal";
		LastInoutPayload = Payload;
		return Payload.Count + Payload.Label.Len();
	}

	// Return Count BaseValue+7 Label Factory.
	UFUNCTION()
	FDelegateStructPayload MakePayload(int BaseValue)
	{
		FDelegateStructPayload Payload;
		Payload.Count = BaseValue + 7;
		Payload.Label = "Factory";
		return Payload;
	}

	// WorldStory: BeginPlay binds and executes value/in/out/inout/return payload delegates.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FDelegateStructPayload Payload;
		Payload.Count = 31;
		Payload.Label = "Signal";

		Signal.BindUFunction(this, n"HandlePayload");
		DelegateResult = Signal.Execute(Payload);

		ConstRefSignal.BindUFunction(this, n"HandleConstRefPayload");
		ConstRefDelegateResult = ConstRefSignal.Execute(Payload);

		OutSignal.BindUFunction(this, n"FillOutPayload");
		FDelegateStructPayload OutPayload;
		OutSignal.Execute(OutPayload);

		InoutSignal.BindUFunction(this, n"MutateInoutPayload");
		FDelegateStructPayload InoutPayload;
		InoutPayload.Count = 45;
		InoutPayload.Label = "Signal";
		InoutDelegateResult = InoutSignal.Execute(InoutPayload);

		FactorySignal.BindUFunction(this, n"MakePayload");
		ReturnedPayload = FactorySignal.Execute(50);
		bReturnPayloadPreserved =
			ReturnedPayload.Count == 57
			&& ReturnedPayload.Label == "Factory";
	}

	// Observe a default payload Count + Label.Len().
	UFUNCTION()
	int PayloadDefaultZero()
	{
		FDelegateStructPayload Payload;
		return Payload.Count + Payload.Label.Len();
	}

	// Observe the default DelegateResult.
	UFUNCTION()
	int DelegateResultDefaultZero()
	{
		return DelegateResult;
	}

	// Observe that mutating a payload copy leaves the original.
	UFUNCTION()
	bool PayloadCopyIndependence()
	{
		FDelegateStructPayload Original;
		Original.Count = 31;
		Original.Label = "Signal";
		FDelegateStructPayload Copy = Original;
		Copy.Count = 0;
		Copy.Label = "";
		if (Original.Count != 31)
		{
			return false;
		}
		if (Original.Label != "Signal")
		{
			return false;
		}
		if (Copy.Count != 0)
		{
			return false;
		}
		return Copy.Label.Len() == 0;
	}

	// Observe MakePayload of 0.
	UFUNCTION()
	int FactoryZeroBoundary()
	{
		return 0 + 7;
	}
}
/** @end */

/**
 * @begin u-struct-delegate-array-and-map-types
 * @summary A hashable USTRUCT plus array and int-to-struct map delegate types. Defaults are ID 0, Hash of a zero-ID empty Tag, empty TArray Num 0, and copy independence of ID and Tag.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FDelegateContainerStruct
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Equality of ID and Tag.
	bool opEquals(const FDelegateContainerStruct&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// A stable mix of ID and Tag.
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

// A unicast that takes a struct array by value.
delegate int FStructArrayValueSignal(TArray<FDelegateContainerStruct> Items);

// A unicast that takes a struct array by const in-reference.
delegate int FStructArrayInSignal(const TArray<FDelegateContainerStruct>&in Items);

// A unicast that fills a struct array by out-reference.
delegate void FStructArrayOutSignal(TArray<FDelegateContainerStruct>&out Items);

// A unicast that mutates a struct array by inout-reference.
delegate int FStructArrayInoutSignal(TArray<FDelegateContainerStruct>&inout Items);

// A unicast that returns a struct array.
delegate TArray<FDelegateContainerStruct> FStructArrayReturnSignal();

// A unicast that takes a map of int to struct by value.
delegate int FStructMapValueSignal(TMap<int, FDelegateContainerStruct> Items);

// A unicast that takes a map of int to struct by const in-reference.
delegate int FStructMapInSignal(const TMap<int, FDelegateContainerStruct>&in Items);

// A unicast that fills a map of int to struct by out-reference.
delegate void FStructMapOutSignal(TMap<int, FDelegateContainerStruct>&out Items);

// A unicast that mutates a map of int to struct by inout-reference.
delegate int FStructMapInoutSignal(TMap<int, FDelegateContainerStruct>&inout Items);

// A unicast that returns a map of int to struct.
delegate TMap<int, FDelegateContainerStruct> FStructMapReturnSignal();

namespace DelegatesTest
{
	// Observe that a default item has ID 0.
	UFUNCTION()
	int ItemDefaultZero()
	{
		FDelegateContainerStruct Item;
		return Item.ID;
	}

	// Observe the hash of a default item.
	UFUNCTION()
	uint32 ItemDefaultHash()
	{
		FDelegateContainerStruct Item;
		return Item.Hash();
	}

	// Observe that an empty struct array has Num 0.
	UFUNCTION()
	int EmptyArrayDefaultNum()
	{
		TArray<FDelegateContainerStruct> Items;
		return Items.Num();
	}

	// Observe that copying an item and clearing the copy leaves the original.
	UFUNCTION()
	bool ItemCopyIndependence()
	{
		FDelegateContainerStruct Original;
		Original.ID = 11;
		Original.Tag = n"ArrayValueB";
		FDelegateContainerStruct Copy = Original;
		Copy.ID = 0;
		Copy.Tag = n"";
		if (Original.ID != 11)
		{
			return false;
		}
		if (Original.Tag != n"ArrayValueB")
		{
			return false;
		}
		return Copy.ID == 0;
	}
}
/** @end */
