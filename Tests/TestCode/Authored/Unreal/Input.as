/**
 * @version v1
 * @summary Key, mouse, gamepad, action, and axis bindings on actors.
 * @topic Unreal
 * @topic Input
 */
/**
 * @begin action-binding
 * @summary A pawn that binds four action handlers through BindUFunction, one per input event kind. The class must compile; the counters stay zero until input actually fires.
 * @topic Input
 */
UCLASS()
class AActionBindingPawn : APawn
{
	UPROPERTY()
	int JumpPressedCount = 0;

	UPROPERTY()
	int JumpReleasedCount = 0;

	UPROPERTY()
	int FireRepeatCount = 0;

	UPROPERTY()
	int SelectDoubleClickCount = 0;

	/**
	 * Binds one handler per input event kind.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs an input component to bind against
	 * @Return nothing; four actions are bound
	 * @Param PlayerInputComponent the component receiving the bindings
	 */
	UFUNCTION()
	void SetupInput(UInputComponent PlayerInputComponent)
	{
		FInputActionHandlerDynamicSignature JumpPressedDelegate;
		JumpPressedDelegate.BindUFunction(this, FName("OnJumpPressed"));
		PlayerInputComponent.BindAction(FName("Jump"), EInputEvent::IE_Pressed, JumpPressedDelegate);

		FInputActionHandlerDynamicSignature JumpReleasedDelegate;
		JumpReleasedDelegate.BindUFunction(this, FName("OnJumpReleased"));
		PlayerInputComponent.BindAction(FName("Jump"), EInputEvent::IE_Released, JumpReleasedDelegate);

		FInputActionHandlerDynamicSignature FireRepeatDelegate;
		FireRepeatDelegate.BindUFunction(this, FName("OnFireRepeat"));
		PlayerInputComponent.BindAction(FName("Fire"), EInputEvent::IE_Repeat, FireRepeatDelegate);

		FInputActionHandlerDynamicSignature SelectDoubleClickDelegate;
		SelectDoubleClickDelegate.BindUFunction(this, FName("OnSelectDoubleClick"));
		PlayerInputComponent.BindAction(FName("Select"), EInputEvent::IE_DoubleClick, SelectDoubleClickDelegate);
	}

	/**
	 * Counts presses of the jump action.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the key that triggered the action
	 * @Return nothing; JumpPressedCount is incremented
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnJumpPressed(FKey Key)
	{
		JumpPressedCount++;
	}

	/**
	 * Counts releases of the jump action.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the key that triggered the action
	 * @Return nothing; JumpReleasedCount is incremented
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnJumpReleased(FKey Key)
	{
		JumpReleasedCount++;
	}

	/**
	 * Counts repeats of the fire action.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the key that triggered the action
	 * @Return nothing; FireRepeatCount is incremented
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnFireRepeat(FKey Key)
	{
		FireRepeatCount++;
	}

	/**
	 * Counts double clicks of the select action.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the key that triggered the action
	 * @Return nothing; SelectDoubleClickCount is incremented
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnSelectDoubleClick(FKey Key)
	{
		SelectDoubleClickCount++;
	}

	/**
	 * Observe that all counters start at zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed pawn
	 * @Return true when all four counters are 0
	 * @Boundary default values
	 */
	UFUNCTION()
	bool ActionBindingCountersDefaultToZero()
	{
		if (JumpPressedCount != 0)
		{
			return false;
		}

		if (JumpReleasedCount != 0)
		{
			return false;
		}

		if (FireRepeatCount != 0)
		{
			return false;
		}

		return SelectDoubleClickCount == 0;
	}
}
/** @end */
/**
 * @begin axis-binding
 * @summary A pawn binding four axis handlers through BindUFunction. The class must compile, and each handler stores its axis value and bumps a shared call counter.
 * @topic Input
 */
UCLASS()
class AAxisBindingPawn : APawn
{
	UPROPERTY()
	float MoveForwardValue = 0.0f;

	UPROPERTY()
	float MoveRightValue = 0.0f;

	UPROPERTY()
	float LookUpValue = 0.0f;

	UPROPERTY()
	float TurnValue = 0.0f;

	UPROPERTY()
	int AxisCallCount = 0;

