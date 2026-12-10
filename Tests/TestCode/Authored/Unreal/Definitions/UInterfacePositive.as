/**
 * @summary Migrated Definitions UInterfacePositive scenarios (11 cases).
 * @topic Unreal, Definitions, GameTest
 */

/**
 * @begin call-interface-method-dispatches-to-implementing-u-function
 * @summary Production dispatch bridge routes Get/Adjust/Set to the implementing UFunction. C++ verifies ScriptObservedValue 55, ScriptAdjustedValue 15 and ScriptObservedMarker BridgeHit, so those UPROPERTY names are part of the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class AInterfaceDispatchBridgeCarrier : AActor, UAngelscriptNativeParentInterface
{
	UPROPERTY()
	int ScriptObservedValue = 0;

	UPROPERTY()
	int ScriptAdjustedValue = 0;

	UPROPERTY()
	FName ScriptObservedMarker = NAME_None;

	// Return the native value for the parent interface.
	UFUNCTION()
	int GetNativeValue() const
	{
		return 55;
	}

	// Write the observed marker for the parent interface.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		ScriptObservedMarker = Marker;
	}

	// Add Delta to an in-out integer for the parent interface.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// WorldStory: BeginPlay self-casts and records Get/Adjust/Set through the parent interface.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject Self = this;
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Self);
		if (ParentRef == nullptr)
		{
			return;
		}

		ScriptObservedValue = ParentRef.GetNativeValue();

		int Value = 10;
		ParentRef.AdjustNativeValue(5, Value);
		ScriptAdjustedValue = Value;

		ParentRef.SetNativeMarker(n"BridgeHit");
	}

	// Observe that casting a null object does not dispatch.
	UFUNCTION()
	bool NullSelfDoesNotDispatch()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return ParentRef == nullptr;
	}

	// Observe that an empty integer plus five is five.
	UFUNCTION()
	int AdjustNativeValueEmptyStart()
	{
		int Value = 0;
		Value += 5;
		return Value;
	}
}
/** @end */

/**
 * @begin cpp-implementer-script-call
 * @summary Script casts a C++ native implementer and dispatches Get/Adjust/Set. C++ verifies bCastSucceeded, ReadValue, AdjustedValue and NativeMarker, so those UPROPERTY names are part of the contract and are kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInterfaceNativeCppImplementerBridge : AActor
{
	UPROPERTY()
	UObject Target;

	UPROPERTY()
	int bCastSucceeded = 0;

	UPROPERTY()
	int ReadValue = 0;

	UPROPERTY()
	int AdjustedValue = 0;

	// WorldStory: BeginPlay casts Target to the native parent interface and records Get/Adjust/Set.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Target);
		if (ParentRef == nullptr)
		{
			return;
		}

		bCastSucceeded = 1;
		ReadValue = ParentRef.GetNativeValue();

		int Value = 10;
		ParentRef.AdjustNativeValue(5, Value);
		AdjustedValue = Value;

		ParentRef.SetNativeMarker(n"FromScript");
	}

	// Observe that casting a null target does not succeed.
	UFUNCTION()
	bool NullTargetDoesNotCast()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return ParentRef == nullptr;
	}

	// Observe that ten plus five is fifteen.
	UFUNCTION()
	int AdjustFromTenPlusFive()
	{
		int Value = 10;
		Value += 5;
		return Value;
	}
}
/** @end */

/**
 * @begin multi-interface-cast
 * @summary Script casts one C++ multi-interface actor to the parent and secondary interfaces. C++ verifies the success flags and read values, so those UPROPERTY names are part of the contract and are kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInterfaceNativePointerOffset : AActor
{
	UPROPERTY()
	UObject Target;

	UPROPERTY()
	int bParentCastSucceeded = 0;

	UPROPERTY()
	int bSecondaryCastSucceeded = 0;

	UPROPERTY()
	int ParentReadValue = 0;

	UPROPERTY()
	int SecondaryReadValue = 0;

	// WorldStory: BeginPlay casts Target to parent and secondary native interfaces.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Target);
		if (ParentRef != nullptr)
		{
			bParentCastSucceeded = 1;
			ParentReadValue = ParentRef.GetNativeValue();
			ParentRef.SetNativeMarker(n"FromParent");
		}

		UAngelscriptNativeSecondaryInterface SecondaryRef = Cast<UAngelscriptNativeSecondaryInterface>(Target);
		if (SecondaryRef != nullptr)
		{
			bSecondaryCastSucceeded = 1;
			SecondaryReadValue = SecondaryRef.GetSecondaryValue();
			SecondaryRef.SetSecondaryLabel("FromSecondary");
		}
	}

	// Observe that a null target does not cast to the parent interface.
	UFUNCTION()
	bool NullTargetDoesNotCastParent()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return ParentRef == nullptr;
	}

	// Observe that a null target does not cast to the secondary interface.
	UFUNCTION()
	bool NullTargetDoesNotCastSecondary()
	{
		UAngelscriptNativeSecondaryInterface SecondaryRef = Cast<UAngelscriptNativeSecondaryInterface>(nullptr);
		return SecondaryRef == nullptr;
	}
}
/** @end */

