/**
 * @summary Verify Enhanced Input component bindings, input mapping contexts, action values, and binding handle lifecycle in a headless world.
 * @topic Unreal, Input, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin input-action-value-operations
 * @summary Verify FInputActionValue constructors, type conversions, axis accessors, and key type queries.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	FInputActionValue Axis1D(2.5f);
	if (!Axis1D.IsNonZero() || FMath::Abs(Axis1D.GetAxis1D() - 2.5f) > 0.001f || !Axis1D.Get())
	{
		return 2;
	}

	FInputActionValue Axis2D(FVector2D(3.0, -4.0));
	FVector2D Read2D = Axis2D.GetAxis2D();
	if (FMath::Abs(Read2D.X - 3.0) > 0.001 || FMath::Abs(Read2D.Y + 4.0) > 0.001)
	{
		return 3;
	}

	FInputActionValue Axis3D(FVector(1.0, 2.0, 3.0));
	FVector Read3D = Axis3D.GetAxis3D();
	if (FMath::Abs(Read3D.Z - 3.0) > 0.001)
	{
		return 4;
	}

	FInputActionValue TypedVal(EInputActionValueType::Axis2D, FVector(5.0, 6.0, 7.0));
	TypedVal.ConvertToType(EInputActionValueType::Axis1D);
	if (FMath::Abs(TypedVal.GetAxis1D() - 5.0f) > 0.001f)
	{
		return 5;
	}

	TypedVal.ConvertToType(Axis3D);
	if (!TypedVal.IsNonZero())
	{
		return 6;
	}

	Axis1D += FInputActionValue(1.5f);
	Axis1D *= 2.0f;
	if (FMath::Abs(Axis1D.GetAxis1D() - 8.0f) > 0.001f)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin input-mapping-context-and-action
 * @summary Verify UInputAction settings and UInputMappingContext MapKey, UnmapKey, modifiers, triggers, and counts.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UInputAction MoveAction = Cast<UInputAction>(
		NewObject(GetTransientPackage(), UInputAction::StaticClass(), NAME_None, true));
	UInputAction JumpAction = Cast<UInputAction>(
		NewObject(GetTransientPackage(), UInputAction::StaticClass(), NAME_None, true));
	UInputMappingContext Context = Cast<UInputMappingContext>(
		NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), NAME_None, true));
	if (MoveAction == nullptr || JumpAction == nullptr || Context == nullptr)
	{
		return 2;
	}

	MoveAction.SetValueType(EInputActionValueType::Axis2D);
	if (MoveAction.GetValueType() != EInputActionValueType::Axis2D)
	{
		return 3;
	}

	MoveAction.SetAccumulationBehavior(EInputActionAccumulationBehavior::Cumulative);
	if (MoveAction.GetAccumulationBehavior() != EInputActionAccumulationBehavior::Cumulative)
	{
		return 4;
	}

	FEnhancedActionKeyMapping& MoveMapping = Context.MapKey(MoveAction, EKeys::W);
	if (MoveMapping.GetAction() != MoveAction || MoveMapping.GetKey() != EKeys::W)
	{
		return 5;
	}

	UInputModifierNegate NegateMod = Cast<UInputModifierNegate>(
		NewObject(GetTransientPackage(), UInputModifierNegate::StaticClass(), NAME_None, true));
	UInputTriggerPressed PressedTrigger = Cast<UInputTriggerPressed>(
		NewObject(GetTransientPackage(), UInputTriggerPressed::StaticClass(), NAME_None, true));
	if (NegateMod != nullptr)
	{
		MoveMapping.AddModifier(NegateMod);
		if (MoveMapping.GetModifierCount() != 1)
		{
			return 6;
		}
		MoveMapping.ClearModifiers();
		if (MoveMapping.GetModifierCount() != 0)
		{
			return 7;
		}
	}
	if (PressedTrigger != nullptr)
	{
		MoveMapping.AddTrigger(PressedTrigger);
		if (MoveMapping.GetTriggerCount() != 1)
		{
			return 8;
		}
		MoveMapping.ClearTriggers();
		if (MoveMapping.GetTriggerCount() != 0)
		{
			return 9;
		}
	}

	Context.MapKey(JumpAction, EKeys::SpaceBar);
	if (Context.GetMappingCount() != 2 || !Context.HasMappingForInputAction(JumpAction))
	{
		return 10;
	}

	Context.UnmapKey(JumpAction, EKeys::SpaceBar);
	if (Context.HasMappingForInputAction(JumpAction) || Context.GetMappingCount() != 1)
	{
		return 11;
	}

	Context.UnmapAllKeysFromAction(MoveAction);
	if (Context.GetMappingCount() != 0)
	{
		return 12;
	}

	Context.MapKey(JumpAction, EKeys::SpaceBar);
	Context.UnmapAll();
	if (Context.GetMappingCount() != 0)
	{
		return 13;
	}

	return 0;
}
/** @end */

