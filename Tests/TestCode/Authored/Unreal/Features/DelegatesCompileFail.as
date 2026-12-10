/**
 * @summary Migrated Features DelegatesCompileFail scenarios (23 cases).
 * @topic Unreal, Features, GameTest, CompileFail
 */

/**
 * @begin add-dynamic-unsupported
 * @summary AddDynamic is a C++ macro name, not a script API, so this program is rejected. Script adds multicast listeners with AddUFunction.
 */
// A void multicast used only to name AddDynamic.
event void FCoverageDynamicMacroEvent();

UCLASS()
class ACoverageAddDynamicMacroActor : AActor
{
	UPROPERTY()
	FCoverageDynamicMacroEvent Multi;

	// A named handler that is not reachable through AddDynamic.
	UFUNCTION()
	void Handler()
	{
	}

	// The isolated failing program: AddDynamic is not a script API.
	UFUNCTION()
	void TryAddDynamic()
	{
		Multi.AddDynamic(this, n"Handler");
	}
}
/** @end */

/**
 * @begin add-lambda-unsupported
 * @summary AddLambda is not an AngelScript multicast API, so this program is rejected. Script adds listeners with AddUFunction by object and function name.
 */
// A void multicast used only to name AddLambda.
event void FMulticastLambdaUnsupportedSignal();

UCLASS()
class ACoverageMulticastLambdaUnsupportedActor : AActor
{
	UPROPERTY()
	FMulticastLambdaUnsupportedSignal OnSignal;

	// A named handler that is not reachable through AddLambda.
	UFUNCTION()
	void Handler()
	{
	}

	// The isolated failing program: AddLambda is not a script API.
	void TryAddLambda()
	{
		OnSignal.AddLambda(this, n"Handler");
	}
}
/** @end */

/**
 * @begin bind-dynamic-unsupported
 * @summary BindDynamic is a C++ macro name, not a script API, so this program is rejected. Script binds unicast handlers with BindUFunction.
 */
// A void unicast used only to name BindDynamic.
delegate void FCoverageDynamicMacroSingle();

UCLASS()
class ACoverageBindDynamicMacroActor : AActor
{
	UPROPERTY()
	FCoverageDynamicMacroSingle Single;

	// A named handler that is not reachable through BindDynamic.
	UFUNCTION()
	void Handler()
	{
	}

	// The isolated failing program: BindDynamic is not a script API.
	UFUNCTION()
	void TryBindDynamic()
	{
		Single.BindDynamic(this, n"Handler");
	}
}
/** @end */

/**
 * @begin bind-lambda-unsupported
 * @summary BindLambda is not an AngelScript unicast API, so this program is rejected. Script binds handlers with BindUFunction by object and function name.
 */
// A void unicast used only to name BindLambda.
delegate void FLambdaUnsupportedSignal();

UCLASS()
class ACoverageDelegateLambdaUnsupportedActor : AActor
{
	FLambdaUnsupportedSignal OnSignal;

	// A named handler that is not reachable through BindLambda.
	UFUNCTION()
	void Handler()
	{
	}

	// The isolated failing program: BindLambda is not a script API.
	void TryBindLambda()
	{
		OnSignal.BindLambda(this, n"Handler");
	}
}
/** @end */

/**
 * @begin blueprint-assignable-and-callable-metadata
 * @summary BlueprintAssignable and BlueprintCallable are unknown property specifiers on script events, so this program is rejected.
 */
// A parameterless multicast event.
event void FCoverageBlueprintNoParamEvent();

// A multicast event carrying an int payload.
event void FCoverageBlueprintValueEvent(int NewValue);

UCLASS()
class ACoverageBlueprintDelegateMetadataActor : AActor
{
	UPROPERTY()
	int EventCount = 0;

	UPROPERTY(BlueprintAssignable)
	FCoverageBlueprintNoParamEvent OnCustomEvent;

	UPROPERTY(BlueprintCallable)
	FCoverageBlueprintValueEvent OnValueChanged;

	// Binds both handlers and broadcasts both events.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnCustomEvent.AddUFunction(this, n"HandleCustomEvent");
		OnValueChanged.AddUFunction(this, n"HandleValueChanged");

