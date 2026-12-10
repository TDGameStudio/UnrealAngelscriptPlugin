/**
 * @summary Migrated Definitions MetaPositive scenarios (41 cases).
 * @topic Unreal, Definitions, GameTest
 */

/**
 * @begin add-file-emits-game-virtual-path-metadata
 * @summary Preprocessor AddFile emits one game virtual-path code section whose entrypoint returns 9. The observers cover the nominal return and a repeated call.
 */
namespace MetaTest
{
	// Return the constant that C++ records as the AddFile oracle.
	UFUNCTION()
	int Entry()
	{
		return 9;
	}

	// Observe that Entry reports 9.
	UFUNCTION()
	int EntryNominal()
	{
		return Entry();
	}

	// Observe that repeating Entry is stable.
	UFUNCTION()
	bool RepeatCall()
	{
		if (Entry() != 9)
		{
			return false;
		}
		return Entry() == 9;
	}
}
/** @end */

/**
 * @begin c-var-existing-variable-preserves-native-metadata
 * @summary FConsoleVariable reuses native CVar metadata when the name already exists, so a script default of 99 must not replace the native value. The runner owns the native CVar and supplies ExistingName.
 * @topic Deferred
 */
namespace MetaTest
{
	// Bind an existing CVar with a script default that must not replace native metadata.
	UFUNCTION()
	int ReadExistingWithDifferentDefaults(const FString&in ExistingName)
	{
		FConsoleVariable Var(ExistingName, 99, "Script default should not replace native CVar metadata");
		return Var.GetInt();
	}

	// Bind the same existing CVar and write 21 through it.
	UFUNCTION()
	int UpdateExistingWithDifferentDefaults(const FString&in ExistingName)
	{
		FConsoleVariable Var(ExistingName, 99, "Script default should not replace native CVar metadata");
		Var.SetInt(21);
		return Var.GetInt();
	}

	// Observe that reading through a different default still returns the native value.
	UFUNCTION()
	int ReadNative(const FString&in ExistingName)
	{
		if (ExistingName.Len() == 0)
		{
			throw("TS-DEF-0056 setup: required ExistingName is empty");
		}
		return ReadExistingWithDifferentDefaults(ExistingName);
	}

	// Observe that writing 21 through the existing CVar is accepted.
	UFUNCTION()
	int UpdateNative(const FString&in ExistingName)
	{
		if (ExistingName.Len() == 0)
		{
			throw("TS-DEF-0056 setup: required ExistingName is empty");
		}
		return UpdateExistingWithDifferentDefaults(ExistingName);
	}

	// Observe that the script default of 99 is not applied over native metadata.
	UFUNCTION()
	bool ScriptDefaultNotApplied(const FString&in ExistingName, int BaselineExisting)
	{
		if (ExistingName.Len() == 0)
		{
			throw("TS-DEF-0056 setup: required ExistingName is empty");
		}
		if (ReadExistingWithDifferentDefaults(ExistingName) != BaselineExisting)
		{
			return false;
		}
		return ReadExistingWithDifferentDefaults(ExistingName) != 99;
	}
}
/** @end */

/**
 * @begin enhanced-input-action-and-mapping-metadata
 * @summary Enhanced Input action and mapping metadata helpers: value type, accumulation, MapKey, modifiers, triggers, clear and rebind. A null NewObject path returns 0.
 * @topic Deferred
 */
namespace MetaTest
{
	// Build two actions and a mapping context, then map, modify, trigger, clear and rebind.
	UFUNCTION()
	int ActionAndMappingMetadata()
	{
		UInputAction MoveAction = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"CoverageMetadataMoveAction", true));
		UInputAction ConfirmAction = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"CoverageMetadataConfirmAction", true));
		UInputMappingContext MappingContext = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), n"CoverageMetadataContext", true));
		if (MoveAction == nullptr || ConfirmAction == nullptr || MappingContext == nullptr)
		{
			return 0;
		}

		MoveAction.SetValueType(EInputActionValueType::Axis2D);
		MoveAction.SetAccumulationBehavior(EInputActionAccumulationBehavior::Cumulative);
		ConfirmAction.SetValueType(EInputActionValueType::Boolean);
		ConfirmAction.SetAccumulationBehavior(EInputActionAccumulationBehavior::TakeHighestAbsoluteValue);
		if (MoveAction.GetValueType() != EInputActionValueType::Axis2D)
		{
			return 0;
		}
		if (MoveAction.GetAccumulationBehavior() != EInputActionAccumulationBehavior::Cumulative)
		{
			return 0;
		}
		if (ConfirmAction.GetValueType() != EInputActionValueType::Boolean)
		{
			return 0;
		}

		FEnhancedActionKeyMapping& MoveMapping = MappingContext.MapKey(MoveAction, EKeys::Gamepad_Left2D);
		FEnhancedActionKeyMapping& ConfirmMapping = MappingContext.MapKey(ConfirmAction, EKeys::Gamepad_FaceButton_Bottom);
		if (MappingContext.GetMappingCount() != 2)
		{
			return 0;
		}

		UInputModifierNegate Negate = Cast<UInputModifierNegate>(NewObject(MappingContext, UInputModifierNegate::StaticClass(), n"CoverageMetadataNegate", true));
		UInputModifierScalar Scalar = Cast<UInputModifierScalar>(NewObject(MappingContext, UInputModifierScalar::StaticClass(), n"CoverageMetadataScalar", true));
		UInputTriggerCombo Combo = Cast<UInputTriggerCombo>(NewObject(MappingContext, UInputTriggerCombo::StaticClass(), n"CoverageMetadataCombo", true));
		UInputTriggerDown Down = Cast<UInputTriggerDown>(NewObject(MappingContext, UInputTriggerDown::StaticClass(), n"CoverageMetadataDown", true));
		if (Negate == nullptr || Scalar == nullptr || Combo == nullptr || Down == nullptr)
		{
			return 0;
		}

		MoveMapping.AddModifier(Negate);
		MoveMapping.AddModifier(Scalar);
		ConfirmMapping.AddTrigger(Combo);
		ConfirmMapping.AddTrigger(Down);
		if (MoveMapping.GetModifierCount() != 2 || ConfirmMapping.GetTriggerCount() != 2)
		{
			return 0;
		}

		MoveMapping.ClearModifiers();
		ConfirmMapping.ClearTriggers();
		if (MoveMapping.GetModifierCount() != 0 || ConfirmMapping.GetTriggerCount() != 0)
		{
			return 0;
		}

		ConfirmMapping.SetAction(MoveAction);
		ConfirmMapping.SetKey(EKeys::Enter);
		if (ConfirmMapping.GetAction() != MoveAction)
		{
			return 0;
		}
		if (ConfirmMapping.GetKey() != EKeys::Enter)
		{
			return 0;
		}
		return 1;
	}

	// Observe the nominal metadata walk.
	UFUNCTION()
	int ActionAndMappingMetadataNominal()
	{
		return ActionAndMappingMetadata();
	}

	// Observe that a null action handle is the empty NewObject boundary.
	UFUNCTION()
	int NullObjectBoundary()
	{
		UInputAction Missing = Cast<UInputAction>(nullptr);
		if (Missing == nullptr)
		{
			return 0;
		}
		return 1;
	}
}
/** @end */

/**
 * @begin function-default-metadata-round-trip
 * @summary Default-argument metadata round-trips so omitting Value and Extra uses 21 and 7. Entry sums 14 with those defaults to 42. The observers cover the nominal sum, explicit zeros and a repeated call.
 */
namespace MetaTest
{
	// Sum a required argument with two defaulted extras.
	UFUNCTION()
	int SumWithDefaults(int Required, int Value = 21, int Extra = 7)
	{
		return Required + Value + Extra;
	}

	// Call SumWithDefaults with only the required argument so defaults apply.
	UFUNCTION()
	int Entry()
	{
		return SumWithDefaults(14);
	}

	// Observe that omitted defaults and explicit matching defaults both yield 42.
	UFUNCTION()
	bool FunctionDefaultNominal()
	{
		if (Entry() != 42)
		{
			return false;
		}
		return SumWithDefaults(14, 21, 7) == 42;
	}

	// Observe that explicit zeros override the defaults.
	UFUNCTION()
	bool ExplicitZerosBoundary()
	{
		return SumWithDefaults(14, 0, 0) == 14;
	}

	// Observe that repeating Entry is stable.
	UFUNCTION()
	bool RepeatCall()
	{
		return Entry() == Entry();
	}
}
/** @end */

