/**
 * @version v1
 * @summary Input fixture suite part 4 split from Input.as.
 * @topic Unreal
 * @topic Input
 */
/**
 * @begin InputEvents-Queries_07-is-left-control-down
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftControlDownNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.is-left-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftControlDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsLeftControlDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_07-is-right-control-down
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightControlDownNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.is-right-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightControlDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsRightControlDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_07-is-alt-down
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveIsAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.is-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsAltDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_07-is-left-alt-down
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.is-left-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftAltDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsLeftAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_07-is-right-alt-down
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.is-right-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightAltDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsRightAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_07-is-command-down
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveIsCommandDownNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.is-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsCommandDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_07-is-left-command-down
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftCommandDownNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.is-left-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftCommandDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsLeftCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_07-is-right-command-down
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightCommandDownNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.is-right-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightCommandDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsRightCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_07-get-platform-userid
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveGetPlatformUseridNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.get-platform-userid
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetPlatformUseridNominal()
{
	FNavigationEvent NavigationEvent;
	FPlatformUserId PlatformUser = NavigationEvent.GetPlatformUserid();
	FPlatformUserId Again = NavigationEvent.GetPlatformUserid();
	return PlatformUser == Again;
}
/** @end */
/**
 * @begin InputEvents-Queries_07-get-input-device-id
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @topic Unreal
 */
/**
 * @function ObserveGetInputDeviceIdNominal
 * @summary Boundary/ownership: Queries do not mutate the navigation event.
 * @covers InputEvents.get-input-device-id
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetInputDeviceIdNominal()
{
	FNavigationEvent NavigationEvent;
	FInputDeviceId InputDevice = NavigationEvent.GetInputDeviceId();
	FInputDeviceId Again = NavigationEvent.GetInputDeviceId();
	return InputDevice == Again;
}
/** @end */
/**
 * @begin get-navigation-type
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetNavigationTypeNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-navigation-type
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetNavigationTypeNominal()
{
	FNavigationEvent NavigationEvent;
	return NavigationEvent.GetNavigationType() == EUINavigation::Invalid;
}
/** @end */
/**
 * @begin get-navigation-genesis
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetNavigationGenesisNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-navigation-genesis
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetNavigationGenesisNominal()
{
	FNavigationEvent NavigationEvent;
	return NavigationEvent.GetNavigationGenesis() == ENavigationGenesis::User;
}
/** @end */
/**
 * @begin get-analog-value
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetAnalogValueNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-analog-value
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetAnalogValueNominal()
{
	FAnalogInputEvent AnalogInputEvent;
	return AnalogInputEvent.GetAnalogValue() == 0.0;
}
/** @end */
/**
 * @begin InputEvents-Queries_08-get-platform-userid
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetPlatformUseridNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-platform-userid
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetPlatformUseridNominal()
{
	FAnalogInputEvent AnalogInputEvent;
	FPlatformUserId PlatformUser = AnalogInputEvent.GetPlatformUserid();
	FPlatformUserId Again = AnalogInputEvent.GetPlatformUserid();
	return PlatformUser == Again;
}
/** @end */
/**
 * @begin InputEvents-Queries_08-get-input-device-id
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetInputDeviceIdNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-input-device-id
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetInputDeviceIdNominal()
{
	FAnalogInputEvent AnalogInputEvent;
	FInputDeviceId InputDevice = AnalogInputEvent.GetInputDeviceId();
	FInputDeviceId Again = AnalogInputEvent.GetInputDeviceId();
	return InputDevice == Again;
}
/** @end */
/**
 * @begin InputEvents-Queries_08-get-key
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetKeyNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-key
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetKeyNominal()
{
	FAnalogInputEvent AnalogInputEvent;
	return !AnalogInputEvent.GetKey().IsValid();
}
/** @end */
/**
 * @begin InputEvents-Queries_08-get-key-code
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetKeyCodeNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-key-code
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetKeyCodeNominal()
{
	FAnalogInputEvent AnalogInputEvent;
	return AnalogInputEvent.GetKeyCode() == 0;
}
/** @end */
/**
 * @begin get-cause
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetCauseNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-cause
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetCauseNominal()
{
	FFocusEvent FocusEvent;
	return FocusEvent.GetCause() == EFocusCause::SetDirectly;
}
/** @end */
/**
 * @begin get-user
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveGetUserNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.get-user
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetUserNominal()
{
	FFocusEvent FocusEvent;
	return FocusEvent.GetUser() == 0;
}
/** @end */
/**
 * @begin InputEvents-Queries_08-is-repeat
 * @summary is a scalar, not a 2D stick vector.
 * @topic Unreal
 */
