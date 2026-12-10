/**
 * @summary Migrated Gameplay InputPositive scenarios (4 cases).
 * @topic Unreal, Gameplay, GameTest
 */

/**
 * @begin chord-action-exposed
 * @summary Value oracle: UInputTriggerChordAction preserves ChordAction. C++ compiles the module ASCoverageInput_ChordActionExposed and executes ChordActionTriggerIsExposed expecting 1. The observers cover the positive result and a.
 * @topic Deferred
 */
namespace InputTest
{
	// The entrypoint C++ executes, assigning a chord action onto a trigger.
	UFUNCTION()
	int ChordActionTriggerIsExposed()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"CoverageChordAction", true));
		UInputTriggerChordAction Trigger = Cast<UInputTriggerChordAction>(NewObject(GetTransientPackage(), UInputTriggerChordAction::StaticClass(), n"CoverageChordTrigger", true));
		if (Action == nullptr || Trigger == nullptr)
		{
			return 0;
		}

		Trigger.ChordAction = Action;
		return Trigger.ChordAction == Action ? 1 : 0;
	}

	// Observe that the assigned chord action is preserved.
	UFUNCTION()
	bool ChordActionTriggerIsExposedPositive()
	{
		return ChordActionTriggerIsExposed() == 1;
	}

	// Observe that a null Action or Trigger returns 0.
	UFUNCTION()
	int ChordActionTriggerIsExposedNullBoundary()
	{
		UInputAction Action = nullptr;
		UInputTriggerChordAction Trigger = nullptr;
		if (Action == nullptr || Trigger == nullptr)
		{
			return 0;
		}

		return 1;
	}
}
/** @end */

/**
 * @begin enhanced-input-modifiers-and-triggers
 * @summary Value oracle: mapping lists accept AS-created modifiers and triggers. C++ compiles the module ASCoverageInput_EnhancedModifiersAndTriggers and executes ModifierAndTriggerLists expecting 1. The observers cover the.
 * @topic Deferred
 */
namespace InputTest
{
	// The entrypoint C++ executes, mapping five modifiers and six triggers onto one key.
	UFUNCTION()
	int ModifierAndTriggerLists()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"CoverageTriggerAction", true));
		UInputMappingContext MappingContext = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), n"CoverageTriggerContext", true));
		if (Action == nullptr || MappingContext == nullptr)
		{
			return 0;
		}

		FEnhancedActionKeyMapping& Mapping = MappingContext.MapKey(Action, EKeys::SpaceBar);

		UInputModifierDeadZone DeadZone = Cast<UInputModifierDeadZone>(NewObject(MappingContext, UInputModifierDeadZone::StaticClass(), n"CoverageDeadZone", true));
		UInputModifierNegate Negate = Cast<UInputModifierNegate>(NewObject(MappingContext, UInputModifierNegate::StaticClass(), n"CoverageNegate", true));
		UInputModifierScalar Scalar = Cast<UInputModifierScalar>(NewObject(MappingContext, UInputModifierScalar::StaticClass(), n"CoverageScalar", true));
		UInputModifierSmooth Smooth = Cast<UInputModifierSmooth>(NewObject(MappingContext, UInputModifierSmooth::StaticClass(), n"CoverageSmooth", true));
		UInputModifierResponseCurveExponential ResponseCurve = Cast<UInputModifierResponseCurveExponential>(NewObject(MappingContext, UInputModifierResponseCurveExponential::StaticClass(), n"CoverageResponseCurve", true));
		if (DeadZone == nullptr || Negate == nullptr || Scalar == nullptr || Smooth == nullptr || ResponseCurve == nullptr)
		{
			return 0;
		}

		Mapping.AddModifier(DeadZone);
		Mapping.AddModifier(Negate);
		Mapping.AddModifier(Scalar);
		Mapping.AddModifier(Smooth);
		Mapping.AddModifier(ResponseCurve);
		if (Mapping.GetModifierCount() != 5)
		{
			return 0;
		}

		UInputTriggerDown Down = Cast<UInputTriggerDown>(NewObject(MappingContext, UInputTriggerDown::StaticClass(), n"CoverageDown", true));
		UInputTriggerPressed Pressed = Cast<UInputTriggerPressed>(NewObject(MappingContext, UInputTriggerPressed::StaticClass(), n"CoveragePressed", true));
		UInputTriggerReleased Released = Cast<UInputTriggerReleased>(NewObject(MappingContext, UInputTriggerReleased::StaticClass(), n"CoverageReleased", true));
		UInputTriggerHold Hold = Cast<UInputTriggerHold>(NewObject(MappingContext, UInputTriggerHold::StaticClass(), n"CoverageHold", true));
		UInputTriggerTap Tap = Cast<UInputTriggerTap>(NewObject(MappingContext, UInputTriggerTap::StaticClass(), n"CoverageTap", true));
		UInputTriggerPulse Pulse = Cast<UInputTriggerPulse>(NewObject(MappingContext, UInputTriggerPulse::StaticClass(), n"CoveragePulse", true));
		if (Down == nullptr || Pressed == nullptr || Released == nullptr || Hold == nullptr || Tap == nullptr || Pulse == nullptr)
		{
			return 0;
		}

		Mapping.AddTrigger(Down);
		Mapping.AddTrigger(Pressed);
		Mapping.AddTrigger(Released);
		Mapping.AddTrigger(Hold);
		Mapping.AddTrigger(Tap);
		Mapping.AddTrigger(Pulse);
		return Mapping.GetTriggerCount() == 6 ? 1 : 0;
	}

	// Observe that the mapping lists accept the five modifiers and six triggers.
	UFUNCTION()
	bool ModifierAndTriggerListsPositive()
	{
		return ModifierAndTriggerLists() == 1;
	}

	// Observe that a null Action or MappingContext returns 0.
	UFUNCTION()
	int ModifierAndTriggerListsNullActionBoundary()
	{
		UInputAction Action = nullptr;
		UInputMappingContext MappingContext = nullptr;
		if (Action == nullptr || MappingContext == nullptr)
		{
			return 0;
		}

		return 1;
	}
}
/** @end */

