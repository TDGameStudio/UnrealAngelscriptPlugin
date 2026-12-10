/**
 * @summary Migrated Gameplay InputCompileFail scenarios (11 cases).
 * @topic Unreal, Gameplay, GameTest, CompileFail
 */

/**
 * @begin cursor-event-boundary
 * @summary Isolated compile-fail: cursor click and hover APIs stay boundaries. C++ compiles this as the module ASCoverageInput_CursorEventBoundary and expects failure. The CSV Positive label is wrong; C++ does not compile this.
 */
UCLASS()
class ACursorEventBoundary : APlayerController
{
	// The isolated failing program: SetMouseCursor and the click/hover flags are not script-facing.
	UFUNCTION()
	void ConfigureCursor()
	{
		SetMouseCursor(EMouseCursor::Hand);
		bEnableClickEvents = true;
		bEnableMouseOverEvents = true;
	}
}
/** @end */

/**
 * @begin force-feedback-boundary
 * @summary Isolated compile-fail: Force Feedback and Haptic APIs stay boundaries. C++ compiles this as the module ASCoverageInput_ForceFeedbackBoundary and expects failure. The CSV Positive label is wrong; C++ does not compile.
 */
UCLASS()
class AForceFeedbackBoundary : APlayerController
{
	// The isolated failing program: ClientPlayForceFeedback and SetHapticsByValue have no script-facing signatures.
	UFUNCTION()
	void PlayFeedback()
	{
		ClientPlayForceFeedback(nullptr);
		SetHapticsByValue(0.5f, 0.5f, 0.5f, 0.5f);
	}
}
/** @end */

/**
 * @begin game-and-ui-input-mode-unsupported
 * @summary Isolated compile-fail: SetInputMode + FInputModeGameAndUI is not script-facing. C++ compiles this as the module ASCoverageInput_GameAndUIInputModeUnsupported and expects a diagnostic naming FInputModeGameAndUI. Do not.
 */
UCLASS()
class AInputModeGameAndUIBoundaryController : APlayerController
{
	// The isolated failing program: FInputModeGameAndUI and SetInputMode are not script-facing.
	UFUNCTION()
	void TryGameAndUIInputMode()
	{
		FInputModeGameAndUI GameAndUIMode;
		SetInputMode(GameAndUIMode);
	}
}
/** @end */

/**
 * @begin input-mode-control
 * @summary Isolated compile-fail: mouse cursor control helpers. C++ compiles this as the module ASCoverageInput_ModeControlUnsupported and expects diagnostics naming SetShowMouseCursor and GetShowMouseCursor. Do not add extra.
 */
UCLASS()
class AInputModeController : APlayerController
{
	UPROPERTY()
	bool MouseCursorShown = false;

	// The isolated failing program: SetShowMouseCursor and GetShowMouseCursor have no matching signatures.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Show/hide mouse cursor
		SetShowMouseCursor(true);
		MouseCursorShown = GetShowMouseCursor();

		SetShowMouseCursor(false);
		MouseCursorShown = GetShowMouseCursor();
	}
}
/** @end */

/**
 * @begin input-mode-switching-unsupported
 * @summary Isolated compile-fail: SetInputMode + FInputModeGameOnly is not script-facing. C++ compiles this as the module ASCoverageInput_InputModeSwitchingUnsupported and expects a diagnostic naming FInputModeGameOnly. Do not drop.
 */
UCLASS()
class AInputModeSwitchingBoundaryController : APlayerController
{
	// The isolated failing program: FInputModeGameOnly and SetInputMode are not script-facing.
	UFUNCTION()
	void TryGameOnlyInputMode()
	{
		FInputModeGameOnly GameOnlyMode;
		SetInputMode(GameOnlyMode);
	}
}
/** @end */

/**
 * @begin input-state-query
 * @summary Isolated compile-fail: GetInputAxisValue by action name. C++ compiles this as the module ASCoverageInput_StateQuery and expects a diagnostic containing GetInputAxisValue. Do not add extra declarations that would compile.
 */
UCLASS()
class AInputQueryController : APlayerController
{
	UPROPERTY()
	bool WKeyDown = false;