/**
 * @function ObserveIsRepeatNominal
 * @summary is a scalar, not a 2D stick vector.
 * @covers InputEvents.is-repeat
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRepeatNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsRepeat();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-shift-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsShiftDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsShiftDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-left-shift-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftShiftDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-left-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftShiftDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsLeftShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-right-shift-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightShiftDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-right-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightShiftDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsRightShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-control-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsControlDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsControlDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsControlDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-left-control-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftControlDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-left-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftControlDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsLeftControlDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-right-control-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightControlDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-right-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightControlDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsRightControlDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-alt-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsAltDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-left-alt-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-left-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftAltDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsLeftAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-right-alt-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-right-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightAltDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsRightAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_09-is-command-down
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @topic Unreal
 */
/**
 * @function ObserveIsCommandDownNominal
 * @summary Boundary/ownership: Queries do not mutate the character event.
 * @covers InputEvents.is-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsCommandDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_10-is-left-command-down
 * @summary Verify Input InputEvents Queries 10 is left command down behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftCommandDownNominal
 * @summary event.
 * @covers InputEvents.is-left-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftCommandDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsLeftCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_10-is-right-command-down
 * @summary Verify Input InputEvents Queries 10 is right command down behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightCommandDownNominal
 * @summary event.
 * @covers InputEvents.is-right-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightCommandDownNominal()
{
	FCharacterEvent CharacterEvent;
	return !CharacterEvent.IsRightCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_10-get-platform-userid
 * @summary Verify Input InputEvents Queries 10 get platform userid behavior.
 * @topic Unreal
 */
/**
 * @function ObserveGetPlatformUseridNominal
 * @summary event.
 * @covers InputEvents.get-platform-userid
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetPlatformUseridNominal()
{
	FCharacterEvent CharacterEvent;
	FPlatformUserId PlatformUser = CharacterEvent.GetPlatformUserid();
	FPlatformUserId Again = CharacterEvent.GetPlatformUserid();
	return PlatformUser == Again;
}
/** @end */
/**
 * @begin InputEvents-Queries_10-get-input-device-id
 * @summary Verify Input InputEvents Queries 10 get input device id behavior.
 * @topic Unreal
 */
/**
 * @function ObserveGetInputDeviceIdNominal
 * @summary event.
 * @covers InputEvents.get-input-device-id
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetInputDeviceIdNominal()
{
	FCharacterEvent CharacterEvent;
	FInputDeviceId InputDevice = CharacterEvent.GetInputDeviceId();
	FInputDeviceId Again = CharacterEvent.GetInputDeviceId();
	return InputDevice == Again;
}
/** @end */
/**
 * @begin InputEvents-Queries_10-get-character
 * @summary Verify Input InputEvents Queries 10 get character behavior.
 * @topic Unreal
 */
/**
 * @function ObserveGetCharacterNominal
 * @summary event.
 * @covers InputEvents.get-character
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetCharacterNominal()
{
	FCharacterEvent CharacterEvent;
	return CharacterEvent.GetCharacter() == 0;
}
/** @end */
/**
 * @begin get-string
 * @summary Verify Input get string behavior.
 * @topic Unreal
 */