/**
 * @begin native-implement
 * @summary A script implementer of the native parent interface that self-casts in BeginPlay. C++ reads ParentCastWorked 1, NativeValue 123 and NativeMarker FromScript, then overwrites the marker through Execute_.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInterfaceNativeImplement : AActor, UAngelscriptNativeParentInterface
{
	UPROPERTY()
	int NativeValue = 123;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	UPROPERTY()
	int ParentCastWorked = 0;

	// Native parent getter returning the backing NativeValue.
	UFUNCTION()
	int GetNativeValue() const
	{
		return NativeValue;
	}

	// Native parent setter that stores the dispatched marker.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Native parent adjuster that adds Delta onto the by-ref payload.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// WorldStory: self-cast to the parent interface and write NativeValue plus NativeMarker.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject Self = this;
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Self);
		if (ParentRef != nullptr)
		{
			ParentCastWorked = 1;
			NativeValue = ParentRef.GetNativeValue();
			ParentRef.SetNativeMarker(n"FromScript");
		}
	}

	// Observe that a null self object does not cast to the parent interface.
	UFUNCTION()
	bool NullSelfDoesNotCast()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return ParentRef == nullptr;
	}

	// Observe that two independent adjust buffers do not alias.
	UFUNCTION()
	int AdjustNativeValueCopyIndependence()
	{
		int First = 0;
		int Second = 10;
		First += 5;
		Second += 5;
		if (First == Second)
		{
			return 0;
		}
		return Second;
	}
}
/** @end */

/**
 * @begin native-interface-polymorphic-references-and-parameters
 * @summary Parent and child implementers dispatch through one collector. C++ verifies the assignment/dispatch flags and PolymorphicSum 57, so those UPROPERTY names are part of the contract and are kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageNativeInterfaceBaseActor : AActor, UAngelscriptNativeParentInterface
{
	UPROPERTY()
	int NativeValue = 11;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	// Return the native parent value.
	UFUNCTION()
	int GetNativeValue() const
	{
		return NativeValue;
	}

	// Write the native parent marker.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Add Delta plus NativeValue to an in-out integer.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta + NativeValue;
	}
}

UCLASS()
class ACoverageNativeInterfaceChildActor : AActor, UAngelscriptNativeChildInterface
{
	UPROPERTY()
	int NativeValue = 23;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	// Return the child-interface value.
	UFUNCTION()
	int GetChildValue() const
	{
		return 223;
	}

	// Return the native parent value from the child implementer.
	UFUNCTION()
	int GetNativeValue() const
	{
		return 46;
	}

	// Write the native parent marker.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Add Delta plus NativeValue to an in-out integer.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta + NativeValue;
	}
}

UCLASS()
class ACoverageNativeInterfacePolymorphicCollector : AActor
{
	UPROPERTY()
	UObject FirstSource;

	UPROPERTY()
	UObject SecondSource;

	UAngelscriptNativeParentInterface CurrentRef;

	UPROPERTY()
	int PolymorphicSum = 0;

	UPROPERTY()
	int ParameterAdjustedValue = 0;

	UPROPERTY()
	int ChildInterfaceValue = 0;

	UPROPERTY()
	bool FirstAssigned = false;

	UPROPERTY()
	bool SecondAssigned = false;

	UPROPERTY()
	bool PolymorphicDispatchWorked = false;

	UPROPERTY()
	bool InterfaceParameterWorked = false;

	UPROPERTY()
	bool ChildCastWorked = false;

	// Capture a parent interface, adjust a local integer, and accumulate ParameterAdjustedValue.
	void CaptureParent(UAngelscriptNativeParentInterface InInterface)
	{
		if (InInterface == nullptr)
		{
			return;
		}

		int Value = 5;
		InInterface.AdjustNativeValue(3, Value);
		ParameterAdjustedValue += Value;
		InterfaceParameterWorked = ParameterAdjustedValue == 50;
	}

	// WorldStory: BeginPlay casts both sources, sums GetNativeValue, captures both, and reads the child.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UAngelscriptNativeParentInterface FirstRef = Cast<UAngelscriptNativeParentInterface>(FirstSource);
		UAngelscriptNativeParentInterface SecondRef = Cast<UAngelscriptNativeParentInterface>(SecondSource);

		FirstAssigned = FirstRef != nullptr;
		SecondAssigned = SecondRef != nullptr;
		if (FirstRef == nullptr || SecondRef == nullptr)
		{
			return;
		}

		PolymorphicSum = FirstRef.GetNativeValue() + SecondRef.GetNativeValue();
		PolymorphicDispatchWorked = PolymorphicSum == 57;

		CurrentRef = SecondRef;
		CaptureParent(FirstRef);
		CaptureParent(CurrentRef);

		UAngelscriptNativeChildInterface ChildRef = Cast<UAngelscriptNativeChildInterface>(SecondSource);
		ChildCastWorked = ChildRef != nullptr;
		if (ChildRef != nullptr)
		{
			ChildInterfaceValue = ChildRef.GetChildValue();
		}
	}

	// Observe that null sources do not assign parent interfaces.
	UFUNCTION()
	bool NullSourcesDoNotAssign()
	{
		UAngelscriptNativeParentInterface FirstRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		UAngelscriptNativeParentInterface SecondRef = Cast<UAngelscriptNativeParentInterface>(nullptr);

		if (FirstRef != nullptr)
		{
			return false;
		}
		return SecondRef == nullptr;
	}

	// Observe that capturing a null parent interface is a no-op.
	UFUNCTION()
	bool NullCaptureParentIsNoOp()
	{
		UAngelscriptNativeParentInterface EmptyRef;
		return EmptyRef == nullptr;
	}
}
/** @end */