/**
 * @begin enhanced-input-component-bindings
 * @summary Verify UEnhancedInputComponent action event/value bindings, handles, removal, and clearing.
 */
UCLASS()
class UEnhancedInputCallbackReceiver : UObject
{
	UPROPERTY()
	int32 TriggeredCount = 0;

	UFUNCTION()
	void OnActionTriggered(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
	{
		TriggeredCount++;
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
	if (Controller == nullptr)
	{
		return 2;
	}

	UEnhancedInputComponent EnhancedComp = Cast<UEnhancedInputComponent>(
		NewObject(Controller, UEnhancedInputComponent::StaticClass(), NAME_None, true));
	UInputAction FireAction = Cast<UInputAction>(
		NewObject(GetTransientPackage(), UInputAction::StaticClass(), NAME_None, true));
	UEnhancedInputCallbackReceiver Receiver = Cast<UEnhancedInputCallbackReceiver>(
		NewObject(GetTransientPackage(), UEnhancedInputCallbackReceiver::StaticClass(), NAME_None, true));
	if (EnhancedComp == nullptr || FireAction == nullptr || Receiver == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	EnhancedComp.SetShouldFireDelegatesInEditor(true);
	if (!EnhancedComp.ShouldFireDelegatesInEditor())
	{
		Controller.DestroyActor();
		return 4;
	}

	FEnhancedInputActionHandlerDynamicSignature ActionDelegate;
	ActionDelegate.BindUFunction(Receiver, FName("OnActionTriggered"));
	FEnhancedInputActionEventBinding& EventBinding = EnhancedComp.BindAction(FireAction, ETriggerEvent::Triggered, ActionDelegate);
	uint32 EventHandle = EventBinding.GetHandle();
	if (EventHandle == 0 || EventBinding.GetAction() != FireAction || EventBinding.GetTriggerEvent() != ETriggerEvent::Triggered)
	{
		Controller.DestroyActor();
		return 5;
	}
	if (!EventBinding.IsBoundToObject(Receiver) || !EnhancedComp.HasBindings())
	{
		Controller.DestroyActor();
		return 6;
	}

	FEnhancedInputActionValueBinding& ValueBinding = EnhancedComp.BindActionValue(FireAction);
	if (ValueBinding.GetHandle() == 0 || ValueBinding.GetAction() != FireAction)
	{
		Controller.DestroyActor();
		return 7;
	}

	FInputActionValue PolledValue = EnhancedComp.GetBoundActionValue(FireAction);
	if (PolledValue.IsNonZero())
	{
		Controller.DestroyActor();
		return 8;
	}

	bool bRemovedEvent = EnhancedComp.RemoveBindingByHandle(EventHandle);
	if (!bRemovedEvent)
	{
		Controller.DestroyActor();
		return 9;
	}

	EnhancedComp.ClearActionValueBindings();
	EnhancedComp.ClearActionEventBindings();
	EnhancedComp.ClearDebugKeyBindings();
	EnhancedComp.ClearActionBindings();
	EnhancedComp.ClearBindingsForObject(Receiver);
	if (EnhancedComp.HasBindings())
	{
		Controller.DestroyActor();
		return 10;
	}

	Controller.DestroyActor();
	return 0;
}
/** @end */