/**
 * @function ObserveGetStringNominal
 * @summary event.
 * @covers InputEvents.get-string
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetStringNominal()
{
	FCharacterEvent CharacterEvent;
	return CharacterEvent.GetString().Len() == 1;
}
/** @end */
/**
 * @begin should-fire-delegates-in-editor
 * @summary mutate bindings.
 * @topic Unreal
 */
/**
 * @function ObserveShouldFireDelegatesInEditorNominal
 * @summary mutate bindings.
 * @covers UEnhancedInputComponent.should-fire-delegates-in-editor
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
// component

bool ObserveShouldFireDelegatesInEditorNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_Behavior_01 setup: required Component is null");
	}
	bool bDefault = Component.ShouldFireDelegatesInEditor();
	Component.SetShouldFireDelegatesInEditor(true);
	bool bEnabled = Component.ShouldFireDelegatesInEditor();
	Component.SetShouldFireDelegatesInEditor(false);
	bool bDisabled = Component.ShouldFireDelegatesInEditor();
	Component.SetShouldFireDelegatesInEditor(bDefault);
	return bEnabled && !bDisabled;
}
/** @end */
/**
 * @begin set-should-fire-delegates-in-editor
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveSetShouldFireDelegatesInEditorNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.set-should-fire-delegates-in-editor
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveSetShouldFireDelegatesInEditorNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	bool bDefault = Component.ShouldFireDelegatesInEditor();
	Component.SetShouldFireDelegatesInEditor(true);
	bool bEnabled = Component.ShouldFireDelegatesInEditor();
	Component.SetShouldFireDelegatesInEditor(true);
	bool bRepeated = Component.ShouldFireDelegatesInEditor();
	Component.SetShouldFireDelegatesInEditor(false);
	bool bDisabled = Component.ShouldFireDelegatesInEditor();
	Component.SetShouldFireDelegatesInEditor(bDefault);
	return bEnabled && bRepeated && !bDisabled;
}
/** @end */
/**
 * @begin clear-action-event-bindings
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveClearActionEventBindingsNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.clear-action-event-bindings
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveClearActionEventBindingsNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.ClearEventsAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
	}
	FEnhancedInputActionHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnAction"));
	Component.ClearActionBindings();
	Component.ClearDebugKeyBindings();
	Component.BindAction(Action, ETriggerEvent::Triggered, Delegate);
	bool bBefore = Component.HasBindings();
	Component.ClearActionEventBindings();
	bool bAfter = Component.HasBindings();
	Component.ClearActionEventBindings();
	return bBefore && !bAfter && !Component.HasBindings();
}
/** @end */
/**
 * @begin clear-action-value-bindings
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveClearActionValueBindingsNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.clear-action-value-bindings
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveClearActionValueBindingsNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.ClearValuesAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
	}
	Component.ClearActionBindings();
	Component.ClearDebugKeyBindings();
	Component.BindActionValue(Action);
	bool bBefore = Component.HasBindings();
	Component.ClearActionValueBindings();
	bool bAfter = Component.HasBindings();
	Component.ClearActionValueBindings();
	return bBefore && !bAfter;
}
/** @end */
/**
 * @begin clear-debug-key-bindings
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveClearDebugKeyBindingsNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.clear-debug-key-bindings
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveClearDebugKeyBindingsNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	FInputDebugKeyHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnDebug"));
	Component.ClearActionBindings();
	Component.ClearDebugKeyBindings();
	Component.BindDebugKey(FInputChord(EKeys::SpaceBar), EInputEvent::IE_Pressed, Delegate);
	bool bBefore = Component.HasBindings();
	Component.ClearDebugKeyBindings();
	bool bAfter = Component.HasBindings();
	Component.ClearDebugKeyBindings();
	return bBefore && !bAfter;
}
/** @end */
/**
 * @begin clear-action-bindings
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveClearActionBindingsNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.clear-action-bindings
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveClearActionBindingsNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.ClearActionsAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
	}
	FEnhancedInputActionHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnAction"));
	Component.ClearActionBindings();
	Component.ClearDebugKeyBindings();
	Component.BindAction(Action, ETriggerEvent::Started, Delegate);
	Component.BindActionValue(Action);
	bool bBefore = Component.HasBindings();
	Component.ClearActionBindings();
	bool bAfter = Component.HasBindings();
	Component.ClearActionBindings();
	return bBefore && !bAfter;
}
/** @end */
/**
 * @begin clear-bindings-for-object
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveClearBindingsForObjectNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.clear-bindings-for-object
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveClearBindingsForObjectNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.ClearForObjectAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
	}
	FEnhancedInputActionHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnAction"));
	Component.ClearActionBindings();
	Component.ClearDebugKeyBindings();
	Component.BindAction(Action, ETriggerEvent::Triggered, Delegate);
	bool bBefore = Component.HasBindings();
	UObject NullOwner = nullptr;
	Component.ClearBindingsForObject(NullOwner);
	bool bAfterNull = Component.HasBindings();
	Component.ClearBindingsForObject(Host);
	bool bAfterHost = Component.HasBindings();
	Component.ClearBindingsForObject(Host);
	return bBefore && bAfterNull && !bAfterHost;
}
/** @end */
/**
 * @begin remove-action-event-binding
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveRemoveActionEventBindingNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.remove-action-event-binding
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveRemoveActionEventBindingNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.RemoveEventAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
	}
	FEnhancedInputActionHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnAction"));
	Component.ClearActionEventBindings();
	Component.BindAction(Action, ETriggerEvent::Triggered, Delegate);
	bool bRemovedFirst = Component.RemoveActionEventBinding(0);
	bool bRemovedEmpty = Component.RemoveActionEventBinding(0);
	bool bRemovedNegative = Component.RemoveActionEventBinding(-1);
	return bRemovedFirst && !bRemovedEmpty && !bRemovedNegative;
}
/** @end */
/**
 * @begin remove-debug-key-binding
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveRemoveDebugKeyBindingNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.remove-debug-key-binding
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveRemoveDebugKeyBindingNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	FInputDebugKeyHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnDebug"));
	Component.ClearDebugKeyBindings();
	Component.BindDebugKey(FInputChord(EKeys::F), EInputEvent::IE_Pressed, Delegate, true);
	bool bRemovedFirst = Component.RemoveDebugKeyBinding(0);
	bool bRemovedEmpty = Component.RemoveDebugKeyBinding(0);
	return bRemovedFirst && !bRemovedEmpty;
}
/** @end */
/**
 * @begin remove-action-value-binding
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveRemoveActionValueBindingNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.remove-action-value-binding
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveRemoveActionValueBindingNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.RemoveValueAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
	}
	Component.ClearActionValueBindings();
	Component.BindActionValue(Action);
	bool bRemovedFirst = Component.RemoveActionValueBinding(0);
	bool bRemovedEmpty = Component.RemoveActionValueBinding(0);
	return bRemovedFirst && !bRemovedEmpty;
}
/** @end */
/**
 * @begin remove-binding-by-handle
 * @summary object; clears do not destroy the host.
 * @topic Unreal
 */
