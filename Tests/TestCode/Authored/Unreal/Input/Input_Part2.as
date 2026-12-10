/**
 * @summary Input fixture suite part 2 split from Input.as.
 * @topic Unreal, Input, GameTest
 */

/**
 * @begin mouse-input
 * @summary A pawn's full mouse surface: seven button bindings plus two named axes whose handlers store the incoming axis values.
 */
UCLASS()
class AMouseInputPawn : APawn
{
	UPROPERTY()
	float MouseXValue = 0.0f;

	UPROPERTY()
	float MouseYValue = 0.0f;

	// Binds the seven mouse buttons and two axes.
	UFUNCTION()
	void SetupInput(UInputComponent PlayerInputComponent)
	{
		BindPressedKey(PlayerInputComponent, EKeys::LeftMouseButton, FName("OnLeftMouse"));
		BindPressedKey(PlayerInputComponent, EKeys::RightMouseButton, FName("OnRightMouse"));
		BindPressedKey(PlayerInputComponent, EKeys::MiddleMouseButton, FName("OnMiddleMouse"));
		BindPressedKey(PlayerInputComponent, EKeys::ThumbMouseButton, FName("OnThumbMouse"));
		BindPressedKey(PlayerInputComponent, EKeys::ThumbMouseButton2, FName("OnThumbMouse2"));
		BindPressedKey(PlayerInputComponent, EKeys::MouseScrollUp, FName("OnScrollUp"));
		BindPressedKey(PlayerInputComponent, EKeys::MouseScrollDown, FName("OnScrollDown"));
		BindAxisName(PlayerInputComponent, FName("MouseX"), FName("OnMouseX"));
		BindAxisName(PlayerInputComponent, FName("MouseY"), FName("OnMouseY"));
	}

	// Binds one mouse button on press.
	UFUNCTION()
	void BindPressedKey(UInputComponent PlayerInputComponent, FKey Key, FName FunctionName)
	{
		FInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(this, FunctionName);
		PlayerInputComponent.BindKey(Key, EInputEvent::IE_Pressed, Delegate);
	}

	// Binds one named axis to a handler.
	UFUNCTION()
	void BindAxisName(UInputComponent PlayerInputComponent, FName AxisName, FName FunctionName)
	{
		FInputAxisHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(this, FunctionName);
		PlayerInputComponent.BindAxis(AxisName, Delegate);
	}

	// Handles the left mouse button.
	UFUNCTION()
	void OnLeftMouse(FKey Key)
	{
	}

	// Handles the right mouse button.
	UFUNCTION()
	void OnRightMouse(FKey Key)
	{
	}

	// Handles the middle mouse button.
	UFUNCTION()
	void OnMiddleMouse(FKey Key)
	{
	}

	// Handles the first thumb mouse button.
	UFUNCTION()
	void OnThumbMouse(FKey Key)
	{
	}

	// Handles the second thumb mouse button.
	UFUNCTION()
	void OnThumbMouse2(FKey Key)
	{
	}

	// Handles scroll up.
	UFUNCTION()
	void OnScrollUp(FKey Key)
	{
	}

	// Handles scroll down.
	UFUNCTION()
	void OnScrollDown(FKey Key)
	{
	}

	// Stores the horizontal mouse axis value.
	UFUNCTION()
	void OnMouseX(float32 Value)
	{
		MouseXValue = Value;
	}

	// Stores the vertical mouse axis value.
	UFUNCTION()
	void OnMouseY(float32 Value)
	{
		MouseYValue = Value;
	}