/**
 * @begin blueprint-event-default-implementations
 * @summary BlueprintEvent default implementations run from TestNativeEvents. After BeginPlay, NativeEventResult is 15 and NativeEventString is "Test Test Test". ProcessNativeEvent(0) is 0 and FormatNativeEvent("", 0) is empty.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageMacrosBlueprintEventDefaultsActor : AActor
{
	UPROPERTY()
	int NativeEventResult = 0;

	UPROPERTY()
	FString NativeEventString;

	// BlueprintEvent default that doubles the input.
	UFUNCTION(BlueprintEvent, Category="Events")
	int ProcessNativeEvent(int Input)
	{
		return Input * 2;
	}

	// BlueprintEvent default that repeats Input Count times, separated by spaces.
	UFUNCTION(BlueprintEvent, Category="Events")
	FString FormatNativeEvent(const FString&in Input, int Count)
	{
		FString Result = Input;
		for (int i = 1; i < Count; i++)
		{
			Result = Result + " " + Input;
		}
		return Result;
	}

	// BlueprintEvent default that stores Value times 3.
	UFUNCTION(BlueprintEvent, Category="Events")
	void ExecuteNativeEvent(int Value)
	{
		NativeEventResult = Value * 3;
	}

	// Call the three native-event defaults in order.
	UFUNCTION(BlueprintCallable, Category="Testing")
	void TestNativeEvents()
	{
		int Result = ProcessNativeEvent(10);
		NativeEventResult = Result;

		NativeEventString = FormatNativeEvent("Test", 3);

		ExecuteNativeEvent(5);
	}

	// WorldStory: BeginPlay runs TestNativeEvents.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TestNativeEvents();
	}

	// Observe NativeEventResult after play.
	UFUNCTION()
	int NativeEventResultValue()
	{
		return NativeEventResult;
	}

	// Observe NativeEventString after play.
	UFUNCTION()
	FString NativeEventStringValue()
	{
		return NativeEventString;
	}

	// Observe that ProcessNativeEvent(0) is 0.
	UFUNCTION()
	int ProcessZeroBoundary()
	{
		return ProcessNativeEvent(0);
	}

	// Observe that FormatNativeEvent of an empty string with count 0 is empty.
	UFUNCTION()
	int FormatEmptyCount()
	{
		FString Empty;
		return FormatNativeEvent(Empty, 0).Len();
	}
}
/** @end */

/**
 * @begin blueprint-event-metadata-and-dispatch
 * @summary BlueprintEvent dispatch through TriggerEvent. BeginPlay calls TriggerEvent(21) so EventCallCount is 1 and EventValue is 42. CalculateValue(0) is 0.
 * @topic BeginPlay
 */
UCLASS()
class ACoveragesMacrosBlueprintEventActor : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	int EventValue = 0;

	// BlueprintEvent that records the call and stores Value.
	UFUNCTION(BlueprintEvent, Category="Events")
	void OnCustomEvent(int Value)
	{
		EventCallCount++;
		EventValue = Value;
	}

	// BlueprintEvent that doubles the input.
	UFUNCTION(BlueprintEvent, Category="Events")
	int CalculateValue(int Input)
	{
		return Input * 2;
	}

	// BlueprintEvent that records IntParam and VectorParam.X.
	UFUNCTION(BlueprintEvent, Category="Events")
	void OnComplexEvent(int IntParam, FString StringParam, FVector VectorParam)
	{
		EventCallCount += IntParam;
		EventValue = int(VectorParam.X);
	}

	// Dispatch OnCustomEvent with CalculateValue of the supplied Value.
	UFUNCTION(BlueprintCallable, Category="Testing")
	void TriggerEvent(int Value)
	{
		OnCustomEvent(CalculateValue(Value));
	}

	// WorldStory: BeginPlay dispatches TriggerEvent(21).
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TriggerEvent(21);
	}

	// Observe EventCallCount after play.
	UFUNCTION()
	int EventCallCountValue()
	{
		return EventCallCount;
	}

	// Observe EventValue after play.
	UFUNCTION()
	int EventValueStored()
	{
		return EventValue;
	}

	// Observe that CalculateValue(0) is 0.
	UFUNCTION()
	int CalculateZeroBoundary()
	{
		return CalculateValue(0);
	}

	// Observe that TriggerEvent(0) writes EventValue 0.
	UFUNCTION()
	int TriggerZero()
	{
		EventCallCount = 0;
		TriggerEvent(0);
		return EventValue;
	}
}
/** @end */

/**
 * @begin clamp-min-max-meta
 * @summary ClampMin and ClampMax metadata on int, float and double properties. C++ reflects the meta keys on FProperty. The observers cover the declared defaults, a zero write and copy independence.
 * @topic Deferred
 */
UCLASS()
class ACoverageMetaClampActor : AActor
{
	UPROPERTY(meta = (ClampMin = "0", ClampMax = "100"))
	int ClampedInt = 50;

	UPROPERTY(meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ClampedFloat = 0.5f;

	UPROPERTY(meta = (ClampMin = "-10.0", ClampMax = "10.0"))
	double ClampedDouble = 0.0;

	UPROPERTY(meta = (ClampMin = "0"))
	int OnlyMinInt = 10;

	UPROPERTY(meta = (ClampMax = "255"))
	int OnlyMaxInt = 100;

	// Observe the ClampedInt default.
	UFUNCTION()
	int ClampedIntDefault()
	{
		return ClampedInt;
	}

	// Observe the ClampedFloat default.
	UFUNCTION()
	float ClampedFloatDefault()
	{
		return ClampedFloat;
	}

	// Observe the ClampedDouble default.
	UFUNCTION()
	double ClampedDoubleDefault()
	{
		return ClampedDouble;
	}

	// Observe the OnlyMinInt default.
	UFUNCTION()
	int OnlyMinIntDefault()
	{
		return OnlyMinInt;
	}

	// Observe the OnlyMaxInt default.
	UFUNCTION()
	int OnlyMaxIntDefault()
	{
		return OnlyMaxInt;
	}

	// Observe that writing zero to the int properties is accepted.
	UFUNCTION()
	int ZeroBoundary()
	{
		ClampedInt = 0;
		OnlyMinInt = 0;
		OnlyMaxInt = 0;
		return ClampedInt + OnlyMinInt + OnlyMaxInt;
	}

	// Observe that writing this instance leaves another instance's default untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageMetaClampActor Second)
	{
		if (Second is null)
		{
			throw("ClampMinMaxMeta setup: required Second is null");
		}
		ClampedInt = 1;
		Second.ClampedInt = 50;
		if (ClampedInt != 1)
		{
			return false;
		}
		return Second.ClampedInt == 50;
	}
}
/** @end */

/**
 * @begin class-enum-meta-shapes
 * @summary UCLASS, UENUM and UMETA preprocessor macro shapes. Alpha is the default enumerator and Beta is the next value. An unset abstract carrier handle stays null.
 * @topic Deferred
 */
UENUM(BlueprintType)
enum class EMacroState : uint8
{
	// Alpha Friendly
	Alpha,
	Beta UMETA(DisplayName="Beta Friendly"),
};

UCLASS(Abstract, BlueprintType)
class UMacroCarrier : UObject
{
	// Observe that Alpha is the default enumerator.
	UFUNCTION()
	int AlphaDefault()
	{
		return int(EMacroState::Alpha);
	}

	// Observe that Beta is the next enumerator.
	UFUNCTION()
	int BetaBoundary()
	{
		return int(EMacroState::Beta);
	}

	// Observe that an unset abstract carrier handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		UMacroCarrier Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin component-destroy-component-promote-children-and-k2-metadata
 * @summary DestroyComponent(true) promotes children. C++ verifies DestroyReturned, ParentBeingDestroyedAfterCall and ChildReattachedToRoot by path. Defaults are false and ChildProbe.EndPlayCount is 0.
 * @topic Deferred
 */
UCLASS()
class UCoverageDestroyPromoteChildComponent : USceneComponent
{
	UPROPERTY()
	int EndPlayCount = 0;

	// Count EndPlay so C++ can tell a promoted child from a destroyed one.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		EndPlayCount++;
	}
}

UCLASS()
class ACoverageComponentDestroyPromoteActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCoverageDestroyPromoteChildComponent ParentProbe;

	UPROPERTY(DefaultComponent, Attach=ParentProbe)
	UCoverageDestroyPromoteChildComponent ChildProbe;

	UPROPERTY()
	bool DestroyReturned = false;

	UPROPERTY()
	bool ParentBeingDestroyedAfterCall = false;

	UPROPERTY()
	bool ChildReattachedToRoot = false;

	// Destroy the parent with bPromoteChildren so the child reattaches to Root.
	UFUNCTION()
	void DestroyParentWithPromotedChild()
	{
		if (ParentProbe == nullptr || ChildProbe == nullptr || Root == nullptr)
		{
			return;
		}

		ParentProbe.DestroyComponent(true);
		DestroyReturned = true;
		ParentBeingDestroyedAfterCall = ParentProbe.IsBeingDestroyed();
		ChildReattachedToRoot = ChildProbe.GetAttachParent() == Root;
	}

	// Observe that the destroy flags default to false.
	UFUNCTION()
	bool DefaultsFalse()
	{
		if (DestroyReturned)
		{
			return false;
		}
		if (ParentBeingDestroyedAfterCall)
		{
			return false;
		}
		return !ChildReattachedToRoot;
	}