/**
 * @function ObserveRemoveBindingByHandleNominal
 * @summary object; clears do not destroy the host.
 * @covers UEnhancedInputComponent.remove-binding-by-handle
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputMutationHost : UObject
{

bool ObserveRemoveBindingByHandleNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	UTSEnhancedInputMutationHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.RemoveHandleAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
	}
	FEnhancedInputActionHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnAction"));
	Component.ClearActionEventBindings();
	FEnhancedInputActionEventBinding& EventBinding = Component.BindAction(Action, ETriggerEvent::Started, Delegate);
	uint32 Handle = EventBinding.GetHandle();
	bool bRemovedHandle = Component.RemoveBindingByHandle(Handle);
	bool bRemovedAgain = Component.RemoveBindingByHandle(Handle);
	bool bRemovedZero = Component.RemoveBindingByHandle(0);
	return Handle != 0 && bRemovedHandle && !bRemovedAgain && !bRemovedZero;
}
/** @end */
/**
 * @begin remove-binding
 * @summary SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveRemoveBindingNominal
 * @summary SetupOwner=Runner.
 * @covers UEnhancedInputComponent.remove-binding
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputBindHost : UObject
{

bool ObserveRemoveBindingNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_02 setup: required Component is null");
	}
	UTSEnhancedInputBindHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.RemoveBindingAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_02 setup: required Action is null");
	}
	FEnhancedInputActionHandlerDynamicSignature ActionDelegate;
	ActionDelegate.BindUFunction(Host, FName("OnAction"));
	FInputDebugKeyHandlerDynamicSignature DebugDelegate;
	DebugDelegate.BindUFunction(Host, FName("OnDebug"));

	Component.ClearActionBindings();
	Component.ClearDebugKeyBindings();

	FInputBindingHandle EmptyHandle;
	bool bEmptyHandleRemoved = Component.RemoveBinding(EmptyHandle);

	FEnhancedInputActionEventBinding& EventBinding = Component.BindAction(Action, ETriggerEvent::Started, ActionDelegate);
	uint32 EventHandle = EventBinding.GetHandle();
	bool bEventRemoved = Component.RemoveBinding(EventBinding);

	FEnhancedInputActionValueBinding EmptyValue;
	bool bEmptyValueRemoved = Component.RemoveBinding(EmptyValue);
	FEnhancedInputActionValueBinding& ValueBinding = Component.BindActionValue(Action);
	uint32 ValueHandle = ValueBinding.GetHandle();
	bool bValueRemoved = Component.RemoveBinding(ValueBinding);

	FInputDebugKeyBinding EmptyDebug;
	bool bEmptyDebugRemoved = Component.RemoveBinding(EmptyDebug);
	FInputDebugKeyBinding& DebugBinding = Component.BindDebugKey(FInputChord(EKeys::SpaceBar), EInputEvent::IE_Pressed, DebugDelegate);
	uint32 DebugHandle = DebugBinding.GetHandle();
	bool bDebugRemoved = Component.RemoveBinding(DebugBinding);

	return !bEmptyHandleRemoved &&
		EventHandle != 0 &&
		bEventRemoved &&
		!bEmptyValueRemoved &&
		ValueHandle != 0 &&
		bValueRemoved &&
		!bEmptyDebugRemoved &&
		DebugHandle != 0 &&
		bDebugRemoved;
}
/** @end */
/**
 * @begin bind-action
 * @summary SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveBindActionNominal
 * @summary SetupOwner=Runner.
 * @covers UEnhancedInputComponent.bind-action
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputBindHost : UObject
{

bool ObserveBindActionNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_02 setup: required Component is null");
	}
	UTSEnhancedInputBindHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.BindActionAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_02 setup: required Action is null");
	}
	FEnhancedInputActionHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnAction"));
	Component.ClearActionEventBindings();
	FEnhancedInputActionEventBinding& Started = Component.BindAction(Action, ETriggerEvent::Started, Delegate);
	FEnhancedInputActionEventBinding& Triggered = Component.BindAction(Action, ETriggerEvent::Triggered, Delegate);
	uint32 StartedHandle = Started.GetHandle();
	UInputAction StartedAction = Started.GetAction();
	ETriggerEvent StartedTrigger = Started.GetTriggerEvent();
	uint32 TriggeredHandle = Triggered.GetHandle();
	bool bHasBindings = Component.HasBindings();
	return StartedAction == Action &&
		StartedTrigger == ETriggerEvent::Started &&
		StartedHandle != TriggeredHandle &&
		bHasBindings;
}
/** @end */
/**
 * @begin bind-action-value
 * @summary SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveBindActionValueNominal
 * @summary SetupOwner=Runner.
 * @covers UEnhancedInputComponent.bind-action-value
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputBindHost : UObject
{

bool ObserveBindActionValueNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_02 setup: required Component is null");
	}
	UTSEnhancedInputBindHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.BindActionValueAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_02 setup: required Action is null");
	}
	Component.ClearActionValueBindings();
	FEnhancedInputActionValueBinding& ValueBinding = Component.BindActionValue(Action);
	UInputAction BoundAction = ValueBinding.GetAction();
	uint32 Handle = ValueBinding.GetHandle();
	FInputActionValue Value = ValueBinding.GetValue();
	FEnhancedInputActionValueBinding& Alias = Component.BindActionValue(Action);
	uint32 AliasHandle = Alias.GetHandle();
	return BoundAction == Action &&
		!Value.IsNonZero() &&
		Component.HasBindings() &&
		Handle == AliasHandle;
}
/** @end */
/**
 * @begin bind-debug-key
 * @summary SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveBindDebugKeyNominal
 * @summary SetupOwner=Runner.
 * @covers UEnhancedInputComponent.bind-debug-key
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputBindHost : UObject
{

bool ObserveBindDebugKeyNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_MutationAndLifecycle_02 setup: required Component is null");
	}
	UTSEnhancedInputBindHost Host;
	FInputDebugKeyHandlerDynamicSignature Delegate;
	Delegate.BindUFunction(Host, FName("OnDebug"));
	Component.ClearDebugKeyBindings();
	FInputDebugKeyBinding& DefaultPaused = Component.BindDebugKey(FInputChord(EKeys::SpaceBar), EInputEvent::IE_Pressed, Delegate);
	FInputDebugKeyBinding& ExplicitPaused = Component.BindDebugKey(FInputChord(EKeys::F), EInputEvent::IE_Pressed, Delegate, true);
	FInputDebugKeyBinding& Unpaused = Component.BindDebugKey(FInputChord(EKeys::G), EInputEvent::IE_Released, Delegate, false);
	uint32 DefaultHandle = DefaultPaused.GetHandle();
	uint32 ExplicitHandle = ExplicitPaused.GetHandle();
	uint32 UnpausedHandle = Unpaused.GetHandle();
	return Component.HasBindings() &&
		DefaultHandle != ExplicitHandle &&
		ExplicitHandle != UnpausedHandle &&
		DefaultHandle != UnpausedHandle;
}
/** @end */
/**
 * @begin has-bindings
 * @summary HasBindings does not mutate the component.
 * @topic Unreal
 */