	UPROPERTY()
	bool SpaceJustPressed = false;

	UPROPERTY()
	bool SpaceJustReleased = false;

	UPROPERTY()
	float MoveForwardAxisValue = 0.0f;

	UPROPERTY()
	float KeyDownTime = 0.0f;

	// The isolated failing program: GetInputAxisValue by action name has no matching signature.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		// Query input key states
		WKeyDown = IsInputKeyDown(EKeys::W);
		SpaceJustPressed = WasInputKeyJustPressed(EKeys::SpaceBar);
		SpaceJustReleased = WasInputKeyJustReleased(EKeys::SpaceBar);

		// Query axis value
		MoveForwardAxisValue = GetInputAxisValue(n"MoveForward");

		// Query key hold time
		KeyDownTime = GetInputKeyTimeDown(EKeys::W);
	}
}
/** @end */

/**
 * @begin modifier-trigger-application-boundary
 * @summary Isolated compile-fail: ModifyRaw and UpdateState stay explicit boundaries. C++ compiles this as the module ASCoverageInput_ModifierTriggerApplicationBoundary and expects failure. The CSV Positive label is wrong; C++ does.
 */
// The isolated failing program: ModifyRaw and UpdateState have no script-facing signatures.
int ModifierAndTriggerApplicationBoundary()
{
	UInputModifierNegate Modifier;
	UInputTriggerDown Trigger;
	FInputActionValue Value;
	Modifier.ModifyRaw(Value, 0.016f);
	Trigger.UpdateState(Value, 0.016f);
	return 1;
}
/** @end */

/**
 * @begin multi-player-routing-boundary
 * @summary Isolated compile-fail: multi-player routing APIs stay boundaries. C++ compiles this as the module ASCoverageInput_MultiPlayerRoutingBoundary and expects failure. The CSV Positive label is wrong; C++ does not compile.
 */
// The isolated failing program: CreatePlayer and GetPlayerControllerFromID have no script-facing signatures.
int MultiPlayerRoutingBoundary()
{
	CreatePlayer(1, false);
	GetPlayerControllerFromID(1);
	return 1;
}
/** @end */

/**
 * @begin player-controller-device-boundary
 * @summary Isolated compile-fail: PlayerController device query APIs stay boundaries. C++ compiles this as the module ASCoverageInput_PlayerControllerDeviceBoundary and expects failure. The CSV Positive label is wrong; C++ does not.
 */
UCLASS()
class APlayerControllerDeviceBoundary : APlayerController
{
	// The isolated failing program: the device query helpers have no script-facing signatures.
	UFUNCTION()
	void QueryDevices()
	{
		float32 MouseX = 0.0f;
		float32 MouseY = 0.0f;
		GetMousePosition(MouseX, MouseY);
		GetInputMotionState(MouseX, MouseY, MouseX, MouseY, MouseX, MouseY);
		GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	}
}
/** @end */

/**
 * @begin ui-only-input-mode-unsupported
 * @summary Isolated compile-fail: SetInputMode + FInputModeUIOnly is not script-facing. C++ compiles this as the module ASCoverageInput_UIOnlyInputModeUnsupported and expects a diagnostic naming FInputModeUIOnly. Do not drop.
 */
UCLASS()
class AInputModeUIOnlyBoundaryController : APlayerController
{
	// The isolated failing program: FInputModeUIOnly and SetInputMode are not script-facing.
	UFUNCTION()
	void TryUIOnlyInputMode()
	{
		FInputModeUIOnly UIOnlyMode;
		SetInputMode(UIOnlyMode);
	}
}
/** @end */

/**
 * @begin user-settings-boundary
 * @summary Isolated compile-fail: user settings and mappable profiles stay boundaries. C++ compiles this as the module ASCoverageInput_UserSettingsBoundary and expects failure. The CSV Positive label is wrong; C++ does not compile.
 */
// The isolated failing program: UEnhancedInputUserSettings and UPlayerMappableKeyProfile are not bound.
int UserSettingsBoundary()
{
	UEnhancedInputUserSettings Settings;
	UPlayerMappableKeyProfile Profile;
	return Settings != nullptr || Profile != nullptr ? 1 : 0;
}
/** @end */