		OnCustomEvent.Broadcast();
		OnValueChanged.Broadcast(50);
	}

	// Records the parameterless broadcast.
	UFUNCTION()
	void HandleCustomEvent()
	{
		EventCount++;
	}

	// Records the value broadcast.
	UFUNCTION()
	void HandleValueChanged(int NewValue)
	{
		EventCount += NewValue;
	}
}
/** @end */

/**
 * @begin broadcast-wrong-argument-count
 * @summary Broadcasting a multicast event with the wrong argument count is rejected. FOnChangedBadArgCnt takes one int, so Broadcast() with no arguments fails.
 */
// A multicast event that takes one int.
event void FOnChangedBadArgCnt(int Val);

class ADelBadArgCntActor : AActor
{
	UPROPERTY()
	FOnChangedBadArgCnt OnChanged;

	// The isolated failing program: Broadcast with no arguments.
	void Fire()
	{
		OnChanged.Broadcast();
	}
}
/** @end */

/**
 * @begin broadcast-wrong-argument-type
 * @summary Broadcasting a multicast event with the wrong argument type is rejected. FOnChangedBadArgType takes an int, so Broadcast of a string fails.
 */
// A multicast event that takes one int.
event void FOnChangedBadArgType(int Val);

class ADelBadArgTypeActor : AActor
{
	UPROPERTY()
	FOnChangedBadArgType OnChanged;

	// The isolated failing program: Broadcast of a string against an int.
	void Fire()
	{
		OnChanged.Broadcast("hello");
	}
}
/** @end */

/**
 * @begin delegate-as-local-type
 * @summary A delegate type declared as a local inside a function is rejected. Delegate types belong at script scope, not inside Foo.
 */
class ADelLocalActor : AActor
{
	// The isolated failing program: a delegate type declared as a local.
	void Foo()
	{
		delegate void FOnActionLocal();
	}
}
/** @end */

/**
 * @begin delegate-with-body
 * @summary A delegate declaration with a function body is rejected. The signature is only a type; it does not carry an implementation.
 */
// The isolated failing program: a delegate type with a body.
delegate void FOnActionBody()
{
}
/** @end */

/**
 * @begin delegate-with-invalid-parameter-type
 * @summary A delegate whose parameter type is unknown is rejected. NonExistentType is not a declared script type, so the signature cannot be formed.
 */
// The isolated failing program: a delegate parameterized by an unknown type.
delegate void FOnActionBadParam(NonExistentType X);
/** @end */

/**
 * @begin delegate-without-name
 * @summary A delegate declaration without a type name is rejected. The signature must name the type between the return type and the parameter list.
 */
// The isolated failing program: a delegate with no type name.
delegate void ();
/** @end */

/**
 * @begin delegate-without-parentheses
 * @summary A delegate declaration without a parameter list is rejected. The type must spell its signature in parentheses even when that list is empty.
 */
delegate void FOnActionNoParens;
/** @end */

/**
 * @begin duplicate-delegate-name
 * @summary Two delegate types with the same name are rejected. The second declaration cannot reuse FOnActionDup even with a different signature.
 */
// The first FOnActionDup declaration.
delegate void FOnActionDup();

// The isolated failing program: a second FOnActionDup with an int parameter.
delegate void FOnActionDup(int X);
/** @end */

/**
 * @begin event-with-invalid-parameter-type
 * @summary An event whose parameter type is unknown is rejected. NonExistentType is not a declared script type, so the signature cannot be formed.
 */
// The isolated failing program: an event parameterized by an unknown type.
event void FOnChangedBadParam(NonExistentType X);
/** @end */

/**
 * @begin event-with-non-void-return
 * @summary A multicast event with a non-void return is rejected. Events fan out to many listeners and cannot return a value.
 */
// The isolated failing program: a multicast event that returns int.
event int FOnChangedReturn();
/** @end */

/**
 * @begin missing-semicolon-after-delegate
 * @summary A delegate declaration that omits the terminating semicolon is rejected. The signature must end with `;` rather than being left open.
 */
// The isolated failing program: a delegate signature with no semicolon.
delegate void FOnActionNoSemi()
/** @end */

/**
 * @begin multicast-handle-management
 * @summary FDelegateHandle add/remove is not an AngelScript multicast API. Script uses AddUFunction and Unbind by object and function name, not C++ handles.
 */
// A void multicast used only to name FDelegateHandle.
event void FCoverageMulticastHandleSignal();