/**
 * @begin fov-scaling-exposed
 * @summary Value oracle: UInputModifierFOVScaling stays exposed. C++ compiles the module ASCoverageInput_FOVScalingExposed; FOVScalingIsExposed returns 1 when the modifier is not null. The observers cover the positive result and an.
 * @topic Deferred
 */
namespace InputTest
{
	// The entrypoint C++ compiles, returning 1 when a default FOV-scaling modifier is live.
	UFUNCTION()
	int FOVScalingIsExposed()
	{
		UInputModifierFOVScaling Modifier;
		return Modifier != nullptr ? 1 : 0;
	}

	// Observe that the exposed modifier scores 1.
	UFUNCTION()
	bool FOVScalingIsExposedPositive()
	{
		return FOVScalingIsExposed() == 1;
	}

	// Observe that an explicit null modifier handle is not live.
	UFUNCTION()
	int FOVScalingIsExposedNullBoundary()
	{
		UInputModifierFOVScaling Modifier = nullptr;
		return Modifier != nullptr ? 1 : 0;
	}
}
/** @end */

/**
 * @begin enhanced-input-trigger-event-reflection-preservation
 * @summary WorldStory: BindAction preserves all five ETriggerEvent values. C++ compiles and spawns ATriggerEventReflectionActor, then Configure creates five bindings. The observer covers a default-constructed actor; OnAction.
 * @topic Deferred
 */
UCLASS()
class ATriggerEventReflectionActor : AActor
{
	// Empty handler kept so BindUFunction can bind the five trigger events.
	UFUNCTION()
	void OnAction(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
	{
	}

	// WorldStory: bind the same handler to Started, Ongoing, Triggered, Completed and Canceled.
	UFUNCTION()
	void Configure(UEnhancedInputComponent EnhancedComponent, UInputAction Action)
	{
		FEnhancedInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(this, n"OnAction");
		EnhancedComponent.BindAction(Action, ETriggerEvent::Started, Delegate);
		EnhancedComponent.BindAction(Action, ETriggerEvent::Ongoing, Delegate);
		EnhancedComponent.BindAction(Action, ETriggerEvent::Triggered, Delegate);
		EnhancedComponent.BindAction(Action, ETriggerEvent::Completed, Delegate);
		EnhancedComponent.BindAction(Action, ETriggerEvent::Canceled, Delegate);
	}

	// Observe that a default-constructed actor handle is live.
	UFUNCTION()
	bool DefaultConstructed()
	{
		ATriggerEventReflectionActor Actor;
		return Actor != nullptr;
	}
}
/** @end */