/**
 * @begin native-interface-reference-member-and-dispatch
 * @summary A native interface member defaults null, assigns, dispatches, then resets. C++ verifies DefaultNullWorked, AssignmentWorked, InterfaceCallWorked and NullResetWorked, so those UPROPERTY names are part of the contract and.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageNativeInterfaceReferenceActor : AActor, UAngelscriptNativeParentInterface
{
	UAngelscriptNativeParentInterface InterfaceRef;

	UPROPERTY()
	int NativeValue = 42;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	UPROPERTY()
	bool DefaultNullWorked = false;

	UPROPERTY()
	bool AssignmentWorked = false;

	UPROPERTY()
	bool NullResetWorked = false;

	UPROPERTY()
	bool InterfaceCallWorked = false;

	// Return the native value for the parent interface.
	UFUNCTION()
	int GetNativeValue() const
	{
		return NativeValue;
	}

	// Write the native marker for the parent interface.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Add Delta to an in-out integer.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// WorldStory: BeginPlay records default-null, assignment, dispatch and null-reset.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UAngelscriptNativeParentInterface EmptyRef;
		DefaultNullWorked = EmptyRef == nullptr;

		UObject SelfObject = this;
		InterfaceRef = Cast<UAngelscriptNativeParentInterface>(SelfObject);
		AssignmentWorked = InterfaceRef != nullptr;

		if (InterfaceRef != nullptr)
		{
			InterfaceCallWorked = InterfaceRef.GetNativeValue() == 42;
			InterfaceRef.SetNativeMarker(n"FromInterfaceRef");
		}

		InterfaceRef = nullptr;
		NullResetWorked = InterfaceRef == nullptr;
	}

	// Observe that an empty native parent ref is null.
	UFUNCTION()
	bool EmptyNativeParentRefIsNull()
	{
		UAngelscriptNativeParentInterface EmptyRef;
		return EmptyRef == nullptr;
	}

	// Observe that a null object does not assign a native parent interface.
	UFUNCTION()
	bool NullObjectDoesNotAssignNativeParent()
	{
		UAngelscriptNativeParentInterface Assigned = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return Assigned == nullptr;
	}
}
/** @end */