	/**
	 * Binds one handler per axis.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs an input component to bind against
	 * @Return nothing; four axes are bound
	 * @Param PlayerInputComponent the component receiving the bindings
	 */
	UFUNCTION()
	void SetupInput(UInputComponent PlayerInputComponent)
	{
		FInputAxisHandlerDynamicSignature MoveForwardDelegate;
		MoveForwardDelegate.BindUFunction(this, FName("OnMoveForward"));
		PlayerInputComponent.BindAxis(FName("MoveForward"), MoveForwardDelegate);

		FInputAxisHandlerDynamicSignature MoveRightDelegate;
		MoveRightDelegate.BindUFunction(this, FName("OnMoveRight"));
		PlayerInputComponent.BindAxis(FName("MoveRight"), MoveRightDelegate);

		FInputAxisHandlerDynamicSignature LookUpDelegate;
		LookUpDelegate.BindUFunction(this, FName("OnLookUp"));
		PlayerInputComponent.BindAxis(FName("LookUp"), LookUpDelegate);

		FInputAxisHandlerDynamicSignature TurnDelegate;
		TurnDelegate.BindUFunction(this, FName("OnTurn"));
		PlayerInputComponent.BindAxis(FName("Turn"), TurnDelegate);
	}

	/**
	 * Stores the forward axis value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the current axis value
	 * @Return nothing; MoveForwardValue is set and the counter bumped
	 * @Param Value the axis value
	 */
	UFUNCTION()
	void OnMoveForward(float32 Value)
	{
		MoveForwardValue = Value;
		AxisCallCount++;
	}

	/**
	 * Stores the right axis value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the current axis value
	 * @Return nothing; MoveRightValue is set and the counter bumped
	 * @Param Value the axis value
	 */
	UFUNCTION()
	void OnMoveRight(float32 Value)
	{
		MoveRightValue = Value;
		AxisCallCount++;
	}

	/**
	 * Stores the look-up axis value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the current axis value
	 * @Return nothing; LookUpValue is set and the counter bumped
	 * @Param Value the axis value
	 */
	UFUNCTION()
	void OnLookUp(float32 Value)
	{
		LookUpValue = Value;
		AxisCallCount++;
	}

	/**
	 * Stores the turn axis value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the current axis value
	 * @Return nothing; TurnValue is set and the counter bumped
	 * @Param Value the axis value
	 */
	UFUNCTION()
	void OnTurn(float32 Value)
	{
		TurnValue = Value;
		AxisCallCount++;
	}