UCLASS()
class ACoverageMulticastHandleActor : AActor
{
	UPROPERTY()
	FCoverageMulticastHandleSignal OnMulticast;

	FDelegateHandle Handle1;

	// A named listener that is not stored through FDelegateHandle.
	UFUNCTION()
	void Listener1()
	{
	}

	// The isolated failing program: AddUFunction does not return FDelegateHandle.
	void TryHandleManagement()
	{
		Handle1 = OnMulticast.AddUFunction(this, n"Listener1");
		OnMulticast.Remove(Handle1);
	}
}
/** @end */

/**
 * @begin nested-delegate-inside-class
 * @summary A delegate type nested inside a class is rejected. Delegate types belong at script scope, not as members of ADelNestedActor.
 */
class ADelNestedActor : AActor
{
	// The isolated failing program: a delegate type nested in a class.
	delegate void FOnActionNested();
}
/** @end */

/**
 * @begin remove-dynamic-unsupported
 * @summary RemoveDynamic is a C++ macro name, not a script API, so this program is rejected. Script removes multicast listeners with Unbind by object and name.
 */
// A void multicast used only to name RemoveDynamic.
event void FCoverageDynamicMacroEvent();

UCLASS()
class ACoverageRemoveDynamicMacroActor : AActor
{
	UPROPERTY()
	FCoverageDynamicMacroEvent Multi;

	// A named handler that is not reachable through RemoveDynamic.
	UFUNCTION()
	void Handler()
	{
	}

	// The isolated failing program: RemoveDynamic is not a script API.
	UFUNCTION()
	void TryRemoveDynamic()
	{
		Multi.RemoveDynamic(this, n"Handler");
	}
}
/** @end */

/**
 * @begin timer-delegate-lambda-set-timer-boundary
 * @summary Constructing an FTimerDelegate from an inline lambda and passing it to SetTimer is rejected. Script timers bind by object and function name.
 */
UCLASS()
class ACoverageTimerDelegateLambdaActor : AActor
{
	UPROPERTY()
	int LambdaCapturedValue = 0;

	FTimerHandle LambdaHandle;

	// The isolated failing program: a lambda FTimerDelegate passed to SetTimer.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		int CapturedValue = 42;
		// Illegal lambda passed to FTimerDelegate.
		LambdaHandle = System::SetTimer(FTimerDelegate(this, function()
		{
			LambdaCapturedValue = CapturedValue;
		}), 0.1f, false);
	}
}
/** @end */

/**
 * @begin timer-delegate-lambda-single-shot-boundary
 * @summary A single-shot FTimerDelegate built from an inline lambda is rejected. Script timers bind by object and function name, not a lambda constructor.
 */
UCLASS()
class ACoverageTimerDelegateLambdaActor : AActor
{
	UPROPERTY()
	int LambdaCallCount = 0;

	UPROPERTY()
	int LambdaObservedValue = 0;

	UPROPERTY()
	bool bLambdaHandleActiveAfterSet = false;

	UPROPERTY()
	int SeedValue = 41;

	FTimerHandle LambdaHandle;

	// The isolated failing program: a single-shot lambda FTimerDelegate.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Illegal lambda passed to FTimerDelegate.
		LambdaHandle = System::SetTimer(FTimerDelegate(this, function()
		{
			LambdaCallCount++;
			LambdaObservedValue = SeedValue + 1;
		}), 0.05f, false);

		bLambdaHandleActiveAfterSet = SystemLibrary::IsTimerActiveHandle(LambdaHandle);
	}
}
/** @end */

/**
 * @begin u-delegate-macro-declaration-rejected
 * @summary The UDELEGATE() macro spelling is rejected. AngelScript declares delegates with the `delegate` keyword, not the C++ UDELEGATE wrapper.
 */
// The isolated failing program: UDELEGATE() is not a script specifier.
UDELEGATE()
delegate void FCoverageUnsupportedUDelegate(int Value);
/** @end */

/**
 * @begin undeclared-delegate-type
 * @summary A UPROPERTY whose type is an undeclared delegate is rejected. FNonExistentDelegate has no declaration, so the member cannot be formed.
 */
class ADelUndeclaredActor : AActor
{
	UPROPERTY()
	FNonExistentDelegate OnAction;
}
/** @end */