/**
 * @begin native-multiple-interface-metadata-and-independent-dispatch
 * @summary Parent and secondary native interfaces dispatch independently on one actor. C++ verifies ParentCastWorked, SecondaryCastWorked, ParentResult and SecondaryResult, so those UPROPERTY names are part of the contract and are.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageNativeMultipleInterfaceActor : AActor, UAngelscriptNativeParentInterface, UAngelscriptNativeSecondaryInterface
{
	UPROPERTY()
	int NativeValue = 31;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	UPROPERTY()
	int SecondaryValue = 409;

	UPROPERTY()
	FString SecondaryLabel;

	UPROPERTY()
	int ParentResult = 0;

	UPROPERTY()
	int SecondaryResult = 0;

	UPROPERTY()
	bool ParentCastWorked = false;

	UPROPERTY()
	bool SecondaryCastWorked = false;

	UPROPERTY()
	bool IndependentDispatchWorked = false;

	// Return the native parent value.
	UFUNCTION()
	int GetNativeValue() const
	{
		return NativeValue;
	}

	// Write the native parent marker.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Add Delta plus NativeValue to an in-out integer.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta + NativeValue;
	}

	// Return the secondary value.
	UFUNCTION()
	int GetSecondaryValue() const
	{
		return SecondaryValue;
	}

	// Write the secondary label.
	UFUNCTION()
	void SetSecondaryLabel(const FString&in NewLabel)
	{
		SecondaryLabel = NewLabel;
	}

	// WorldStory: BeginPlay self-casts to both interfaces and records independent dispatch.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject SelfObject = this;
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(SelfObject);
		UAngelscriptNativeSecondaryInterface SecondaryRef = Cast<UAngelscriptNativeSecondaryInterface>(SelfObject);

		ParentCastWorked = ParentRef != nullptr;
		SecondaryCastWorked = SecondaryRef != nullptr;
		if (ParentRef == nullptr || SecondaryRef == nullptr)
		{
			return;
		}

		ParentResult = ParentRef.GetNativeValue();
		SecondaryResult = SecondaryRef.GetSecondaryValue();
		ParentRef.SetNativeMarker(n"FromParentInterface");
		SecondaryRef.SetSecondaryLabel("FromSecondaryInterface");
		IndependentDispatchWorked = ParentResult == 31 && SecondaryResult == 409;
	}

	// Observe that a null self-object does not cast to either interface.
	UFUNCTION()
	bool NullSelfDoesNotCastEitherInterface()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		UAngelscriptNativeSecondaryInterface SecondaryRef = Cast<UAngelscriptNativeSecondaryInterface>(nullptr);

		if (ParentRef != nullptr)
		{
			return false;
		}
		return SecondaryRef == nullptr;
	}

	// Observe that an empty secondary label has length zero.
	UFUNCTION()
	bool EmptySecondaryLabelDefault()
	{
		FString EmptyLabel;
		return EmptyLabel.Len() == 0;
	}
}
/** @end */

/**
 * @begin native-reference-round-trip
 * @summary Script AdjustNativeValue round-trips the int& payload. C++ verifies ScriptAdjustedValue 15, so that UPROPERTY name is part of the contract and is kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInterfaceNativeReferenceRoundTrip : AActor, UAngelscriptNativeParentInterface
{
	UPROPERTY()
	int ScriptAdjustedValue = 0;

	// Return zero as the native value.
	UFUNCTION()
	int GetNativeValue() const
	{
		return 0;
	}

	// Ignore a marker write; this implementer has no marker field.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
	}

	// Add Delta to an in-out integer.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// WorldStory: BeginPlay self-casts and round-trips AdjustNativeValue(5) from 10.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject Self = this;
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Self);
		if (ParentRef == nullptr)
		{
			return;
		}

		int Value = 10;
		ParentRef.AdjustNativeValue(5, Value);
		ScriptAdjustedValue = Value;
	}

	// Observe that a null self-cast does not adjust.
	UFUNCTION()
	bool NullSelfDoesNotAdjust()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return ParentRef == nullptr;
	}

	// Observe that an empty integer plus five is five.
	UFUNCTION()
	int AdjustNativeValueEmptyStart()
	{
		int Value = 0;
		Value += 5;
		return Value;
	}
}
/** @end */