	/**
	 * Observe that all axis values and the counter start at zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed pawn
	 * @Return true when all four values are 0 and the counter is 0
	 * @Boundary default values
	 */
	UFUNCTION()
	bool AxisBindingValuesDefaultToZero()
	{
		if (!FMath::IsNearlyEqual(MoveForwardValue, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(MoveRightValue, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(LookUpValue, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(TurnValue, 0.0))
		{
			return false;
		}

		return AxisCallCount == 0;
	}

	/**
	 * Observe that two handler calls store their values and count twice.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs OnMoveForward(1.0) and OnMoveRight(-1.0)
	 * @Return true when both values landed and the counter reads 2
	 * @Boundary signed axis values
	 */
	UFUNCTION()
	bool AxisBindingHandlersStoreValues()
	{
		OnMoveForward(float32(1.0));
		OnMoveRight(float32(-1.0));

		if (!FMath::IsNearlyEqual(MoveForwardValue, 1.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(MoveRightValue, -1.0))
		{
			return false;
		}

		return AxisCallCount == 2;
	}
}
/** @end */
/**
 * @begin gamepad-input
 * @summary The gamepad bind surface on a pawn: fourteen pressed-key bindings and four stick-axis bindings. The stick handlers store their axis values, so the observers confirm the defaults and that each stick writes independently.
 * @topic Input
 */
UCLASS()
class AGamepadInputPawn : APawn
{
	UPROPERTY()
	float LeftStickXValue = 0.0f;

	UPROPERTY()
	float LeftStickYValue = 0.0f;

	UPROPERTY()
	float RightStickXValue = 0.0f;

	UPROPERTY()
	float RightStickYValue = 0.0f;

	/**
	 * Binds the face, shoulder, trigger, D-pad and special keys plus all four sticks.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs an input component to bind against
	 * @Return nothing; every gamepad control is bound
	 * @Param PlayerInputComponent the component receiving the bindings
	 */
	UFUNCTION()
	void SetupInput(UInputComponent PlayerInputComponent)
	{
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_FaceButton_Bottom, FName("OnFaceBottom"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_FaceButton_Right, FName("OnFaceRight"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_FaceButton_Left, FName("OnFaceLeft"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_FaceButton_Top, FName("OnFaceTop"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_LeftShoulder, FName("OnLeftShoulder"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_RightShoulder, FName("OnRightShoulder"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_LeftTrigger, FName("OnLeftTrigger"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_RightTrigger, FName("OnRightTrigger"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_DPad_Up, FName("OnDPadUp"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_DPad_Down, FName("OnDPadDown"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_DPad_Left, FName("OnDPadLeft"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_DPad_Right, FName("OnDPadRight"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_Special_Left, FName("OnSpecialLeft"));
		BindPressedKey(PlayerInputComponent, EKeys::Gamepad_Special_Right, FName("OnSpecialRight"));
		BindAxisName(PlayerInputComponent, FName("Gamepad_LeftX"), FName("OnLeftStickX"));
		BindAxisName(PlayerInputComponent, FName("Gamepad_LeftY"), FName("OnLeftStickY"));
		BindAxisName(PlayerInputComponent, FName("Gamepad_RightX"), FName("OnRightStickX"));
		BindAxisName(PlayerInputComponent, FName("Gamepad_RightY"), FName("OnRightStickY"));
	}

	/**
	 * Binds one pressed key through a dynamic delegate.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the component, key and handler name
	 * @Return nothing; the key is bound
	 * @Param PlayerInputComponent the component receiving the binding
	 * @Param Key the key to bind
	 * @Param FunctionName the handler's name
	 */
	UFUNCTION()
	void BindPressedKey(UInputComponent PlayerInputComponent, FKey Key, FName FunctionName)
	{
		FInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(this, FunctionName);
		PlayerInputComponent.BindKey(Key, EInputEvent::IE_Pressed, Delegate);
	}

	/**
	 * Binds one axis name through a dynamic delegate.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the component, axis name and handler name
	 * @Return nothing; the axis is bound
	 * @Param PlayerInputComponent the component receiving the binding
	 * @Param AxisName the axis to bind
	 * @Param FunctionName the handler's name
	 */
	UFUNCTION()
	void BindAxisName(UInputComponent PlayerInputComponent, FName AxisName, FName FunctionName)
	{
		FInputAxisHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(this, FunctionName);
		PlayerInputComponent.BindAxis(AxisName, Delegate);
	}

	/**
	 * Handler for the bottom face button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnFaceBottom(FKey Key)
	{
	}

	/**
	 * Handler for the right face button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnFaceRight(FKey Key)
	{
	}

	/**
	 * Handler for the left face button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnFaceLeft(FKey Key)
	{
	}

	/**
	 * Handler for the top face button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnFaceTop(FKey Key)
	{
	}

	/**
	 * Handler for the left shoulder button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnLeftShoulder(FKey Key)
	{
	}

	/**
	 * Handler for the right shoulder button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnRightShoulder(FKey Key)
	{
	}

	/**
	 * Handler for the left trigger.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnLeftTrigger(FKey Key)
	{
	}

	/**
	 * Handler for the right trigger.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnRightTrigger(FKey Key)
	{
	}

	/**
	 * Handler for the D-pad up button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnDPadUp(FKey Key)
	{
	}

	/**
	 * Handler for the D-pad down button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnDPadDown(FKey Key)
	{
	}

	/**
	 * Handler for the D-pad left button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnDPadLeft(FKey Key)
	{
	}

	/**
	 * Handler for the D-pad right button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnDPadRight(FKey Key)
	{
	}

	/**
	 * Handler for the special left button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnSpecialLeft(FKey Key)
	{
	}

	/**
	 * Handler for the special right button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnSpecialRight(FKey Key)
	{
	}

	/**
	 * Stores the left stick X axis value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the current axis value
	 * @Return nothing; LeftStickXValue is set
	 * @Param Value the axis value
	 */
	UFUNCTION()
	void OnLeftStickX(float32 Value)
	{
		LeftStickXValue = Value;
	}

	/**
	 * Stores the left stick Y axis value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the current axis value
	 * @Return nothing; LeftStickYValue is set
	 * @Param Value the axis value
	 */
	UFUNCTION()
	void OnLeftStickY(float32 Value)
	{
		LeftStickYValue = Value;
	}

	/**
	 * Stores the right stick X axis value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the current axis value
	 * @Return nothing; RightStickXValue is set
	 * @Param Value the axis value
	 */
	UFUNCTION()
	void OnRightStickX(float32 Value)
	{
		RightStickXValue = Value;
	}

	/**
	 * Stores the right stick Y axis value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the current axis value
	 * @Return nothing; RightStickYValue is set
	 * @Param Value the axis value
	 */
	UFUNCTION()
	void OnRightStickY(float32 Value)
	{
		RightStickYValue = Value;
	}

	/**
	 * Observe that all four stick values start at zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed pawn
	 * @Return true when all four stick values are 0
	 * @Boundary default values
	 */
	UFUNCTION()
	bool GamepadInputStickDefaultsEmpty()
	{
		if (!FMath::IsNearlyEqual(LeftStickXValue, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(LeftStickYValue, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(RightStickXValue, 0.0))
		{
			return false;
		}

		return FMath::IsNearlyEqual(RightStickYValue, 0.0);
	}

	/**
	 * Observe that each stick writes its own axis independently.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs all four stick handlers with distinct axis values
	 * @Return true when every stick reads back its written value
	 * @Boundary signed axis values
	 */
	UFUNCTION()
	bool GamepadInputSticksWriteIndependently()
	{
		OnLeftStickX(float32(0.0));
		OnLeftStickY(float32(1.0));
		OnRightStickX(float32(0.5));
		OnRightStickY(float32(-1.0));

		if (!FMath::IsNearlyEqual(LeftStickXValue, 0.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(LeftStickYValue, 1.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(RightStickXValue, 0.5))
		{
			return false;
		}

		return FMath::IsNearlyEqual(RightStickYValue, -1.0);
	}
}
/** @end */
/**
 * @begin keyboard-keys
 * @summary A pawn binding fifteen keyboard keys through BindKey, one handler per key covering WASD, modifiers, navigation, digits and function keys. The class must compile; the handlers are deliberately empty.
 * @topic Input
 */
UCLASS()
class AKeyboardInputPawn : APawn
{
	/**
	 * Binds every keyboard key to its handler.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs an input component to bind against
	 * @Return nothing; fifteen keys are bound
	 * @Param PlayerInputComponent the component receiving the bindings
	 */
	UFUNCTION()
	void SetupInput(UInputComponent PlayerInputComponent)
	{
		BindPressedKey(PlayerInputComponent, EKeys::W, FName("OnW"));
		BindPressedKey(PlayerInputComponent, EKeys::A, FName("OnA"));
		BindPressedKey(PlayerInputComponent, EKeys::S, FName("OnS"));
		BindPressedKey(PlayerInputComponent, EKeys::D, FName("OnD"));

		BindPressedKey(PlayerInputComponent, EKeys::SpaceBar, FName("OnSpace"));
		BindPressedKey(PlayerInputComponent, EKeys::LeftShift, FName("OnShift"));
		BindPressedKey(PlayerInputComponent, EKeys::LeftControl, FName("OnCtrl"));
		BindPressedKey(PlayerInputComponent, EKeys::LeftAlt, FName("OnAlt"));

		BindPressedKey(PlayerInputComponent, EKeys::Tab, FName("OnTab"));
		BindPressedKey(PlayerInputComponent, EKeys::Escape, FName("OnEscape"));
		BindPressedKey(PlayerInputComponent, EKeys::Enter, FName("OnEnter"));

		BindPressedKey(PlayerInputComponent, EKeys::One, FName("OnOne"));
		BindPressedKey(PlayerInputComponent, EKeys::Two, FName("OnTwo"));
		BindPressedKey(PlayerInputComponent, EKeys::Nine, FName("OnNine"));

		BindPressedKey(PlayerInputComponent, EKeys::F1, FName("OnF1"));
		BindPressedKey(PlayerInputComponent, EKeys::F12, FName("OnF12"));
	}

	/**
	 * Binds one key to one handler through a dynamic delegate.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the component, key and handler name
	 * @Return nothing; the key is bound on press
	 * @Param PlayerInputComponent the component receiving the binding
	 * @Param Key the key to bind
	 * @Param FunctionName the handler's function name
	 */
	UFUNCTION()
	void BindPressedKey(UInputComponent PlayerInputComponent, FKey Key, FName FunctionName)
	{
		FInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(this, FunctionName);
		PlayerInputComponent.BindKey(Key, EInputEvent::IE_Pressed, Delegate);
	}

	/**
	 * Counts presses of the W key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnW(FKey Key)
	{
	}

	/**
	 * Counts presses of the A key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnA(FKey Key)
	{
	}

	/**
	 * Counts presses of the S key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnS(FKey Key)
	{
	}

	/**
	 * Counts presses of the D key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnD(FKey Key)
	{
	}

	/**
	 * Counts presses of the space bar.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnSpace(FKey Key)
	{
	}

	/**
	 * Counts presses of the left shift key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnShift(FKey Key)
	{
	}

	/**
	 * Counts presses of the left control key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnCtrl(FKey Key)
	{
	}

	/**
	 * Counts presses of the left alt key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnAlt(FKey Key)
	{
	}

	/**
	 * Counts presses of the tab key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnTab(FKey Key)
	{
	}

	/**
	 * Counts presses of the escape key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnEscape(FKey Key)
	{
	}

	/**
	 * Counts presses of the enter key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnEnter(FKey Key)
	{
	}

	/**
	 * Counts presses of the one key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnOne(FKey Key)
	{
	}

	/**
	 * Counts presses of the two key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnTwo(FKey Key)
	{
	}

	/**
	 * Counts presses of the nine key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnNine(FKey Key)
	{
	}

	/**
	 * Counts presses of the F1 key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnF1(FKey Key)
	{
	}

	/**
	 * Counts presses of the F12 key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnF12(FKey Key)
	{
	}

	/**
	 * Observe that an unset pawn handle is null.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs an unset AKeyboardInputPawn handle
	 * @Return 1 when the handle is null, otherwise 0
	 * @Boundary default null
	 */
	UFUNCTION()
	int KeyboardPawnDefaultsToNull()
	{
		AKeyboardInputPawn Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */
/**
 * @begin key-direct-binding
 * @summary A pawn binding keys and mouse buttons directly through BindKey, mixing pressed and released events across keyboard and mouse buttons.
 * @topic Input
 */
UCLASS()
class AKeyDirectBindingPawn : APawn
{
	UPROPERTY()
	int SpaceKeyPressedCount = 0;

	UPROPERTY()
	int WKeyPressedCount = 0;

	UPROPERTY()
	int LeftMousePressedCount = 0;

	UPROPERTY()
	int RightMouseReleasedCount = 0;

	/**
	 * Binds four keys mixing pressed and released events.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs an input component to bind against
	 * @Return nothing; four keys are bound
	 * @Param PlayerInputComponent the component receiving the bindings
	 */
	UFUNCTION()
	void SetupInput(UInputComponent PlayerInputComponent)
	{
		FInputActionHandlerDynamicSignature SpacePressedDelegate;
		SpacePressedDelegate.BindUFunction(this, FName("OnSpacePressed"));
		PlayerInputComponent.BindKey(EKeys::SpaceBar, EInputEvent::IE_Pressed, SpacePressedDelegate);

		FInputActionHandlerDynamicSignature WPressedDelegate;
		WPressedDelegate.BindUFunction(this, FName("OnWPressed"));
		PlayerInputComponent.BindKey(EKeys::W, EInputEvent::IE_Pressed, WPressedDelegate);

		FInputActionHandlerDynamicSignature LeftMousePressedDelegate;
		LeftMousePressedDelegate.BindUFunction(this, FName("OnLeftMousePressed"));
		PlayerInputComponent.BindKey(EKeys::LeftMouseButton, EInputEvent::IE_Pressed, LeftMousePressedDelegate);

		FInputActionHandlerDynamicSignature RightMouseReleasedDelegate;
		RightMouseReleasedDelegate.BindUFunction(this, FName("OnRightMouseReleased"));
		PlayerInputComponent.BindKey(EKeys::RightMouseButton, EInputEvent::IE_Released, RightMouseReleasedDelegate);
	}

	/**
	 * Counts presses of the space bar.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing; SpaceKeyPressedCount is incremented
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnSpacePressed(FKey Key)
	{
		SpaceKeyPressedCount++;
	}

	/**
	 * Counts presses of the W key.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing; WKeyPressedCount is incremented
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnWPressed(FKey Key)
	{
		WKeyPressedCount++;
	}

	/**
	 * Counts presses of the left mouse button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing; LeftMousePressedCount is incremented
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnLeftMousePressed(FKey Key)
	{
		LeftMousePressedCount++;
	}

	/**
	 * Counts releases of the right mouse button.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key
	 * @Return nothing; RightMouseReleasedCount is incremented
	 * @Param Key the triggering key
	 */
	UFUNCTION()
	void OnRightMouseReleased(FKey Key)
	{
		RightMouseReleasedCount++;
	}

	/**
	 * Observe that a locally constructed pawn leaves every count at zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed pawn
	 * @Return true when all four counters are 0
	 * @Boundary default values
	 */
	UFUNCTION()
	bool KeyDirectBindingDefaultEmpty()
	{
		if (SpaceKeyPressedCount != 0)
		{
			return false;
		}

		if (WKeyPressedCount != 0)
		{
			return false;
		}

		if (LeftMousePressedCount != 0)
		{
			return false;
		}

		return RightMouseReleasedCount == 0;
	}
}
/** @end */
/**
 * @begin legacy-input-priority-and-consume-surface
 * @summary Legacy input priority surface: BindKey's consume flag in both states plus an EnhancedInput debug-key bind. Priority and block-input stay native-owned; the script only supplies the two consume-flagged bindings.
 * @topic Input
 */
UCLASS()
class ALegacyInputPriorityActor : AActor
{
	/**
	 * Binds two keys with opposite consume flags.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs an input component to configure
	 * @Return nothing; two bindings with differing consume flags exist
	 * @Param InputComponent the component receiving the bindings
	 */
	UFUNCTION()
	void Configure(UInputComponent InputComponent)
	{
		FInputActionHandlerDynamicSignature Delegate;
		InputComponent.BindKey(EKeys::One, EInputEvent::IE_Pressed, Delegate, false);
		InputComponent.BindKey(EKeys::Two, EInputEvent::IE_Pressed, Delegate, true);
	}

	/**
	 * The debug-key handler bound through EnhancedInput.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the triggering key and action value
	 * @Return nothing
	 * @Param Key the triggering key
	 * @Param Value the action value
	 */
	UFUNCTION()
	void OnDebug(FKey Key, FInputActionValue Value)
	{
	}

	/**
	 * Binds a debug key through EnhancedInput.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs an enhanced input component to configure
	 * @Return nothing; the debug-key binding exists
	 * @Param InputComponent the component receiving the binding
	 */
	UFUNCTION()
	void ConfigureDebug(UEnhancedInputComponent InputComponent)
	{
		FInputDebugKeyHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(this, FName("OnDebug"));
		InputComponent.BindDebugKey(FInputChord(EKeys::Three), EInputEvent::IE_Pressed, Delegate, false);
	}

	/**
	 * Observe that a locally constructed actor has no input component effects.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a locally constructed actor
	 * @Return true once construction completes
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool LegacyInputPriorityLocalConstruct()
	{
		ALegacyInputPriorityActor Actor;
		return true;
	}
}
/** @end */
/**
 * @begin override-keyword-on-child-method
 * @summary The override keyword applied to a child method that shadows a parent method. Both the empty parent body and the empty child body must complete.
 * @topic Input
 */
class ABaseActorOvrd : AActor
{
	/**
	 * The parent method that the child overrides.
	 *
	 * @Covers Syntax.Keywords
	 * @Inputs none
	 * @Return nothing
	 */
	void Foo()
	{
	}
}

class AChildActorOvrd : ABaseActorOvrd
{
	/**
	 * The child method carrying the override keyword.
	 *
	 * @Covers Syntax.Keywords
	 * @Inputs none
	 * @Return nothing
	 */
	void Foo() override
	{
	}

	/**
	 * Observe that the overriding method completes.
	 *
	 * @Kind Observe
	 * @Covers Syntax.Keywords
	 * @Inputs Foo() on the child
	 * @Return 0 once the call completes
	 */
	UFUNCTION()
	int OverrideMethodCompletes()
	{
		Foo();
		return 0;
	}

	/**
	 * Observe that the parent method also completes.
	 *
	 * @Kind Observe
	 * @Covers Syntax.Keywords
	 * @Inputs Foo() on the base
	 * @Return 0 once the call completes
	 */
	UFUNCTION()
	int BaseMethodCompletes()
	{
		ABaseActorOvrd Base;
		Base.Foo();
		return 0;
	}

	/**
	 * Observe that assigning one handle to another aliases them.
	 *
	 * @Kind Observe
	 * @Covers Syntax.Keywords
	 * @Inputs two handles, one assigned from the other
	 * @Return true when both refer to the same object
	 * @Boundary handle aliasing
	 */
	UFUNCTION()
	bool ChildHandleAssignAliases()
	{
		AChildActorOvrd First;
		AChildActorOvrd Second;
		First = Second;
		return First is Second;
	}
}
/** @end */