/**
 * @function ObserveHasBindingsNominal
 * @summary HasBindings does not mutate the component.
 * @covers UEnhancedInputComponent.has-bindings
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputQueryHost : UObject
{

bool ObserveHasBindingsNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_Queries_01 setup: required Component is null");
	}
	UTSEnhancedInputQueryHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.HasBindingsAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_Queries_01 setup: required Action is null");
	}
	Component.ClearActionBindings();
	Component.ClearDebugKeyBindings();
	bool bEmptyHasBindings = Component.HasBindings();
	Component.BindActionValue(Action);
	bool bBoundHasBindings = Component.HasBindings();
	Component.ClearActionValueBindings();
	bool bClearedHasBindings = Component.HasBindings();
	return !bEmptyHasBindings && bBoundHasBindings && !bClearedHasBindings;
}
/** @end */
/**
 * @begin get-bound-action-value
 * @summary HasBindings does not mutate the component.
 * @topic Unreal
 */
/**
 * @function ObserveGetBoundActionValueNominal
 * @summary HasBindings does not mutate the component.
 * @covers UEnhancedInputComponent.get-bound-action-value
 * @inputs UEnhancedInputComponent values exercised by this observe
 * @return true when the observe comparison holds
 */
UCLASS()
class UTSEnhancedInputQueryHost : UObject
{

bool ObserveGetBoundActionValueNominal(UEnhancedInputComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UEnhancedInputComponent_Queries_01 setup: required Component is null");
	}
	UTSEnhancedInputQueryHost Host;
	UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), FName("TestSource.EnhancedInput.BoundValueAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UEnhancedInputComponent_Queries_01 setup: required Action is null");
	}
	UInputAction NullAction = nullptr;
	FInputActionValue EmptyValue = Component.GetBoundActionValue(Action);
	FInputActionValue NullValue = Component.GetBoundActionValue(NullAction);
	Component.BindActionValue(Action);
	FInputActionValue BoundValue = Component.GetBoundActionValue(Action);
	Component.ClearActionValueBindings();
	return !EmptyValue.IsNonZero() &&
		!EmptyValue.Get() &&
		!NullValue.IsNonZero() &&
		!BoundValue.IsNonZero() &&
		BoundValue.GetAxis1D() == 0.0;
}
/** @end */
/**
 * @begin mapping
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveMappingNominal
 * @summary failure.
 * @covers UInputMappingContext.mapping
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveMappingNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.Construct"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Action is null");
	}
	FEnhancedActionKeyMapping Mapping(Action, EKeys::W);
	UInputAction NullAction = nullptr;
	FEnhancedActionKeyMapping Empty(NullAction, EKeys::Invalid);
	return Mapping.GetAction() == Action &&
		Mapping.GetKey() == EKeys::W &&
		Empty.GetAction() == nullptr &&
		!Empty.GetKey().IsValid();
}
/** @end */
/**
 * @begin map-key
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveMapKeyNominal
 * @summary failure.
 * @covers UInputMappingContext.map-key
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveMapKeyNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.MapKey"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.MapKeyContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Context is null");
	}
	FEnhancedActionKeyMapping& Mapped = Context.MapKey(Action, EKeys::W);
	int32 AfterFirst = Context.GetMappingCount();
	UInputAction MappedAction = Mapped.GetAction();
	FKey MappedKey = Mapped.GetKey();
	Mapped.SetKey(EKeys::A);
	FEnhancedActionKeyMapping& Alias = Context.GetMapping(0);
	FKey AliasKey = Alias.GetKey();
	Context.MapKey(Action, EKeys::S);
	int32 AfterSecond = Context.GetMappingCount();
	return AfterFirst == 1 &&
		MappedAction == Action &&
		MappedKey == EKeys::W &&
		AliasKey == EKeys::A &&
		AfterSecond == 2;
}
/** @end */
/**
 * @begin unmap-key
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveUnmapKeyNominal
 * @summary failure.
 * @covers UInputMappingContext.unmap-key
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveUnmapKeyNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.UnmapKey"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.UnmapKeyContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Context is null");
	}
	Context.MapKey(Action, EKeys::W);
	Context.MapKey(Action, EKeys::S);
	Context.UnmapKey(Action, EKeys::W);
	int32 AfterUnmap = Context.GetMappingCount();
	Context.UnmapKey(Action, EKeys::W);
	int32 AfterMissing = Context.GetMappingCount();
	return AfterUnmap == 1 && AfterMissing == 1;
}
/** @end */
/**
 * @begin unmap-all-keys-from-action
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveUnmapAllKeysFromActionNominal
 * @summary failure.
 * @covers UInputMappingContext.unmap-all-keys-from-action
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveUnmapAllKeysFromActionNominal()
{
	UInputAction Move = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.UnmapActionMove"), true));
	UInputAction Confirm = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.UnmapActionConfirm"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.UnmapActionContext"), true));
	if (Move == nullptr || Confirm == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Context is null");
	}
	Context.MapKey(Move, EKeys::W);
	Context.MapKey(Move, EKeys::S);
	Context.MapKey(Confirm, EKeys::Enter);
	Context.UnmapAllKeysFromAction(Move);
	int32 AfterMove = Context.GetMappingCount();
	bool bConfirmRemains = Context.HasMappingForInputAction(Confirm);
	Context.UnmapAllKeysFromAction(Move);
	int32 AfterRepeat = Context.GetMappingCount();
	return AfterMove == 1 && bConfirmRemains && AfterRepeat == 1;
}
/** @end */