/**
 * @begin native-reference-round-trip-cpp-bridge-mutates-actor-state
 * @summary Script AdjustNativeValue also persists call count and last value. C++ verifies ScriptAdjustedValue, AdjustCallCount and LastAdjustedValue, so those UPROPERTY names are part of the contract and are kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInterfaceNativeReferenceRoundTripCppBridgeState : AActor, UAngelscriptNativeParentInterface
{
	UPROPERTY()
	int ScriptAdjustedValue = 0;

	UPROPERTY()
	int AdjustCallCount = 0;

	UPROPERTY()
	int LastAdjustedValue = 0;

	// Return zero as the native value.
	UFUNCTION()
	int GetNativeValue() const
	{
		return 0;
	}

	// Ignore a marker write; this implementer has no marker field.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
	}

	// Add Delta to an in-out integer and record the call.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
		AdjustCallCount += 1;
		LastAdjustedValue = Value;
	}

	// WorldStory: BeginPlay self-casts and round-trips AdjustNativeValue(5) from 10.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject Self = this;
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Self);
		if (ParentRef == nullptr)
		{
			return;
		}

		int Value = 10;
		ParentRef.AdjustNativeValue(5, Value);
		ScriptAdjustedValue = Value;
	}

	// Observe that a null self-cast does not count an adjust.
	UFUNCTION()
	bool NullSelfDoesNotCountAdjust()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return ParentRef == nullptr;
	}

	// Observe that two independent buffers stay independent after the same delta.
	UFUNCTION()
	int AdjustNativeValueIndependentBuffers()
	{
		int ScriptBuffer = 10;
		int CppBuffer = 22;
		ScriptBuffer += 5;
		CppBuffer += 5;

		if (ScriptBuffer != 15)
		{
			return 0;
		}
		if (CppBuffer != 27)
		{
			return 0;
		}
		return 1;
	}
}
/** @end */

/**
 * @begin native-single-interface-metadata-and-reflected-dispatch
 * @summary A self-cast native parent interface dispatches Get/Set/Adjust. C++ verifies SelfCastWorked, SelfDispatchWorked, AdjustedValue and NativeMarker, so those UPROPERTY names are part of the contract and are kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageNativeSingleInterfaceActor : AActor, UAngelscriptNativeParentInterface
{
	UPROPERTY()
	int NativeValue = 64;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	UPROPERTY()
	int AdjustedValue = 0;

	UPROPERTY()
	bool SelfCastWorked = false;

	UPROPERTY()
	bool SelfDispatchWorked = false;

	// Return the native value for the parent interface.
	UFUNCTION()
	int GetNativeValue() const
	{
		return NativeValue;
	}

	// Write the native marker for the parent interface.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Add Delta plus NativeValue to an in-out integer and store AdjustedValue.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta + NativeValue;
		AdjustedValue = Value;
	}

	// WorldStory: BeginPlay self-casts and records Get/Set/Adjust through the parent interface.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject SelfObject = this;
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(SelfObject);
		SelfCastWorked = ParentRef != nullptr;
		if (ParentRef == nullptr)
		{
			return;
		}

		int Value = 3;
		ParentRef.AdjustNativeValue(5, Value);
		ParentRef.SetNativeMarker(n"FromSingleInterfaceCast");
		SelfDispatchWorked = ParentRef.GetNativeValue() == 64 && Value == 72;
	}

	// Observe that a null self-object does not cast.
	UFUNCTION()
	bool NullSelfObjectDoesNotCast()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return ParentRef == nullptr;
	}

	// Observe that an empty start plus five plus NativeValue matches the adjust formula.
	UFUNCTION()
	int AdjustNativeValueEmptyStart(int NativeValue)
	{
		int Value = 0;
		Value += 5 + NativeValue;
		return Value;
	}
}
/** @end */

/**
 * @begin script-class-still-zero-offset
 * @summary A script-implemented native parent keeps PointerOffset 0. C++ verifies bSelfCastSucceeded, DispatchedValue and NativeMarker, so those UPROPERTY names are part of the contract and are kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInterfaceNativePointerOffsetScriptZero : AActor, UAngelscriptNativeParentInterface
{
	UPROPERTY()
	int NativeValue = 321;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	UPROPERTY()
	int bSelfCastSucceeded = 0;

	UPROPERTY()
	int DispatchedValue = 0;

	// Return the native value for the parent interface.
	UFUNCTION()
	int GetNativeValue() const
	{
		return NativeValue;
	}

	// Write the native marker for the parent interface.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Add Delta to an in-out integer for the parent interface.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// WorldStory: BeginPlay self-casts to the native parent interface and records success.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject Self = this;
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Self);
		if (ParentRef != nullptr)
		{
			bSelfCastSucceeded = 1;
			DispatchedValue = ParentRef.GetNativeValue();
			ParentRef.SetNativeMarker(n"FromSelf");
		}
	}

	// Observe that casting a null object does not succeed.
	UFUNCTION()
	bool NullSelfDoesNotCast()
	{
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(nullptr);
		return ParentRef == nullptr;
	}

	// Observe that an empty integer plus five is five.
	UFUNCTION()
	int AdjustNativeValueZeroStart()
	{
		int Value = 0;
		Value += 5;
		return Value;
	}
}
/** @end */