	// Observe that ChildProbe has not ended play yet.
	UFUNCTION()
	int ChildEndPlayDefault()
	{
		if (ChildProbe == nullptr)
		{
			return -1;
		}
		return ChildProbe.EndPlayCount;
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		ACoverageComponentDestroyPromoteActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin custom-metadata-keys-round-trip
 * @summary Custom meta keys round-trip on the class, a property and a function. C++ reads CoverageClassKey, CoveragePropertyKey and CoverageFunctionKey. The observers cover ReadValue, a zero write and a null default handle.
 * @topic Deferred
 */
UCLASS(meta=(CoverageClassKey="ClassValue", DisplayName="Coverage Metadata Actor"))
class ACoverageMacrosMetadataActor : AActor
{
	UPROPERTY(meta=(CoveragePropertyKey="PropertyValue", ClampMin="1"))
	int ReflectedValue = 7;

	// Return the reflected property through the annotated function.
	UFUNCTION(BlueprintCallable, meta=(CoverageFunctionKey="FunctionValue", Keywords="coverage metadata"))
	int ReadValue() const
	{
		return ReflectedValue;
	}

	// Observe that ReadValue reports the declared default.
	UFUNCTION()
	int ReadValueDefault()
	{
		return ReadValue();
	}

	// Observe that writing zero still reads back through ReadValue.
	UFUNCTION()
	int ZeroBoundary()
	{
		ReflectedValue = 0;
		return ReadValue();
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		ACoverageMacrosMetadataActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin deprecated-component-warns-but-publishes-actor
 * @summary A Deprecated DefaultComponent warns but still compiles and publishes. The actor class is published with DeprecatedRoot present after spawn.
 * @topic Deferred
 */
UCLASS(Deprecated)
class UComponentVerifyClassDeprecatedSceneComponent : USceneComponent
{
}

UCLASS()
class AComponentVerifyClassDeprecatedActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UComponentVerifyClassDeprecatedSceneComponent DeprecatedRoot;

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		AComponentVerifyClassDeprecatedActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}

	// Observe that DeprecatedRoot is present after spawn.
	UFUNCTION()
	bool RootPresent()
	{
		return DeprecatedRoot != nullptr;
	}

	// Observe that assigning one unset handle aliases the other.
	UFUNCTION()
	bool AssignAliases()
	{
		AComponentVerifyClassDeprecatedActor First;
		AComponentVerifyClassDeprecatedActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin developer-only-module-reports-editor-only-root-diagnostic-during-generation
 * @summary A developer-only module still publishes EditorRoot while reporting VerifyClass. bCompiled is true. Keep the EditorRoot name.
 * @topic Deferred
 */
UCLASS()
class AComponentVerifyClassDeveloperOnlyBypassActor : AActor
{
	// EDITOR keeps EditorRoot as the DefaultComponent RootComponent.
#if EDITOR
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent EditorRoot;
#endif

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		AComponentVerifyClassDeveloperOnlyBypassActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}

	// Observe that EditorRoot is present in the editor build.
	UFUNCTION()
	bool EditorRootPresent()
	{
		return EditorRoot != nullptr;
	}

	// Observe that assigning one unset handle aliases the other.
	UFUNCTION()
	bool AssignAliases()
	{
		AComponentVerifyClassDeveloperOnlyBypassActor First;
		AComponentVerifyClassDeveloperOnlyBypassActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin display-name-meta
 * @summary DisplayName metadata on mixed property types. C++ reflects the DisplayName keys on FProperty. The observers cover the declared defaults, a zero HP write and an empty name with the inactive flag.
 */
UCLASS()
class ACoverageMetaDisplayNameActor : AActor
{
	UPROPERTY(meta = (DisplayName = "Health Points"))
	int HP = 100;

	UPROPERTY(meta = (DisplayName = "Movement Speed (m/s)"))
	float Speed = 5.0f;

	UPROPERTY(meta = (DisplayName = "Player Name"))
	FString PlayerName = "John";

	UPROPERTY(meta = (DisplayName = "Is Active?"))
	bool bActive = true;

	// Observe the HP default.
	UFUNCTION()
	int HPDefault()
	{
		return HP;
	}

	// Observe the Speed default.
	UFUNCTION()
	float SpeedDefault()
	{
		return Speed;
	}

	// Observe the PlayerName default.
	UFUNCTION()
	FString PlayerNameDefault()
	{
		return PlayerName;
	}

	// Observe the bActive default.
	UFUNCTION()
	bool ActiveDefault()
	{
		return bActive;
	}

	// Observe that writing zero HP is accepted.
	UFUNCTION()
	int ZeroHPBoundary()
	{
		HP = 0;
		return HP;
	}

	// Observe that an empty name and inactive flag write back.
	UFUNCTION()
	bool EmptyNameAndInactive()
	{
		PlayerName = "";
		bActive = false;
		if (PlayerName.Len() != 0)
		{
			return false;
		}
		return !bActive;
	}
}
/** @end */

/**
 * @begin edit-condition-meta
 * @summary EditCondition metadata pointing at sibling bools. C++ reflects the EditCondition keys on FProperty. The observers cover the declared defaults, a disabled zero health write and copy independence.
 * @topic Deferred
 */
UCLASS()
class ACoverageMetaEditConditionActor : AActor
{
	UPROPERTY()
	bool bEnableHealth = true;

	UPROPERTY(meta = (EditCondition = "bEnableHealth"))
	int Health = 100;

	UPROPERTY()
	bool bEnableSpeed = false;

	UPROPERTY(meta = (EditCondition = "bEnableSpeed"))
	float Speed = 5.0f;

	UPROPERTY()
	bool bEnableDamage = true;

	UPROPERTY(meta = (EditCondition = "bEnableDamage"))
	float DamageMultiplier = 1.5f;

	// Observe the Health default.
	UFUNCTION()
	int HealthDefault()
	{
		return Health;
	}

	// Observe the bEnableHealth default.
	UFUNCTION()
	bool EnableHealthDefault()
	{
		return bEnableHealth;
	}

	// Observe the bEnableSpeed default.
	UFUNCTION()
	bool EnableSpeedDefault()
	{
		return bEnableSpeed;
	}

	// Observe the DamageMultiplier default.
	UFUNCTION()
	float DamageMultiplierDefault()
	{
		return DamageMultiplier;
	}

	// Observe that disabling the health flag and writing zero health is accepted.
	UFUNCTION()
	int ZeroHealthAndDisabled()
	{
		bEnableHealth = false;
		Health = 0;
		return Health;
	}

	// Observe that writing this instance leaves another instance's default untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageMetaEditConditionActor Second)
	{
		if (Second is null)
		{
			throw("EditConditionMeta setup: required Second is null");
		}
		Health = 1;
		Second.Health = 100;
		if (Health != 1)
		{
			return false;
		}
		if (Second.Health != 100)
		{
			return false;
		}
		return Second.bEnableHealth;
	}
}
/** @end */

/**
 * @begin editor-condition-active-branch-reflects
 * @summary #if EDITOR keeps ActiveBranchValue and GetBranchValue. GetBranchValue reports 57. InactiveBranchValue is not reflected in the editor build.
 * @topic Deferred
 */
UCLASS()
class ACoverageMacrosEditorConditionActor : AActor
{
	// The accepted condition: EDITOR is a supported flag, so the members inside it are kept.
#if EDITOR
	UPROPERTY()
	int ActiveBranchValue = 57;

	// Return the editor-side branch value.
	UFUNCTION()
	int GetBranchValue() const
	{
		return ActiveBranchValue;
	}

	// Observe that writing zero still reads back through GetBranchValue.
	UFUNCTION()
	int ZeroBoundary()
	{
		ActiveBranchValue = 0;
		return GetBranchValue();
	}
#else
	UPROPERTY()
	int InactiveBranchValue = -1;

	// Return the non-editor branch value.
	UFUNCTION()
	int GetBranchValue() const
	{
		return InactiveBranchValue;
	}
#endif

	// Observe that GetBranchValue reports the active branch.
	UFUNCTION()
	int BranchValueNominal()
	{
		return GetBranchValue();
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		ACoverageMacrosEditorConditionActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin editor-only-root-rejected-for-runtime-actor
 * @summary An #if EDITOR RootComponent still publishes the actor (handled compile plus diagnostic). CSV NegativeDiagnostic is wrong; bCompiled is true. EditorRoot is editor-only.
 * @topic Deferred
 */
UCLASS()
class AComponentVerifyClassEditorOnlyRootActor : AActor
{
	// EDITOR keeps EditorRoot as the DefaultComponent RootComponent.
#if EDITOR
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent EditorRoot;
#endif

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		AComponentVerifyClassEditorOnlyRootActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one unset handle aliases the other.
	UFUNCTION()
	bool AssignAliases()
	{
		AComponentVerifyClassEditorOnlyRootActor First;
		AComponentVerifyClassEditorOnlyRootActor Second;
		First = Second;
		return First is Second;
	}

	// Observe that EditorRoot is present in the editor build.
	UFUNCTION()
	bool EditorRootPresent()
	{
		return EditorRoot != nullptr;
	}
}
/** @end */

/**
 * @begin event-blueprint-event-metadata-and-execution
 * @summary BlueprintEvent wrappers execute the script implementation. RunEvents is ComputeEvent(37, "Event") plus CallableEvent(2), which is 48. LastInput becomes 37 and LastLabel becomes "Event".
 * @topic Deferred
 */
UCLASS()
class UCoverageBlueprintEventObject : UObject
{
	UPROPERTY()
	int LastInput = 0;

	UPROPERTY()
	FString LastLabel;

	// Record the input and return Value plus 5.
	UFUNCTION(BlueprintEvent)
	int ComputeEvent(int Value, const FString&in Label)
	{
		LastInput = Value;
		LastLabel = Label;
		return Value + 5;
	}

	// Return Value times 3.
	UFUNCTION(BlueprintCallable, BlueprintEvent)
	int CallableEvent(int Value)
	{
		return Value * 3;
	}

	// Run ComputeEvent(37, "Event") plus CallableEvent(2).
	UFUNCTION()
	int RunEvents()
	{
		return ComputeEvent(37, "Event") + CallableEvent(2);
	}

	// Observe the nominal RunEvents result.
	UFUNCTION()
	int RunEventsNominal()
	{
		return RunEvents();
	}

	// Observe LastInput after RunEvents.
	UFUNCTION()
	int LastInputAfterRun()
	{
		RunEvents();
		return LastInput;
	}

	// Observe LastLabel after RunEvents.
	UFUNCTION()
	FString LastLabelAfterRun()
	{
		RunEvents();
		return LastLabel;
	}

	// Observe the zero-input boundary of both events.
	UFUNCTION()
	int ZeroBoundary()
	{
		return ComputeEvent(0, "") + CallableEvent(0);
	}

	// Observe that running this instance leaves another instance at the defaults.
	UFUNCTION()
	bool CopyIndependence(UCoverageBlueprintEventObject Second)
	{
		if (Second is null)
		{
			throw("EventBlueprintEventMetadataAndExecution setup: required Second is null");
		}
		RunEvents();
		if (LastInput != 37)
		{
			return false;
		}
		if (Second.LastInput != 0)
		{
			return false;
		}
		return Second.LastLabel.Len() == 0;
	}
}
/** @end */

/**
 * @begin event-declaration-metadata
 * @summary Plain event UPROPERTY declarations compile to multicast delegates. C++ looks up OnPlainEvent, OnAssignableEvent and OnCallableEvent on the generated class.
 * @topic Deferred
 */
// A parameterless multicast event used as a plain UPROPERTY.
event void FCoverageEventPlain();

// A parameterless multicast event used as an assignable UPROPERTY.
event void FCoverageEventAssignable();

// A multicast event that takes an integer payload.
event void FCoverageEventCallable(int Value);

UCLASS()
class ACoverageEventMetadataActor : AActor
{
	UPROPERTY()
	FCoverageEventPlain OnPlainEvent;

	UPROPERTY()
	FCoverageEventAssignable OnAssignableEvent;

	UPROPERTY()
	FCoverageEventCallable OnCallableEvent;

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		ACoverageEventMetadataActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one unset handle aliases the other.
	UFUNCTION()
	bool AssignAliases()
	{
		ACoverageEventMetadataActor First;
		ACoverageEventMetadataActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin float-editor-meta-specifier-round-trip
 * @summary Float Clamp, UI and Units editor metadata round-trip together on one actor. C++ reflects the keys on FProperty. The observers cover the declared defaults, a zero heading write and copy independence.
 * @topic Deferred
 */
UCLASS()
class ACoverageMetaFloatEditorActor : AActor
{
	UPROPERTY(meta = (ClampMin = "-45.5", ClampMax = "45.5"))
	float PitchDegrees = 0.0f;

	UPROPERTY(meta = (UIMin = "0.25", UIMax = "250.75"))
	float SliderValue = 100.0f;

	UPROPERTY(meta = (ClampMin = "0.0", ClampMax = "1000.0", UIMin = "10.0", UIMax = "900.0", Units = "Centimeters"))
	float TravelDistance = 125.0f;

	UPROPERTY(meta = (Units = "Degrees"))
	float HeadingDegrees = 90.0f;

	UPROPERTY(meta = (ClampMin = "-1.25", ClampMax = "1.25", UIMin = "-1.0", UIMax = "1.0", Units = "Degrees"))
	double NormalizedAngle = 0.0;

	// Observe the PitchDegrees default.
	UFUNCTION()
	float PitchDegreesDefault()
	{
		return PitchDegrees;
	}

	// Observe the SliderValue default.
	UFUNCTION()
	float SliderValueDefault()
	{
		return SliderValue;
	}

	// Observe the TravelDistance default.
	UFUNCTION()
	float TravelDistanceDefault()
	{
		return TravelDistance;
	}

	// Observe the HeadingDegrees default.
	UFUNCTION()
	float HeadingDegreesDefault()
	{
		return HeadingDegrees;
	}

	// Observe the NormalizedAngle default.
	UFUNCTION()
	double NormalizedAngleDefault()
	{
		return NormalizedAngle;
	}

	// Observe that writing zero heading and slider is accepted.
	UFUNCTION()
	float ZeroHeadingBoundary()
	{
		HeadingDegrees = 0.0f;
		SliderValue = 0.0f;
		return HeadingDegrees + SliderValue;
	}

	// Observe that writing this instance leaves another instance's default untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageMetaFloatEditorActor Second)
	{
		if (Second is null)
		{
			throw("FloatEditorMetaSpecifierRoundTrip setup: required Second is null");
		}
		TravelDistance = 1.0f;
		Second.TravelDistance = 125.0f;
		if (TravelDistance != 1.0f)
		{
			return false;
		}
		return Second.TravelDistance == 125.0f;
	}
}
/** @end */

/**
 * @begin generated-native-and-stale-metadata-are-classified
 * @summary Generated UASFunction and WorldContext property classification. ComputeValue(0) is 12 from StoredValue. CheckMetadataWorldContext still returns Value when the world context is null.
 * @topic Deferred
 */
UCLASS()
class UASFunctionMetadataClassification : UObject
{
	UPROPERTY()
	int StoredValue = 12;

	// Add StoredValue to the incoming value.
	UFUNCTION()
	int ComputeValue(int Value)
	{
		return Value + StoredValue;
	}

	// Observe that ComputeValue(0) reports the stored default.
	UFUNCTION()
	int ComputeDefaultStored()
	{
		return ComputeValue(0);
	}

	// Observe that ComputeValue(5) reports 17.
	UFUNCTION()
	int ComputeNominal()
	{
		return ComputeValue(5);
	}

	// Observe that a null WorldContext still returns the Value argument.
	UFUNCTION()
	int WorldContextNullBoundary()
	{
		UObject Missing;
		return CheckMetadataWorldContext(Missing, 0);
	}

	// Observe that a live WorldContext still returns the Value argument.
	UFUNCTION()
	int WorldContextNominal()
	{
		return CheckMetadataWorldContext(this, 7);
	}

	// Observe that writing this instance leaves another instance at the stored default.
	UFUNCTION()
	bool CopyIndependence(UASFunctionMetadataClassification Second)
	{
		if (Second is null)
		{
			throw("GeneratedNativeAndStaleMetadataAreClassified setup: required Second is null");
		}
		StoredValue = 1;
		if (ComputeValue(0) != 1)
		{
			return false;
		}
		return Second.ComputeValue(0) == 12;
	}
}

// A global WorldContext function whose metadata classification C++ inspects.
UFUNCTION(BlueprintCallable, meta = (WorldContext = "WorldContextObject"))
int CheckMetadataWorldContext(UObject WorldContextObject, int Value)
{
	return Value;
}
/** @end */

/**
 * @begin inline-edit-condition-toggle-meta
 * @summary InlineEditConditionToggle plus EditCondition metadata. C++ reflects both keys on FProperty. The observers cover the declared defaults and a zero health write with the toggle cleared.
 */
UCLASS()
class ACoverageMetaInlineToggleActor : AActor
{
	UPROPERTY(meta = (InlineEditConditionToggle))
	bool bEnableHealth = true;

	UPROPERTY(meta = (EditCondition = "bEnableHealth"))
	int Health = 100;

	UPROPERTY(meta = (InlineEditConditionToggle))
	bool bEnableSpeed = false;

	UPROPERTY(meta = (EditCondition = "bEnableSpeed"))
	float Speed = 5.0f;

	// Observe the Health default.
	UFUNCTION()
	int HealthDefault()
	{
		return Health;
	}

	// Observe the bEnableHealth default.
	UFUNCTION()
	bool EnableHealthDefault()
	{
		return bEnableHealth;
	}

	// Observe the bEnableSpeed default.
	UFUNCTION()
	bool EnableSpeedDefault()
	{
		return bEnableSpeed;
	}

	// Observe the Speed default.
	UFUNCTION()
	float SpeedDefault()
	{
		return Speed;
	}

	// Observe that clearing the toggle and writing zero health is accepted.
	UFUNCTION()
	int ZeroHealthBoundary()
	{
		bEnableHealth = false;
		Health = 0;
		return Health;
	}
}
/** @end */

/**
 * @begin is-function-implemented-in-script-turns-false-after-discard
 * @summary A generated script function exists before C++ discards the module. ComputeValue returns 7. The observers cover the nominal return, a repeated call and copy independence.
 * @topic Deferred
 */
UCLASS()
class UMetadataDiscardCarrier : UObject
{
	// Return the constant that C++ records before discarding the module.
	UFUNCTION()
	int ComputeValue()
	{
		return 7;
	}

	// Observe that ComputeValue reports 7.
	UFUNCTION()
	int ComputeValueNominal()
	{
		return ComputeValue();
	}

	// Observe that repeating ComputeValue is stable.
	UFUNCTION()
	bool RepeatCall()
	{
		if (ComputeValue() != 7)
		{
			return false;
		}
		return ComputeValue() == 7;
	}

	// Observe that two carriers are distinct and both report 7.
	UFUNCTION()
	bool CopyIndependence(UMetadataDiscardCarrier Second)
	{
		if (Second is null)
		{
			throw("IsFunctionImplementedInScriptTurnsFalseAfterDiscard setup: required Second is null");
		}
		if (ComputeValue() != 7)
		{
			return false;
		}
		if (Second.ComputeValue() != 7)
		{
			return false;
		}
		return !(this is Second);
	}
}
/** @end */

/**
 * @begin macro-expansion-ignores-comments-strings-and-inactive-branches
 * @summary Commented UPROPERTY, string literals and inactive #if COOK_COMMANDLET are not macros. GetLiteralLength is 32 for the declared literal. An empty literal has length 0.
 * @topic Deferred
 */
UCLASS()
class ACoverageMacrosExpansionBoundaryActor : AActor
{
	// UPROPERTY()
	// int CommentOnlyProperty = -1;

	UPROPERTY()
	FString LiteralMacroText = "UFUNCTION() int ShouldNotExist()";

	// COOK_COMMANDLET is inactive here, so CookOnlyProperty is not declared.
#if COOK_COMMANDLET
	UPROPERTY()
	int CookOnlyProperty = -2;
#endif

	// Return the length of the literal that looks like a macro but is only text.
	UFUNCTION()
	int GetLiteralLength() const
	{
		return LiteralMacroText.Len();
	}

	// Observe the declared literal length.
	UFUNCTION()
	int LiteralLength()
	{
		return GetLiteralLength();
	}

	// Observe that an empty literal has length 0.
	UFUNCTION()
	int EmptyLiteralBoundary()
	{
		LiteralMacroText = "";
		return GetLiteralLength();
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		ACoverageMacrosExpansionBoundaryActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin macro-metadata-strings-with-closing-paren
 * @summary Metadata strings may contain a closing parenthesis without truncating the specifier list. GetClosingParenText returns 7. Alpha is 0 and Beta is the next enumerator.
 */
UENUM(meta=(ToolTip="Enum ) ToolTip"))
enum class ECompilerMetadataParenState : uint8
{
	Alpha UMETA(DisplayName="Alpha ) Value", ToolTip="Alpha ) ToolTip"),
	Beta
}

UCLASS(meta=(DisplayName="Do (Test)", ToolTip="Class accepts ) text"))
class UCompilerMetadataParenCarrier : UObject
{
	// Return the constant that proves the ')' metadata string did not truncate the list.
	UFUNCTION(meta=(DisplayName="Run ) Now", ToolTip="Accepts ) in text"))
	int GetClosingParenText()
	{
		return 7;
	}

	// Observe that GetClosingParenText reports 7.
	UFUNCTION()
	int ClosingParenTextNominal()
	{
		return GetClosingParenText();
	}

	// Observe that Alpha is the default enumerator.
	UFUNCTION()
	int AlphaDefault()
	{
		return int(ECompilerMetadataParenState::Alpha);
	}

	// Observe that Beta is the next enumerator.
	UFUNCTION()
	int BetaBoundary()
	{
		return int(ECompilerMetadataParenState::Beta);
	}
}
/** @end */

/**
 * @begin metadata-and-property-types
 * @summary BindWidget object properties plus Construct and Tick overrides. Defaults leave bConstructCalled false and LastTickDelta 0. BindWidget handles are null until the widget tree is built.
 * @topic Deferred
 */
UCLASS()
class UFunctionalScoreWidget : UUserWidget
{
	UPROPERTY(BindWidget)
	UTextBlock ScoreText;

	UPROPERTY(BindWidget)
	UProgressBar HealthBar;

	UPROPERTY(BindWidget)
	UButton RestartButton;

	UPROPERTY()
	bool bConstructCalled = false;

	UPROPERTY()
	float LastTickDelta = 0.0f;

	// WorldStory: Construct flips bConstructCalled.
	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		bConstructCalled = true;
	}

	// WorldStory: Tick stores DeltaTime.
	UFUNCTION(BlueprintOverride)
	void Tick(FGeometry MyGeometry, float DeltaTime)
	{
		LastTickDelta = DeltaTime;
	}

	// Observe the Construct default.
	UFUNCTION()
	bool ConstructDefault()
	{
		return bConstructCalled;
	}

	// Observe the LastTickDelta default.
	UFUNCTION()
	float LastTickDeltaDefault()
	{
		return LastTickDelta;
	}

	// Observe that BindWidget handles default to null.
	UFUNCTION()
	bool BindWidgetDefaultsNull()
	{
		if (ScoreText != nullptr)
		{
			return false;
		}
		if (HealthBar != nullptr)
		{
			return false;
		}
		return RestartButton == nullptr;
	}

	// Observe that Tick with delta 0 writes LastTickDelta 0.
	UFUNCTION()
	float TickZeroBoundary()
	{
		FGeometry Geometry;
		Tick(Geometry, 0.0f);
		return LastTickDelta;
	}

	// Observe that Construct on this instance leaves another instance unconstructed.
	UFUNCTION()
	bool ConstructThenCopyIndependence(UFunctionalScoreWidget Second)
	{
		if (Second is null)
		{
			throw("MetadataAndPropertyTypes setup: required Second is null");
		}
		Construct();
		if (!bConstructCalled)
		{
			return false;
		}
		return !Second.bConstructCalled;
	}
}
/** @end */

/**
 * @begin meta-specifiers-are-reflected-on-f-property
 * @summary A property specifier matrix reflected on FProperty: Category, NotEditable, EditConst, BlueprintReadOnly, EditDefaultsOnly, InlineEditConditionToggle, EditCondition, Clamp, UI range, EditConditionHides and MakeEditWidget.
 */
UCLASS()
class AFunctionalPropertyMetaMatrixActor : AActor
{
	UPROPERTY(Category = "Coverage|Property")
	float CategorizedFloat = 0.0;

	UPROPERTY(NotEditable)
	bool bHiddenToggle = false;

	UPROPERTY(EditConst)
	bool bLockedToggle = false;

	UPROPERTY(BlueprintReadOnly)
	bool bBlueprintReadable = false;

	UPROPERTY(EditDefaultsOnly)
	int DefaultsOnlyValue = 0;

	UPROPERTY(EditAnywhere, meta = (InlineEditConditionToggle))
	bool bEnableHealth = true;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bEnableHealth", ClampMin = "0.0", ClampMax = "100.0", UIMin = "0.0", UIMax = "100.0"))
	float Health = 50.0;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bEnableHealth", EditConditionHides))
	int32 HealthRegenLevel = 1;

	UPROPERTY(EditAnywhere, meta = (MakeEditWidget))
	FVector EditableLocation = FVector::ZeroVector;

	// Observe the Health default.
	UFUNCTION()
	float HealthDefault()
	{
		return Health;
	}

	// Observe the HealthRegenLevel default.
	UFUNCTION()
	int HealthRegenDefault()
	{
		return HealthRegenLevel;
	}

	// Observe the bEnableHealth default.
	UFUNCTION()
	bool EnableHealthDefault()
	{
		return bEnableHealth;
	}

	// Observe the bHiddenToggle default.
	UFUNCTION()
	bool HiddenToggleDefault()
	{
		return bHiddenToggle;
	}

	// Observe that disabling health and writing zero is accepted.
	UFUNCTION()
	float ZeroHealthBoundary()
	{
		bEnableHealth = false;
		Health = 0.0;
		return Health;
	}

	// Observe that EditableLocation defaults to nearly zero.
	UFUNCTION()
	bool ZeroVectorDefault()
	{
		return EditableLocation.IsNearlyZero();
	}
}
/** @end */

/**
 * @begin net-validate-caches-validate-function
 * @summary Server WithValidation caches the companion validate function. Validate(0) is true and Validate(-1) is false.
 * @topic Deferred
 */
UCLASS()
class AASFunctionNetValidateCache : AActor
{
	// Server RPC whose companion validate function is cached.
	UFUNCTION(Server, WithValidation)
	void Server_SetValue(int Value)
	{
	}

	// Companion validate: Value must be non-negative.
	UFUNCTION()
	bool Server_SetValue_Validate(int Value)
	{
		return Value >= 0;
	}

	// Observe that Validate(0) is true.
	UFUNCTION()
	bool ZeroBoundary()
	{
		return Server_SetValue_Validate(0);
	}

	// Observe that Validate(-1) is false.
	UFUNCTION()
	bool NegativeBoundary()
	{
		return Server_SetValue_Validate(-1);
	}

	// Observe that Validate(12) is true.
	UFUNCTION()
	bool PositiveNominal()
	{
		return Server_SetValue_Validate(12);
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		AASFunctionNetValidateCache Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin non-editor-component-cannot-attach-to-editor-only-parent
 * @summary A runtime Billboard attached to an #if EDITOR parent still compiles with a VerifyClass diagnostic. CSV is not a hard fail; bCompiled is true. RootScene remains the runtime root.
 * @topic Deferred
 */
UCLASS()
class AComponentVerifyClassEditorOnlyParentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	// EDITOR keeps EditorParent attached to RootScene.
#if EDITOR
	UPROPERTY(DefaultComponent, Attach = RootScene)
	USceneComponent EditorParent;
#endif

	UPROPERTY(DefaultComponent, Attach = EditorParent)
	UBillboardComponent RuntimeBillboard;

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		AComponentVerifyClassEditorOnlyParentActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}

	// Observe that RootScene is present.
	UFUNCTION()
	bool RootPresent()
	{
		return RootScene != nullptr;
	}

	// Observe that RuntimeBillboard is present.
	UFUNCTION()
	bool RuntimeBillboardPresent()
	{
		return RuntimeBillboard != nullptr;
	}
}
/** @end */

/**
 * @begin property-callback-metadata-round-trip
 * @summary ReplicatedUsing, BlueprintGetter and BlueprintSetter round-trip on TrackedValue. GetTrackedValue after SetTrackedValue(42) is 42. The default is 0.
 * @topic Deferred
 */
UCLASS()
class UPropertyCallbackCarrier : UObject
{
	UPROPERTY(ReplicatedUsing=OnRep_TrackedValue, BlueprintGetter=GetTrackedValue, BlueprintSetter=SetTrackedValue)
	int TrackedValue;

	// The ReplicatedUsing callback; a no-op that still has to exist for the specifier.
	UFUNCTION()
	void OnRep_TrackedValue()
	{
	}

	// The BlueprintPure getter for TrackedValue.
	UFUNCTION(BlueprintPure)
	int GetTrackedValue() const
	{
		return TrackedValue;
	}

	// The BlueprintSetter for TrackedValue.
	UFUNCTION()
	void SetTrackedValue(int Value)
	{
		TrackedValue = Value;
	}

	// Return the Entry oracle of 42.
	UFUNCTION()
	int Entry()
	{
		return 42;
	}

	// Observe the default TrackedValue through the getter.
	UFUNCTION()
	int DefaultTrackedValue()
	{
		return GetTrackedValue();
	}

	// Observe that SetTrackedValue(0) stays 0.
	UFUNCTION()
	int SetZeroBoundary()
	{
		SetTrackedValue(0);
		return GetTrackedValue();
	}

	// Observe that SetTrackedValue(42) then OnRep reports 42.
	UFUNCTION()
	int SetNominal()
	{
		SetTrackedValue(42);
		OnRep_TrackedValue();
		return GetTrackedValue();
	}

	// Observe that writing this instance leaves another instance at the default.
	UFUNCTION()
	bool CopyIndependence(UPropertyCallbackCarrier Second)
	{
		if (Second is null)
		{
			throw("PropertyCallbackMetadataRoundTrip setup: required Second is null");
		}
		SetTrackedValue(42);
		if (GetTrackedValue() != 42)
		{
			return false;
		}
		return Second.GetTrackedValue() == 0;
	}
}
/** @end */

/**
 * @begin property-presentation-meta
 * @summary Category, DisplayName, ToolTip, ShortToolTip and AdvancedDisplay metadata. C++ reflects those keys on FProperty. The observers cover the declared defaults, a zero health write and an empty label.
 */
UCLASS()
class ACoverageMetaPropertyPresentationActor : AActor
{
	UPROPERTY(EditAnywhere, Category = "Coverage|Presentation", AdvancedDisplay, meta = (
		DisplayName = "Detailed Health",
		ToolTip = "Detailed health tooltip",
		ShortToolTip = "Health tip"))
	int DetailedHealth = 100;

	UPROPERTY(EditAnywhere, Category = "Coverage|Presentation", meta = (
		ToolTip = "Display-only ratio tooltip",
		ShortToolTip = "Ratio tip"))
	float DisplayRatio = 0.5f;

	UPROPERTY(Category = "Coverage|Nested|Presentation", meta = (
		DisplayName = "Presentation Label"))
	FString PresentationLabel = "Ready";

	// Observe the DetailedHealth default.
	UFUNCTION()
	int DetailedHealthDefault()
	{
		return DetailedHealth;
	}

	// Observe the DisplayRatio default.
	UFUNCTION()
	float DisplayRatioDefault()
	{
		return DisplayRatio;
	}

	// Observe the PresentationLabel default.
	UFUNCTION()
	FString LabelDefault()
	{
		return PresentationLabel;
	}

	// Observe that writing zero health is accepted.
	UFUNCTION()
	int ZeroHealthBoundary()
	{
		DetailedHealth = 0;
		return DetailedHealth;
	}

	// Observe that an empty presentation label writes back.
	UFUNCTION()
	int EmptyLabelLen()
	{
		PresentationLabel = "";
		return PresentationLabel.Len();
	}
}
/** @end */

/**
 * @begin reflection-macro-combination
 * @summary UENUM, USTRUCT, delegate and UCLASS meta combined. After BeginPlay, RuntimeResult is 42 (20+21+1 Ready). Blocked skips the Ready bonus. Empty Amount and Bonus on Blocked is 0.
 * @topic BeginPlay, Deferred
 */
UENUM(BlueprintType)
enum ECoverageMacroCombinedState
{
	Ready UMETA(DisplayName="Ready State"),
	Blocked UMETA(Hidden)
}

// A combined-macro signal carrying an integer payload.
delegate void FCoverageMacroCombinedSignal(int Value);

USTRUCT(BlueprintType)
struct FCoverageMacroCombinedPayload
{
	UPROPERTY()
	int Amount = 0;
}

UCLASS(BlueprintType, meta=(CoverageCombinedKey="CombinedValue"))
class ACoverageMacrosCombinedActor : AActor
{
	UPROPERTY(meta=(CoveragePropertyKey="CombinedProperty"))
	FCoverageMacroCombinedPayload Payload;

	UPROPERTY()
	ECoverageMacroCombinedState State = ECoverageMacroCombinedState::Ready;

	UPROPERTY()
	FCoverageMacroCombinedSignal Signal;

	UPROPERTY()
	int RuntimeResult = 0;

	// Apply Amount plus Bonus, adding 1 when State is Ready.
	UFUNCTION(BlueprintCallable, meta=(CoverageFunctionKey="CombinedFunction"))
	int ApplyPayload(int Bonus)
	{
		RuntimeResult = Payload.Amount + Bonus;
		if (State == ECoverageMacroCombinedState::Ready)
		{
			RuntimeResult += 1;
		}
		return RuntimeResult;
	}

	// WorldStory: BeginPlay sets Amount 20 and applies bonus 21.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Payload.Amount = 20;
		ApplyPayload(21);
	}

	// Observe RuntimeResult after BeginPlay.
	UFUNCTION()
	int ApplyAfterBeginPlay()
	{
		return RuntimeResult;
	}

	// Observe that Blocked with empty Amount and Bonus yields 0.
	UFUNCTION()
	int EmptyAmountBoundary()
	{
		Payload.Amount = 0;
		State = ECoverageMacroCombinedState::Blocked;
		return ApplyPayload(0);
	}

	// Observe that Blocked skips the Ready bonus.
	UFUNCTION()
	int BlockedSkipsReadyBonus()
	{
		Payload.Amount = 20;
		State = ECoverageMacroCombinedState::Blocked;
		return ApplyPayload(21);
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		ACoverageMacrosCombinedActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin replication-conditions-metadata
 * @summary ReplicationCondition names on Replicated properties. Defaults are 1 through 13 for InitialOnlyValue through SkipReplayValue. COND_Never is omitted because it is rejected by the parser.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingConditionsActor : AActor
{
	default SetReplicates(true);

	UPROPERTY(Replicated, ReplicationCondition=InitialOnly)
	int InitialOnlyValue = 1;

	UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
	int OwnerOnlyValue = 2;

	UPROPERTY(Replicated, ReplicationCondition=SkipOwner)
	int SkipOwnerValue = 3;

	UPROPERTY(Replicated, ReplicationCondition=SimulatedOnly)
	int SimulatedOnlyValue = 4;

	UPROPERTY(Replicated, ReplicationCondition=AutonomousOnly)
	int AutonomousOnlyValue = 5;

	UPROPERTY(Replicated, ReplicationCondition=SimulatedOrPhysics)
	int SimulatedOrPhysicsValue = 6;

	UPROPERTY(Replicated, ReplicationCondition=InitialOrOwner)
	int InitialOrOwnerValue = 7;

	UPROPERTY(Replicated, ReplicationCondition=Custom)
	int CustomValue = 8;

	UPROPERTY(Replicated, ReplicationCondition=ReplayOrOwner)
	int ReplayOrOwnerValue = 9;

	UPROPERTY(Replicated, ReplicationCondition=ReplayOnly)
	int ReplayOnlyValue = 10;

	UPROPERTY(Replicated, ReplicationCondition=SimulatedOnlyNoReplay)
	int SimulatedOnlyNoReplayValue = 11;

	UPROPERTY(Replicated, ReplicationCondition=SimulatedOrPhysicsNoReplay)
	int SimulatedOrPhysicsNoReplayValue = 12;

	UPROPERTY(Replicated, ReplicationCondition=SkipReplay)
	int SkipReplayValue = 13;
	// NOTE: ReplicationCondition=Never is intentionally omitted. COND_Never is an
	// internal sentinel meaning "never replicate" and is rejected by the AngelScript
	// UPROPERTY parser ("Unknown ReplicationCondition Never"); it is contradictory with
	// the Replicated specifier, so it is not part of the AS-facing condition surface.

	// Observe the InitialOnlyValue default.
	UFUNCTION()
	int InitialOnlyDefault()
	{
		return InitialOnlyValue;
	}

	// Observe the SkipReplayValue default.
	UFUNCTION()
	int SkipReplayDefault()
	{
		return SkipReplayValue;
	}

	// Observe the sum of every declared condition default.
	UFUNCTION()
	int SumDefaults()
	{
		return InitialOnlyValue + OwnerOnlyValue + SkipOwnerValue
			+ SimulatedOnlyValue + AutonomousOnlyValue + SimulatedOrPhysicsValue
			+ InitialOrOwnerValue + CustomValue + ReplayOrOwnerValue
			+ ReplayOnlyValue + SimulatedOnlyNoReplayValue
			+ SimulatedOrPhysicsNoReplayValue + SkipReplayValue;
	}

	// Observe that writing zero to CustomValue is accepted.
	UFUNCTION()
	int ZeroCustomBoundary()
	{
		CustomValue = 0;
		return CustomValue;
	}

	// Observe that writing this instance leaves another instance's default untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageNetworkingConditionsActor Second)
	{
		if (Second is null)
		{
			throw("ReplicationConditionsMetadata setup: required Second is null");
		}
		InitialOnlyValue = 0;
		Second.InitialOnlyValue = 1;
		if (InitialOnlyValue != 0)
		{
			return false;
		}
		return Second.InitialOnlyValue == 1;
	}
}
/** @end */

/**
 * @begin replication-metadata-static-surface
 * @summary Static replication surface with ReplicatedUsing and conditions. Defaults are UnconditionalValue 1 through CustomValue 8. OnRep_TrackedValue is a no-op.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingStaticReplicationActor : AActor
{
	default SetReplicates(true);
	default SetReplicateMovement(true);

	UPROPERTY(Replicated)
	int UnconditionalValue = 1;

	UPROPERTY(ReplicatedUsing=OnRep_TrackedValue)
	int TrackedValue = 2;

	UPROPERTY(Replicated, ReplicationCondition=InitialOnly)
	int InitialOnlyValue = 3;

	UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
	int OwnerOnlyValue = 4;

	UPROPERTY(Replicated, ReplicationCondition=SkipOwner)
	int SkipOwnerValue = 5;

	UPROPERTY(Replicated, ReplicationCondition=AutonomousOnly)
	int AutonomousOnlyValue = 6;

	UPROPERTY(Replicated, ReplicationCondition=ReplayOrOwner)
	int ReplayOrOwnerValue = 7;

	UPROPERTY(Replicated, ReplicationCondition=Custom)
	int CustomValue = 8;

	// The ReplicatedUsing callback; a no-op that still has to exist for the specifier.
	UFUNCTION()
	void OnRep_TrackedValue()
	{
	}

	// Observe the UnconditionalValue default.
	UFUNCTION()
	int UnconditionalDefault()
	{
		return UnconditionalValue;
	}

	// Observe the TrackedValue default.
	UFUNCTION()
	int TrackedValueDefault()
	{
		return TrackedValue;
	}

	// Observe the CustomValue default.
	UFUNCTION()
	int CustomValueDefault()
	{
		return CustomValue;
	}

	// Observe that writing zero TrackedValue then calling OnRep is accepted.
	UFUNCTION()
	int ZeroTrackedBoundary()
	{
		TrackedValue = 0;
		OnRep_TrackedValue();
		return TrackedValue;
	}

	// Observe that writing this instance leaves another instance's default untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageNetworkingStaticReplicationActor Second)
	{
		if (Second is null)
		{
			throw("ReplicationMetadataStaticSurface setup: required Second is null");
		}
		TrackedValue = 9;
		Second.TrackedValue = 2;
		if (TrackedValue != 9)
		{
			return false;
		}
		return Second.TrackedValue == 2;
	}
}
/** @end */

/**
 * @begin rpc-metadata-flags
 * @summary Server, Client and NetMulticast plus WithValidation metadata. The companion validate returns true. default SetReplicates(true) is part of the surface.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingRPCActor : AActor
{
	default SetReplicates(true);

	// Reliable Server RPC.
	UFUNCTION(Server)
	void ServerReliableAction()
	{
	}

	// Unreliable Server RPC.
	UFUNCTION(Server, Unreliable)
	void ServerUnreliableAction()
	{
	}

	// Reliable Client RPC.
	UFUNCTION(Client)
	void ClientReliableNotify()
	{
	}

	// Unreliable Client RPC.
	UFUNCTION(Client, Unreliable)
	void ClientUnreliableNotify()
	{
	}

	// Reliable NetMulticast RPC.
	UFUNCTION(NetMulticast)
	void MulticastReliableEvent()
	{
	}

	// Unreliable NetMulticast RPC.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastUnreliableEvent()
	{
	}

	// Server RPC with a companion validate function.
	UFUNCTION(Server, WithValidation)
	void ServerValidatedAction()
	{
	}

	// Companion validate that always succeeds.
	UFUNCTION()
	bool ServerValidatedAction_Validate()
	{
		return true;
	}

	// Observe that the companion validate returns true.
	UFUNCTION()
	bool ValidateTrue()
	{
		return ServerValidatedAction_Validate();
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		ACoverageNetworkingRPCActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin rpc-specifier-flags-are-exclusive-static-metadata
 * @summary Server, Client and NetMulticast specifiers are exclusive flags. Validate(0) is true and Validate(-1) is false.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingRPCSpecifierActor : AActor
{
	default SetReplicates(true);

	// Server RPC with validation whose payload must be non-negative.
	UFUNCTION(Server, WithValidation)
	void ServerValidatedReliable(int Payload)
	{
	}

	// Companion validate: Payload must be non-negative.
	UFUNCTION()
	bool ServerValidatedReliable_Validate(int Payload)
	{
		return Payload >= 0;
	}

	// Unreliable Server RPC.
	UFUNCTION(Server, Unreliable)
	void ServerUnreliableAction()
	{
	}

	// Reliable Client RPC.
	UFUNCTION(Client)
	void ClientReliableAction()
	{
	}

	// Unreliable NetMulticast RPC.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastUnreliableAction()
	{
	}

	// Observe that Validate(0) is true.
	UFUNCTION()
	bool ValidateZero()
	{
		return ServerValidatedReliable_Validate(0);
	}

	// Observe that Validate(-1) is false.
	UFUNCTION()
	bool ValidateNegativeBoundary()
	{
		return ServerValidatedReliable_Validate(-1);
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		ACoverageNetworkingRPCSpecifierActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin rpc-validation-signature-metadata
 * @summary The WithValidation companion shares the RPC parameter list. Validate(0, 0.0, ZeroVector, live Target) is true. Damage < 0, Scale < 0 or a null Target is false.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingRPCValidationSignatureActor : AActor
{
	default SetReplicates(true);

	// Server RPC whose companion validate shares this parameter list.
	UFUNCTION(Server, WithValidation)
	void ServerValidatedPayload(int Damage, float Scale, FVector HitLocation, AActor Target)
	{
	}

	// Companion validate: Damage and Scale must be non-negative and Target must be live.
	UFUNCTION()
	bool ServerValidatedPayload_Validate(int Damage, float Scale, FVector HitLocation, AActor Target)
	{
		if (Damage < 0)
		{
			return false;
		}
		if (Scale < 0.0f)
		{
			return false;
		}
		return Target != nullptr;
	}

	// Observe the nominal validate with a live target.
	UFUNCTION()
	bool ValidateNominal(AActor Target)
	{
		return ServerValidatedPayload_Validate(0, 0.0f, FVector::ZeroVector, Target);
	}

	// Observe that negative damage fails validation.
	UFUNCTION()
	bool NegativeDamageBoundary(AActor Target)
	{
		return ServerValidatedPayload_Validate(-1, 1.0f, FVector::ZeroVector, Target);
	}

	// Observe that negative scale fails validation.
	UFUNCTION()
	bool NegativeScaleBoundary(AActor Target)
	{
		return ServerValidatedPayload_Validate(1, -0.5f, FVector::ZeroVector, Target);
	}

	// Observe that a null target fails validation.
	UFUNCTION()
	bool NullTargetBoundary()
	{
		AActor Missing;
		return ServerValidatedPayload_Validate(1, 1.0f, FVector::ZeroVector, Missing);
	}
}
/** @end */

/**
 * @begin specifier-string-metadata-round-trip
 * @summary Specifier strings keep commas and escaped quotes on the class, property and function. Compute returns 7 independently of Count, which defaults to 0.
 * @topic Deferred
 */
UCLASS(meta=(DisplayName="Alpha, Beta", ToolTip="He said \"Hi\""))
class USpecifierCarrier : UObject
{
	UPROPERTY(meta=(DisplayName="Count, Total", ToolTip="Quoted \"Value\""))
	int Count;

	// Return the constant that proves the specifier strings compiled.
	UFUNCTION(meta=(DisplayName="Call, Verify", ToolTip="Escaped \"quote\""))
	int Compute()
	{
		return 7;
	}

	// Return the Entry oracle of 7.
	UFUNCTION()
	int Entry()
	{
		return 7;
	}

	// Observe that Compute reports 7.
	UFUNCTION()
	int ComputeNominal()
	{
		return Compute();
	}

	// Observe that Count defaults to zero.
	UFUNCTION()
	int CountDefaultZero()
	{
		return Count;
	}

	// Observe that writing this instance leaves another instance's Count untouched.
	UFUNCTION()
	bool CopyIndependence(USpecifierCarrier Second)
	{
		if (Second is null)
		{
			throw("SpecifierStringMetadataRoundTrip setup: required Second is null");
		}
		Count = 3;
		if (Count != 3)
		{
			return false;
		}
		if (Second.Count != 0)
		{
			return false;
		}
		if (Compute() != 7)
		{
			return false;
		}
		return Second.Compute() == 7;
	}
}
/** @end */

/**
 * @begin ue-log-macros
 * @summary Print, PrintWarning and PrintError stand in for UE_LOG. BeginPlay emits the formatted Print line with Count 10, PlayerName Hero, Score 1500.75 and Winner true.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class AUELogTestActor : AActor
{
	// WorldStory: BeginPlay walks Print, PrintWarning, PrintError and formatted values.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("Regular log message");

		PrintWarning("Warning level message");

		PrintError("Error level message");

		int Count = 10;
		Print("Item count: " + Count);

		FString PlayerName = "Hero";
		float Score = 1500.75f;
		bool IsWinner = true;
		Print("Player: " + PlayerName + ", Score: " + Score + ", Winner: " + IsWinner);
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		AUELogTestActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}

	// Observe the formatted count string at the zero boundary.
	UFUNCTION()
	FString FormattedCountBoundary()
	{
		int Count = 0;
		return "Item count: " + Count;
	}
}
/** @end */

/**
 * @begin ui-min-max-meta
 * @summary UIMin and UIMax metadata, including a combined Clamp plus UI range. C++ reflects the meta keys on FProperty. The observers cover the declared defaults, a zero write and copy independence.
 * @topic Deferred
 */
UCLASS()
class ACoverageMetaUIRangeActor : AActor
{
	UPROPERTY(meta = (UIMin = "0", UIMax = "100"))
	int UIRangedInt = 50;

	UPROPERTY(meta = (UIMin = "0.0", UIMax = "1.0"))
	float UIRangedFloat = 0.5f;

	UPROPERTY(meta = (UIMin = "-180.0", UIMax = "180.0"))
	double UIRangedDouble = 0.0;

	UPROPERTY(meta = (ClampMin = "0", ClampMax = "255", UIMin = "0", UIMax = "100"))
	int ComboRangedInt = 50;

	// Observe the UIRangedInt default.
	UFUNCTION()
	int UIRangedIntDefault()
	{
		return UIRangedInt;
	}

	// Observe the UIRangedFloat default.
	UFUNCTION()
	float UIRangedFloatDefault()
	{
		return UIRangedFloat;
	}

	// Observe the UIRangedDouble default.
	UFUNCTION()
	double UIRangedDoubleDefault()
	{
		return UIRangedDouble;
	}

	// Observe the ComboRangedInt default.
	UFUNCTION()
	int ComboRangedIntDefault()
	{
		return ComboRangedInt;
	}

	// Observe that writing zero to the int ranges is accepted.
	UFUNCTION()
	int ZeroBoundary()
	{
		UIRangedInt = 0;
		ComboRangedInt = 0;
		return UIRangedInt + ComboRangedInt;
	}

	// Observe that writing this instance leaves another instance's default untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageMetaUIRangeActor Second)
	{
		if (Second is null)
		{
			throw("UIMinMaxMeta setup: required Second is null");
		}
		UIRangedInt = 1;
		Second.UIRangedInt = 50;
		if (UIRangedInt != 1)
		{
			return false;
		}
		return Second.UIRangedInt == 50;
	}
}
/** @end */

/**
 * @begin units-meta
 * @summary Units metadata on float properties covering degrees, radians, length, time, percent and mass. C++ reflects the Units keys on FProperty. The observers cover the declared defaults and a zero write.
 */
UCLASS()
class ACoverageMetaUnitsActor : AActor
{
	UPROPERTY(meta = (Units = "Degrees"))
	float AngleDegrees = 90.0f;

	UPROPERTY(meta = (Units = "Radians"))
	float AngleRadians = 1.5708f;

	UPROPERTY(meta = (Units = "Centimeters"))
	float DistanceCM = 100.0f;

	UPROPERTY(meta = (Units = "Meters"))
	float DistanceM = 1.0f;

	UPROPERTY(meta = (Units = "Seconds"))
	float TimeSeconds = 5.0f;

	UPROPERTY(meta = (Units = "Milliseconds"))
	float TimeMS = 5000.0f;

	UPROPERTY(meta = (Units = "Percent"))
	float Percentage = 75.0f;

	UPROPERTY(meta = (Units = "kg"))
	float MassKG = 10.0f;

	// Observe the AngleDegrees default.
	UFUNCTION()
	float AngleDegreesDefault()
	{
		return AngleDegrees;
	}

	// Observe the DistanceCM default.
	UFUNCTION()
	float DistanceCMDefault()
	{
		return DistanceCM;
	}

	// Observe the TimeSeconds default.
	UFUNCTION()
	float TimeSecondsDefault()
	{
		return TimeSeconds;
	}

	// Observe the Percentage default.
	UFUNCTION()
	float PercentageDefault()
	{
		return Percentage;
	}

	// Observe the MassKG default.
	UFUNCTION()
	float MassKGDefault()
	{
		return MassKG;
	}

	// Observe that writing zero to selected unit properties is accepted.
	UFUNCTION()
	float ZeroBoundary()
	{
		AngleDegrees = 0.0f;
		DistanceCM = 0.0f;
		MassKG = 0.0f;
		return AngleDegrees + DistanceCM + MassKG;
	}
}
/** @end */

/**
 * @begin valid-root-and-attached-scene-components-publish-metadata
 * @summary RootComponent plus Attach=RootScene default components. RootScene is the root and Billboard attaches to it. Keep RootScene and Billboard names.
 * @topic Deferred
 */
UCLASS()
class AComponentVerifyClassValidActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UBillboardComponent Billboard;

	// Observe that an unset handle is null.
	UFUNCTION()
	int EmptyDefaultIsNull()
	{
		AComponentVerifyClassValidActor Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one unset handle aliases the other.
	UFUNCTION()
	bool AssignAliases()
	{
		AComponentVerifyClassValidActor First;
		AComponentVerifyClassValidActor Second;
		First = Second;
		return First is Second;
	}

	// Observe that RootScene and Billboard are present.
	UFUNCTION()
	bool RootAndBillboardPresent()
	{
		if (RootScene == nullptr)
		{
			return false;
		}
		return Billboard != nullptr;
	}

	// Observe that Billboard attaches to RootScene.
	UFUNCTION()
	bool BillboardAttachedToRoot()
	{
		if (RootScene == nullptr)
		{
			return false;
		}
		if (Billboard == nullptr)
		{
			return false;
		}
		return Billboard.GetAttachParent() == RootScene;
	}
}
/** @end */
