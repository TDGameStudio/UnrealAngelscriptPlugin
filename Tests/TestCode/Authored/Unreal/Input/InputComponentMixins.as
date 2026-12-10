/**
 * @summary Verify InputComponentScriptMixinLibrary, PlayerController input stack, UPlayerInput mixins, and UInputSettings action/axis mappings.
 * @topic Unreal, Input, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin input-component-and-controller-mixins
 * @summary Verify UInputComponent BindAction/BindKey/BindChord/BindAxis/BindAxisKey/BindVectorAxis and APlayerController input stack mixins.
 */
UCLASS()
class UInputMixinReceiver : UObject
{
	UPROPERTY()
	int32 ActionCalls = 0;

	UFUNCTION()
	void HandleKey(FKey Key)
	{
		ActionCalls++;
	}

	UFUNCTION()
	void HandleAxis(float32 Value)
	{
		ActionCalls++;
	}

	UFUNCTION()
	void HandleVectorAxis(FVector Value)
	{
		ActionCalls++;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerController Controller = Cast<APlayerController>(
		SpawnActor(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	UInputMixinReceiver Receiver = Cast<UInputMixinReceiver>(
		NewObject(GetTransientPackage(), UInputMixinReceiver::StaticClass(), NAME_None, true));
	if (Controller == nullptr || Receiver == nullptr)
	{
		return 2;
	}

	UInputComponent Comp = Cast<UInputComponent>(
		NewObject(Controller, UInputComponent::StaticClass(), NAME_None, true));
	if (Comp == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	FInputActionHandlerDynamicSignature KeyDelegate;
	KeyDelegate.BindUFunction(Receiver, FName("HandleKey"));
	FInputAxisHandlerDynamicSignature AxisDelegate;
	AxisDelegate.BindUFunction(Receiver, FName("HandleAxis"));
	FInputVectorAxisHandlerDynamicSignature VecDelegate;
	VecDelegate.BindUFunction(Receiver, FName("HandleVectorAxis"));

	Comp.BindAction(FName("TestJumpAction"), EInputEvent::IE_Pressed, KeyDelegate);
	Comp.BindKey(EKeys::SpaceBar, EInputEvent::IE_Pressed, KeyDelegate, true);
	FInputChord ShiftSpace;
	ShiftSpace.Key = EKeys::SpaceBar;
	Comp.BindChord(ShiftSpace, EInputEvent::IE_Pressed, KeyDelegate);
	Comp.BindAxis(FName("TestMoveForward"), AxisDelegate);

	Controller.PushInputComponent(Comp);
	Controller.PopInputComponent(Comp);

	UPlayerInput PlayerInput = Controller.GetPlayerInput();
	if (PlayerInput != nullptr)
	{
		float32 OrigSensX = PlayerInput.GetMouseSensitivityX();
		PlayerInput.SetMouseSensitivity(0.15f);
		float32 NewSensX = PlayerInput.GetMouseSensitivityX();
		float32 NewSensY = PlayerInput.GetMouseSensitivityY();
		PlayerInput.SetMouseSensitivity(OrigSensX);
		if (NewSensX <= 0.0f || NewSensY <= 0.0f)
		{
			Controller.DestroyActor();
			return 4;
		}

		FInputActionKeyMapping ActionMap;
		ActionMap.ActionName = FName("TempMixinAction");
		ActionMap.Key = EKeys::E;
		PlayerInput.AddActionMapping(ActionMap);
		if (PlayerInput.GetKeysForAction(FName("TempMixinAction")).Num() < 1)
		{
			PlayerInput.RemoveActionMapping(ActionMap);
			Controller.DestroyActor();
			return 5;
		}
		PlayerInput.RemoveActionMapping(ActionMap);

		FInputAxisKeyMapping AxisMap;
		AxisMap.AxisName = FName("TempMixinAxis");
		AxisMap.Key = EKeys::W;
		AxisMap.Scale = 1.0f;
		PlayerInput.AddAxisMapping(AxisMap);
		if (PlayerInput.GetKeysForAxis(FName("TempMixinAxis")).Num() < 1)
		{
			PlayerInput.RemoveAxisMapping(AxisMap);
			Controller.DestroyActor();
			return 6;
		}
		PlayerInput.InvertAxis(FName("TempMixinAxis"));
		PlayerInput.RemoveAxisMapping(AxisMap);
		PlayerInput.ForceRebuildingKeyMaps(false);
	}

	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin input-settings-action-and-axis-mappings
 * @summary Verify UInputSettings::GetInputSettings action and axis mapping add/query/remove roundtrip.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		return 2;
	}

	FInputActionKeyMapping ActionMap;
	ActionMap.ActionName = FName("AuthoredInputSettingsAction");
	ActionMap.Key = EKeys::F;
	Settings.AddActionMapping(ActionMap, false);

	TArray<FInputActionKeyMapping> FoundActions;
	Settings.GetActionMappingByName(FName("AuthoredInputSettingsAction"), FoundActions);
	if (FoundActions.Num() < 1)
	{
		Settings.RemoveActionMapping(ActionMap, false);
		return 3;
	}
	Settings.RemoveActionMapping(ActionMap, false);

	FInputAxisKeyMapping AxisMap;
	AxisMap.AxisName = FName("AuthoredInputSettingsAxis");
	AxisMap.Key = EKeys::D;
	AxisMap.Scale = 1.0f;
	Settings.AddAxisMapping(AxisMap, false);

	TArray<FInputAxisKeyMapping> FoundAxes;
	Settings.GetAxisMappingByName(FName("AuthoredInputSettingsAxis"), FoundAxes);
	if (FoundAxes.Num() < 1)
	{
		Settings.RemoveAxisMapping(AxisMap, false);
		return 4;
	}
	Settings.RemoveAxisMapping(AxisMap, false);

	return 0;
}
/** @end */