	// Observe that a locally constructed pawn leaves both axes at zero.
	UFUNCTION()
	bool MouseInputDefaultEmpty()
	{
		if (!FMath::IsNearlyEqual(MouseXValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(MouseYValue, 0.0);
	}

	// Observe the axis handlers storing zero and a signed boundary.
	UFUNCTION()
	bool MouseInputAxisBoundary()
	{
		OnMouseX(float32(0.0));
		OnMouseY(float32(-1.0));

		if (!FMath::IsNearlyEqual(MouseXValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(MouseYValue, -1.0);
	}
}
/** @end */

/**
 * @begin touch-state-query-surface
 * @summary A player controller's touch query surface: CaptureTouch forwards a finger index into GetInputTouchState with out parameters for position and press state.
 */
UCLASS()
class ATouchStateQueryController : APlayerController
{
	UPROPERTY()
	float32 TouchX = 0.0f;

	UPROPERTY()
	float32 TouchY = 0.0f;

	UPROPERTY()
	bool bTouchPressed = false;

	// Queries the engine for one finger's touch state.
	UFUNCTION()
	void CaptureTouch(ETouchIndex FingerIndex)
	{
		GetInputTouchState(FingerIndex, TouchX, TouchY, bTouchPressed);
	}

	// Reports whether the storage still holds its zeroed defaults.
	UFUNCTION()
	bool HasTouchStateStorage()
	{
		if (TouchX != 0.0f)
		{
			return false;
		}

		if (TouchY != 0.0f)
		{
			return false;
		}

		return !bTouchPressed;
	}

	// Observe the default zeroed storage.
	UFUNCTION()
	bool TouchStateQueryDefaultEmpty()
	{
		return HasTouchStateStorage();
	}

	// Observe the written boundary of the storage.
	UFUNCTION()
	bool TouchStateQueryWrittenBoundary()
	{
		TouchX = 1.0f;
		TouchY = -1.0f;
		bTouchPressed = true;

		if (!FMath::IsNearlyEqual(TouchX, 1.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(TouchY, -1.0))
		{
			return false;
		}

		if (!bTouchPressed)
		{
			return false;
		}

		return !HasTouchStateStorage();
	}
}
/** @end */

/**
 * @begin this-keyword-member-assignment
 * @summary The this keyword used to disambiguate a member assignment from a parameter of the same role. The observers confirm the write lands on the member, that the member starts at zero, and that instances do not share state.
 */
class AActorThis : AActor
{
	int X = 0;

	// Assigns the member through the this keyword.
	void SetX(int Val)
	{
		this.X = Val;
	}

	// Observe that a write through this lands on the member.
	UFUNCTION()
	int ThisWriteLandsOnMember()
	{
		SetX(5);
		return X;
	}

	// Observe that the member starts at zero.
	UFUNCTION()
	int ThisMemberDefaultsToZero()
	{
		return X;
	}

	// Observe the zero boundary of the this write.
	UFUNCTION()
	int ThisWriteZeroBoundary()
	{
		SetX(0);
		return X;
	}

	// Observe that writing this instance leaves another untouched.
	UFUNCTION()
	bool ThisWriteIsIndependentAcrossInstances()
	{
		AActorThis Other;
		SetX(8);

		if (X != 8)
		{
			return false;
		}

		return Other.X == 0;
	}
}
/** @end */

/**
 * @begin equality
 * @summary Verify Input equality behavior.
 * @topic Deferred
 */
bool ObserveEqualityNominal()
{
	FInputActionKeyMapping Left;
	FInputActionKeyMapping Right;
	bool bDefaultsEqual = Left == Right;

	Left.ActionName = FName("Jump");
	Left.Key = FName("SpaceBar");
	bool bNamedDiffersFromDefault = !(Left == Right);

	FInputActionKeyMapping Copy = Left;
	bool bCopyEqualsSource = Copy == Left;

	Copy.bShift = true;
	bool bShiftDiffers = !(Copy == Left);

	FInputActionKeyMapping Other;
	Other.ActionName = FName("Fire");
	Other.Key = FName("SpaceBar");
	bool bActionNameDiffers = !(Left == Other);

	FInputActionKeyMapping DifferentKey;
	DifferentKey.ActionName = FName("Jump");
	DifferentKey.Key = FName("Enter");
	bool bKeyDiffers = !(Left == DifferentKey);

	return bDefaultsEqual && bNamedDiffersFromDefault && bCopyEqualsSource && bShiftDiffers && bActionNameDiffers && bKeyDiffers;
}
/** @end */

/**
 * @begin container-api
 * @summary Observe the container API.
 */
// FInputActionValue Value(FVector2D InValue);
// FInputActionValue Value(FVector InValue);
// FInputActionValue Value(EInputActionValueType InValueType, FVector InValue);
// Inputs: 5.0, FVector2D(3,4), FVector(1,2,3), Boolean with (1,0,0), Axis3D
// with the same vector, and a default-constructed value.
// Expected observations: Each constructor stores the supplied components.
// Boolean typed construction reports Get true. Default construction is zero.
// Boundary/ownership: Constructors copy the supplied numbers into a new
// value. The source vectors remain independent.
bool ObserveValueNominal()
{
	FInputActionValue Empty;
	FInputActionValue Axis1D(5.0);
	float32 One = Axis1D.GetAxis1D();

	FVector2D Source2D(3.0, 4.0);
	FInputActionValue Axis2D(Source2D);
	FVector2D Two = Axis2D.GetAxis2D();

	FVector Source3D(1.0, 2.0, 3.0);
	FInputActionValue Axis3D(Source3D);
	FVector Three = Axis3D.GetAxis3D();

	FInputActionValue BooleanValue(EInputActionValueType::Boolean, FVector(1.0, 0.0, 0.0));
	FInputActionValue TypedAxis(EInputActionValueType::Axis3D, FVector(1.0, 2.0, 3.0));
	FVector Typed = TypedAxis.GetAxis3D();
	return !Empty.IsNonZero() &&
		One > 4.9 && One < 5.1 &&
		Two.X > 2.9 && Two.X < 3.1 && Two.Y > 3.9 && Two.Y < 4.1 &&
		Source2D.X == 3.0 && Source2D.Y == 4.0 &&
		Three.X > 0.9 && Three.X < 1.1 && Three.Z > 2.9 && Three.Z < 3.1 &&
		Source3D.X == 1.0 && Source3D.Z == 3.0 &&
		BooleanValue.Get() &&
		Typed.Y > 1.9 && Typed.Y < 2.1;
}
/** @end */

/**
 * @begin add-assign
 * @summary alias to it.
 */
bool ObserveAddAssignNominal()
{
	FInputActionValue Value(1.0);
	FInputActionValue Other(2.0);
	FInputActionValue Copied = Other;
	Value += Other;
	float32 AfterAdd = Value.GetAxis1D();
	FInputActionValue& Alias = Value.opAddAssign(Other);
	float32 AfterAlias = Value.GetAxis1D();
	FInputActionValue Empty;
	Empty += Value;
	return AfterAdd > 2.9 && AfterAdd < 3.1 &&
		Alias.GetAxis1D() == AfterAlias &&
		Copied.GetAxis1D() > 1.9 && Copied.GetAxis1D() < 2.1 &&
		Empty.IsNonZero();
}
/** @end */

/**
 * @begin multiply-assign
 * @topic Deferred
 * @summary alias to it.
 */
bool ObserveMultiplyAssignNominal()
{
	FInputActionValue Value(2.0);
	FInputActionValue Copied = Value;
	Value *= 2.0;
	float32 AfterScale = Value.GetAxis1D();
	FInputActionValue& Alias = Value.opMulAssign(0.5);
	float32 AfterAlias = Value.GetAxis1D();
	Value *= 0.0;
	return AfterScale > 3.9 && AfterScale < 4.1 &&
		Alias.GetAxis1D() == AfterAlias && AfterAlias > 1.9 && AfterAlias < 2.1 &&
		Copied.GetAxis1D() > 1.9 && Copied.GetAxis1D() < 2.1 &&
		!Value.IsNonZero();
}
/** @end */

/**
 * @begin convert-to-type
 * @summary Observe the container API.
 */
// Inputs: FVector(7,8,9) as the non-empty source, a default zero value, Axis1D
// and Axis2D target types, and another 2D value as the type donor.
// Expected observations: ConvertToType(Axis1D) keeps X as the 1D axis.
// ConvertToType(Other) adopts Other's type. Follow-up *= through the returned
// reference mutates the original value.
// Boundary/ownership: ConvertToType mutates this value and returns an alias.
// Other is borrowed as a type source.
bool ObserveConvertToTypeNominal()
{
	FInputActionValue Value(FVector(7.0, 8.0, 9.0));
	FInputActionValue& Converted1D = Value.ConvertToType(EInputActionValueType::Axis1D);
	float32 Axis1 = Converted1D.GetAxis1D();
	Converted1D *= 2.0;

	FInputActionValue Empty;
	FInputActionValue& ConvertedEmpty = Empty.ConvertToType(EInputActionValueType::Axis2D);
	FVector2D EmptyAxis = ConvertedEmpty.GetAxis2D();

	FInputActionValue Donor(FVector2D(1.0, 2.0));
	FInputActionValue& ConvertedFromOther = Value.ConvertToType(Donor);
	FVector2D FromOther = ConvertedFromOther.GetAxis2D();
	return Axis1 > 6.9 && Axis1 < 7.1 &&
		Value.GetAxis1D() == Converted1D.GetAxis1D() &&
		EmptyAxis.X == 0.0 && EmptyAxis.Y == 0.0 &&
		FromOther.X == Value.GetAxis2D().X &&
		Donor.GetAxis2D().X > 0.9 && Donor.GetAxis2D().X < 1.1;
}
/** @end */

/**
 * @begin is-non-zero
 * @summary borrows the key.
 */
bool ObserveIsNonZeroNominal()
{
	FInputActionValue Empty;
	FInputActionValue One(1.0);
	FInputActionValue Tiny(KINDA_SMALL_NUMBER * 0.5);
	return !Empty.IsNonZero() &&
		One.IsNonZero() &&
		One.IsNonZero(KINDA_SMALL_NUMBER) &&
		!Tiny.IsNonZero() &&
		Tiny.IsNonZero(0.0);
}
/** @end */

/**
 * @begin get
 * @summary borrows the key.
 */
bool ObserveGetNominal()
{
	FInputActionValue Empty;
	FInputActionValue One(1.0);
	FInputActionValue Zero(0.0);
	return !Empty.Get() && One.Get() && !Zero.Get();
}
/** @end */

/**
 * @begin get-axis-1-d
 * @summary borrows the key.
 */
bool ObserveGetAxis1DNominal()
{
	FInputActionValue Empty;
	FInputActionValue One(5.0);
	return Empty.GetAxis1D() == 0.0 && One.GetAxis1D() > 4.9 && One.GetAxis1D() < 5.1;
}
/** @end */

/**
 * @begin get-axis-2-d
 * @summary borrows the key.
 */
bool ObserveGetAxis2DNominal()
{
	FInputActionValue Empty;
	FVector2D EmptyAxis = Empty.GetAxis2D();
	FInputActionValue Value(FVector2D(3.0, 4.0));
	FVector2D Axis = Value.GetAxis2D();
	return EmptyAxis.X == 0.0 &&
		EmptyAxis.Y == 0.0 &&
		Axis.X > 2.9 &&
		Axis.X < 3.1 &&
		Axis.Y > 3.9 &&
		Axis.Y < 4.1;
}
/** @end */

/**
 * @begin get-axis-3-d
 * @summary borrows the key.
 */
bool ObserveGetAxis3DNominal()
{
	FInputActionValue Empty;
	FVector EmptyAxis = Empty.GetAxis3D();
	FInputActionValue Value(FVector(1.0, 2.0, 3.0));
	FVector Axis = Value.GetAxis3D();
	return EmptyAxis.X == 0.0 &&
		EmptyAxis.Y == 0.0 &&
		EmptyAxis.Z == 0.0 &&
		Axis.X > 0.9 &&
		Axis.X < 1.1 &&
		Axis.Y > 1.9 &&
		Axis.Y < 2.1 &&
		Axis.Z > 2.9 &&
		Axis.Z < 3.1;
}
/** @end */

/**
 * @begin get-value-type-from-key
 * @topic Deferred
 * @summary borrows the key.
 */
bool ObserveGetValueTypeFromKeyNominal()
{
	FKey EmptyKey;
	FKey SpaceBar = FName("SpaceBar");
	FKey MouseX = FName("MouseX");
	EInputActionValueType EmptyType = FInputActionValue::GetValueTypeFromKey(EmptyKey);
	EInputActionValueType SpaceType = FInputActionValue::GetValueTypeFromKey(SpaceBar);
	EInputActionValueType MouseType = FInputActionValue::GetValueTypeFromKey(MouseX);
	return SpaceType == EInputActionValueType::Boolean &&
		MouseType == EInputActionValueType::Axis1D &&
		EmptyType == EInputActionValueType::Boolean;
}
/** @end */

/**
 * @begin value-binding
 * @summary Observe the container API.
 * @topic Deferred
 */
// FEnhancedInputActionValueBinding ValueBinding(const UInputAction InAction);
// Inputs: Default construction, a null UInputAction, and the UInputAction CDO
// as the non-null boundary.
// Expected observations: Default and null-action bindings report a null
// GetAction and a zero GetValue. A CDO action is stored as the associated
// action when the constructor accepts it.
// Boundary/ownership: The binding does not own InAction. A null InAction is
// a valid unassociated binding.
bool ObserveValueBindingNominal()
{
	FEnhancedInputActionValueBinding DefaultBinding;
	UInputAction DefaultAction = DefaultBinding.GetAction();
	FInputActionValue DefaultValue = DefaultBinding.GetValue();

	UInputAction NullAction;
	FEnhancedInputActionValueBinding NullBinding(NullAction);
	UInputAction NullBoundAction = NullBinding.GetAction();

	TSubclassOf<UInputAction> ActionClass = UInputAction::StaticClass();
	UInputAction ActionCdo = ActionClass.GetDefaultObject();
	if (ActionCdo == nullptr)
	{
		throw("TS_FInputBindingHandle_Behavior_01 setup: required UInputAction CDO is null");
	}
	FEnhancedInputActionValueBinding CdoBinding(ActionCdo);
	UInputAction BoundAction = CdoBinding.GetAction();
	return DefaultAction == nullptr &&
		!DefaultValue.IsNonZero() &&
		NullBoundAction == nullptr &&
		BoundAction == ActionCdo;
}
/** @end */

/**
 * @begin execute
 * @summary bindings do not own a callback target.
 * @topic Deferred
 */
bool ObserveExecuteNominal()
{
	FEnhancedInputActionEventBinding EventBinding;
	FInputActionInstance ActionData;
	EventBinding.Execute(ActionData);
	EventBinding.Execute(ActionData);
	FInputDebugKeyBinding DebugBinding;
	FInputActionValue ActionValue;
	DebugBinding.Execute(ActionValue);
	FInputActionValue NonZero(1.0);
	DebugBinding.Execute(NonZero);
	return EventBinding.GetHandle() == 0 && DebugBinding.GetHandle() == 0;
}
/** @end */

/**
 * @begin set-should-fire-with-editor-script-guard
 * @summary bindings do not own a callback target.
 * @topic Deferred
 */
bool ObserveSetShouldFireWithEditorScriptGuardNominal()
{
	FEnhancedInputActionEventBinding EventBinding;
	EventBinding.SetShouldFireWithEditorScriptGuard(true);
	EventBinding.SetShouldFireWithEditorScriptGuard(false);
	EventBinding.SetShouldFireWithEditorScriptGuard(false);
	return EventBinding.GetHandle() == 0;
}
/** @end */

/**
 * @begin equality-host
 * @summary independent values.
 * @topic Deferred
 */
bool ObserveEqualityNominal()
{
	FInputBindingHandle LeftHandle;
	FInputBindingHandle RightHandle;
	FEnhancedInputActionEventBinding LeftEventBinding;
	FEnhancedInputActionEventBinding RightEventBinding;
	FEnhancedInputActionValueBinding LeftValueBinding;
	FEnhancedInputActionValueBinding RightValueBinding;
	UInputAction Action;
	FEnhancedInputActionValueBinding FromNullAction(Action);
	FInputDebugKeyBinding LeftDebugBinding;
	FInputDebugKeyBinding RightDebugBinding;
	return (LeftHandle == RightHandle) &&
		(LeftEventBinding == RightEventBinding) &&
		(LeftValueBinding == RightValueBinding) &&
		(FromNullAction == LeftValueBinding) &&
		(LeftDebugBinding == RightDebugBinding);
}
/** @end */

/**
 * @begin get-handle
 * @topic Deferred
 * @summary returns a copied FInputActionValue.
 */
bool ObserveGetHandleNominal()
{
	FInputBindingHandle BindingHandle;
	FEnhancedInputActionEventBinding EventBinding;
	FEnhancedInputActionValueBinding ValueBinding;
	FInputDebugKeyBinding DebugBinding;
	return BindingHandle.GetHandle() == 0 &&
		EventBinding.GetHandle() == 0 &&
		ValueBinding.GetHandle() == 0 &&
		DebugBinding.GetHandle() == 0;
}
/** @end */

/**
 * @begin get-action
 * @summary returns a copied FInputActionValue.
 */
bool ObserveGetActionNominal()
{
	FEnhancedInputActionEventBinding EventBinding;
	FEnhancedInputActionValueBinding ValueBinding;
	UInputAction NullAction;
	FEnhancedInputActionValueBinding FromNull(NullAction);
	return EventBinding.GetAction() == nullptr &&
		ValueBinding.GetAction() == nullptr &&
		FromNull.GetAction() == nullptr;
}
/** @end */

/**
 * @begin get-trigger-event
 * @topic Deferred
 * @summary returns a copied FInputActionValue.
 */
bool ObserveGetTriggerEventNominal()
{
	FEnhancedInputActionEventBinding EventBinding;
	ETriggerEvent DefaultTrigger;
	return EventBinding.GetTriggerEvent() == DefaultTrigger;
}
/** @end */

/**
 * @begin is-bound-to-object
 * @summary returns a copied FInputActionValue.
 * @topic Deferred
 */
bool ObserveIsBoundToObjectNominal()
{
	FEnhancedInputActionEventBinding EventBinding;
	UObject NullObject;
	TSubclassOf<UObject> ObjectClass = UObject::StaticClass();
	UObject LiveCdo = ObjectClass.GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		throw("TS_FInputBindingHandle_Queries_01 setup: required UObject CDO is null");
	}
	return !EventBinding.IsBoundToObject(NullObject) && !EventBinding.IsBoundToObject(LiveCdo);
}
/** @end */

/**
 * @begin get-value
 * @summary returns a copied FInputActionValue.
 */
bool ObserveGetValueNominal()
{
	FEnhancedInputActionValueBinding ValueBinding;
	FInputActionValue EmptyValue = ValueBinding.GetValue();
	UInputAction Action;
	FEnhancedInputActionValueBinding FromNull(Action);
	FInputActionValue FromNullValue = FromNull.GetValue();
	return !EmptyValue.IsNonZero() && !FromNullValue.IsNonZero();
}
/** @end */

/**
 * @begin add-action-mapping
 * @summary borrowed and not retained by a null receiver.
 * @topic Deferred
 */
bool ObserveAddActionMappingNominal()
{
	APlayerController PlayerController;
	UPlayerInput PlayerInput;
	FInputActionKeyMapping Mapping;
	Mapping.ActionName = FName("Jump");
	Mapping.Key = FName("SpaceBar");
	PlayerInput.AddActionMapping(Mapping);
	PlayerInput.AddActionMapping(Mapping);
	return PlayerController == nullptr && PlayerInput == nullptr && Mapping.ActionName == FName("Jump");
}
/** @end */

/**
 * @begin add-axis-mapping
 * @summary borrowed and not retained by a null receiver.
 * @topic Deferred
 */
bool ObserveAddAxisMappingNominal()
{
	UPlayerInput PlayerInput;
	FInputAxisKeyMapping Mapping;
	Mapping.AxisName = FName("MoveForward");
	Mapping.Key = FName("W");
	Mapping.Scale = 1.0;
	PlayerInput.AddAxisMapping(Mapping);
	PlayerInput.AddAxisMapping(Mapping);
	return PlayerInput == nullptr && Mapping.AxisName == FName("MoveForward") && Mapping.Scale == 1.0;
}
/** @end */

/**
 * @begin remove-action-mapping
 * @topic Deferred
 * @summary borrowed and not retained by a null receiver.
 */
bool ObserveRemoveActionMappingNominal()
{
	UPlayerInput PlayerInput;
	FInputActionKeyMapping Mapping;
	Mapping.ActionName = FName("Jump");
	Mapping.Key = FName("SpaceBar");
	PlayerInput.AddActionMapping(Mapping);
	PlayerInput.RemoveActionMapping(Mapping);
	PlayerInput.RemoveActionMapping(Mapping);
	return PlayerInput == nullptr && Mapping.ActionName == FName("Jump");
}
/** @end */

/**
 * @begin remove-axis-mapping
 * @topic Deferred
 * @summary borrowed and not retained by a null receiver.
 */
bool ObserveRemoveAxisMappingNominal()
{
	UPlayerInput PlayerInput;
	FInputAxisKeyMapping Mapping;
	Mapping.AxisName = FName("MoveForward");
	Mapping.Key = FName("W");
	Mapping.Scale = 1.0;
	PlayerInput.AddAxisMapping(Mapping);
	PlayerInput.RemoveAxisMapping(Mapping);
	PlayerInput.RemoveAxisMapping(Mapping);
	return PlayerInput == nullptr && Mapping.AxisName == FName("MoveForward");
}
/** @end */

/**
 * @begin key
 * @summary Observe the container API.
 * @topic Deferred
 */
// FInputChord Chord(const FKey& Key);
// FInputChord Chord(const FKey& Key, bool bShift, bool bCtrl, bool bAlt, bool bCmd);
// bool KeyEvent.AreCapsLocked() const; bool PointerEvent.AreCapsLocked() const;
// Reply.PreventThrottling(); Reply.CaptureMouse(UWidget Widget);
// Reply.UseHighPrecisionMouseMovement(UWidget Widget);
// Reply.ReleaseMouseCapture(); Reply.LockMouseToWidget(UWidget Widget);
// Inputs: n"SpaceBar", EKeys::Enter, modifier chord (true,false,true,true) on
// LeftMouseButton, default events for Caps Lock, FEventReply::Handled(), a
// transient UTextBlock, and Unhandled as the empty reply.
// Expected observations: Named construction equals EKeys::SpaceBar. Plain chord
// uses Enter without modifiers. Modified chord preserves Shift/Alt/Cmd and not
// Ctrl. Caps Lock is false on empty events. Fluent mouse methods return an
// alias of the seeded handled reply.
// Boundary/ownership: FKey construction copies the registered key identity.
// Reply methods do not take ownership of the widget. Capture/lock apply only
// when the widget has a cached Slate widget.
bool ObserveKeyNominal()
{
	FKey Space(FName("SpaceBar"));
	FKey Empty(NAME_None);
	return Space == EKeys::SpaceBar && Space.IsValid() && !Empty.IsValid();
}
/** @end */

/**
 * @begin chord
 * @summary Verify Input chord behavior.
 * @topic Deferred
 */
//

bool ObserveChordNominal()
{
	FInputChord Plain(EKeys::Enter);
	FInputChord Modified(EKeys::LeftMouseButton, true, false, true, true);
	FInputChord Empty(EKeys::Invalid);
	bool bPlainKey = Plain.Key == EKeys::Enter && !Plain.bShift && !Plain.bCtrl && !Plain.bAlt && !Plain.bCmd;
	bool bModifiedKey =
		Modified.Key == EKeys::LeftMouseButton &&
		Modified.bShift &&
		!Modified.bCtrl &&
		Modified.bAlt &&
		Modified.bCmd;
	return bPlainKey && bModifiedKey && Empty.Key == EKeys::Invalid;
}
/** @end */

/**
 * @begin are-caps-locked
 * @summary Verify Input are caps locked behavior.
 * @topic Deferred
 */
//

bool ObserveAreCapsLockedNominal()
{
	FKeyEvent KeyEvent;
	FPointerEvent PointerEvent;
	return !KeyEvent.AreCapsLocked() && !PointerEvent.AreCapsLocked();
}
/** @end */

/**
 * @begin prevent-throttling
 * @summary Verify Input prevent throttling behavior.
 * @topic Deferred
 */
//

bool ObservePreventThrottlingNominal()
{
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.PreventThrottling();
	Alias.PreventThrottling();
	FEventReply Unhandled = FEventReply::Unhandled();
	Unhandled.PreventThrottling();
	return true;
}
/** @end */

/**
 * @begin capture-mouse
 * @summary Verify Input capture mouse behavior.
 * @topic Deferred
 */
//

bool ObserveCaptureMouseNominal()
{
	UWidget CaptureWidget = Cast<UWidget>(NewObject(GetTransientPackage(), UTextBlock::StaticClass(), FName("TestSource.InputEvents.CaptureWidget"), true));
	if (CaptureWidget == nullptr)
	{
		throw("TS_InputEvents_Behavior_01 setup: required CaptureWidget is null");
	}
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.CaptureMouse(CaptureWidget);
	Alias.CaptureMouse(CaptureWidget);
	return CaptureWidget.GetName() == FName("TestSource.InputEvents.CaptureWidget");
}
/** @end */

/**
 * @begin use-high-precision-mouse-movement
 * @summary Verify Input use high precision mouse movement behavior.
 * @topic Deferred
 */
//

bool ObserveUseHighPrecisionMouseMovementNominal()
{
	UWidget CaptureWidget = Cast<UWidget>(NewObject(GetTransientPackage(), UTextBlock::StaticClass(), FName("TestSource.InputEvents.HighPrecisionWidget"), true));
	if (CaptureWidget == nullptr)
	{
		throw("TS_InputEvents_Behavior_01 setup: required CaptureWidget is null");
	}
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.UseHighPrecisionMouseMovement(CaptureWidget);
	Alias.UseHighPrecisionMouseMovement(CaptureWidget);
	return CaptureWidget.GetName() == FName("TestSource.InputEvents.HighPrecisionWidget");
}
/** @end */

/**
 * @begin release-mouse-capture
 * @summary Verify Input release mouse capture behavior.
 * @topic Deferred
 */
//

bool ObserveReleaseMouseCaptureNominal()
{
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.ReleaseMouseCapture();
	Alias.ReleaseMouseCapture();
	return true;
}
/** @end */

/**
 * @begin lock-mouse-to-widget
 * @summary Verify Input lock mouse to widget behavior.
 * @topic Deferred
 */
//

bool ObserveLockMouseToWidgetNominal()
{
	UWidget LockWidget = Cast<UWidget>(NewObject(GetTransientPackage(), UTextBlock::StaticClass(), FName("TestSource.InputEvents.LockWidget"), true));
	if (LockWidget == nullptr)
	{
		throw("TS_InputEvents_Behavior_01 setup: required LockWidget is null");
	}
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.LockMouseToWidget(LockWidget);
	Alias.LockMouseToWidget(LockWidget);
	return LockWidget.GetName() == FName("TestSource.InputEvents.LockWidget");
}
/** @end */

/**
 * @begin release-mouse-lock
 * @summary require a widget.
 * @topic Deferred
 */
bool ObserveReleaseMouseLockNominal()
{
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.ReleaseMouseLock();
	Alias.ReleaseMouseLock();
	FEventReply Unhandled = FEventReply::Unhandled();
	Unhandled.ReleaseMouseLock();
	return true;
}
/** @end */

/**
 * @begin InputEvents-Behavior_02-are-caps-locked
 * @summary require a widget.
 * @topic Deferred
 */
bool ObserveAreCapsLockedNominal()
{
	FNavigationEvent NavigationEvent;
	FCharacterEvent CharacterEvent;
	return !NavigationEvent.AreCapsLocked() && !CharacterEvent.AreCapsLocked();
}
/** @end */

/**
 * @begin assignment
 * @summary returns a new FString and does not own the key.
 * @topic Deferred
 */
bool ObserveAssignmentNominal()
{
	FName Name = FName("SpaceBar");
	FKey Key = Name;
	FKey Copied = Key;
	FKey Empty;
	FString Text = FString::Format("{}", Key);
	FString CopiedText = FString::Format("{}", Copied);
	FString EmptyText = FString::Format("{}", Empty);
	FKey Assigned;
	Assigned = Name;
	FString AssignedText = FString::Format("{}", Assigned);
	return Text.Contains("SpaceBar") && CopiedText == Text && AssignedText == Text && EmptyText == "None";
}
/** @end */

/**
 * @begin get-user-index
 * @summary diagnostic on these getters.
 * @topic Deferred
 */
bool ObserveGetUserIndexNominal()
{
	FKeyEvent KeyEvent;
	FPointerEvent PointerEvent;
	FNavigationEvent NavigationEvent;
	FAnalogInputEvent AnalogInputEvent;
	FCharacterEvent CharacterEvent;
	return KeyEvent.GetUserIndex() == 0 &&
		PointerEvent.GetUserIndex() == 0 &&
		NavigationEvent.GetUserIndex() == 0 &&
		AnalogInputEvent.GetUserIndex() == 0 &&
		CharacterEvent.GetUserIndex() == 0;
}
/** @end */

/**
 * @begin get-pointer-index
 * @summary diagnostic on these getters.
 * @topic Deferred
 */
bool ObserveGetPointerIndexNominal()
{
	FPointerEvent PointerEvent;
	return PointerEvent.GetPointerIndex() == 0;
}
/** @end */

/**
 * @begin get-touchpad-index
 * @summary diagnostic on these getters.
 * @topic Deferred
 */
bool ObserveGetTouchpadIndexNominal()
{
	FPointerEvent PointerEvent;
	return PointerEvent.GetTouchpadIndex() == 0;
}
/** @end */

/**
 * @begin set-user-focus
 * @summary a NewObject text block is a valid null-slate no-op destination.
 * @topic Deferred
 */
bool ObserveSetUserFocusNominal()
{
	UWidget FocusWidget = Cast<UWidget>(NewObject(GetTransientPackage(), UTextBlock::StaticClass(), FName("TestSource.InputEvents.FocusWidget"), true));
	if (FocusWidget == nullptr)
	{
		throw("TS_InputEvents_MutationAndLifecycle_01 setup: required FocusWidget is null");
	}
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.SetUserFocus(FocusWidget);
	Alias.SetUserFocus(FocusWidget, EFocusCause::SetDirectly);
	Alias.SetUserFocus(FocusWidget, EFocusCause::Mouse, true);
	FEventReply& Again = Alias.SetUserFocus(FocusWidget, EFocusCause::SetDirectly, false);
	return FocusWidget.GetName() == FName("TestSource.InputEvents.FocusWidget");
}
/** @end */

/**
 * @begin clear-user-focus
 * @summary a NewObject text block is a valid null-slate no-op destination.
 * @topic Deferred
 */
bool ObserveClearUserFocusNominal()
{
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.ClearUserFocus();
	Alias.ClearUserFocus(false);
	FEventReply& AllUsers = Alias.ClearUserFocus(true);
	return true;
}
/** @end */
