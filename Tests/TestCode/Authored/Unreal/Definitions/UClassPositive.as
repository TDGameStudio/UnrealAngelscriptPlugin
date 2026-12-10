/**
 * @summary Migrated Definitions UClassPositive scenarios (79 cases).
 * @topic Unreal, Definitions, GameTest
 */

/**
 * @begin plain-script-class-const-method-boundary
 * @summary A plain script class with const methods compiles. ConstMethodPlainClassBoundary is the runtime entry C++ invokes, and a null-pointer access is the expected exception when the const path is exercised against an unset.
 * @topic Deferred
 */
class ConstCounter
{
	int Value = 0;

	// Observe the const getter: it returns the current Value.
	int GetValue() const
	{
		return Value;
	}

	// Observe a const method that adds a readonly amount without writing Value.
	int AddReadonly(const int&in Amount) const
	{
		return Value + Amount;
	}

	// Observe the initialized default of Value.
	int DefaultValue()
	{
		return Value;
	}

	// Observe a write of Value to 30.
	int AssignedBoundary()
	{
		Value = 30;
		return Value;
	}

	// Observe that writing this counter leaves another at its default.
	bool CopyIndependence()
	{
		ConstCounter Other;
		Value = 30;
		if (Value != 30)
		{
			return false;
		}
		return Other.Value == 0;
	}
}

namespace UClassTest
{
	// Observe the const-method path C++ invokes: Value 30 plus a const bonus of 4.
	UFUNCTION()
	int ConstMethodPlainClassBoundary()
	{
		ConstCounter Counter;
		Counter.Value = 30;
		const int Bonus = 4;
		return Counter.GetValue() + Counter.AddReadonly(Bonus);
	}
}
/** @end */

/**
 * @begin abstract-class
 * @summary An Abstract Blueprintable base plus a concrete subclass. The base carries CLASS_Abstract; the concrete actor spawns and ApplyShieldDamage(10) leaves Shield=15 and DamageApplied=10.
 */
UCLASS(Abstract, Blueprintable)
class ACoverageClassFeaturesAbstractGameplayBase : AActor
{
	UPROPERTY()
	int BaseHealth = 100;

	UPROPERTY()
	int BaseArmor = 50;

	// Observe the base health getter used by C++ reflection.
	UFUNCTION()
	int GetBaseHealth()
	{
		return BaseHealth;
	}

	// Observe that an unset abstract handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageClassFeaturesAbstractGameplayBase Actor;
		return Actor == nullptr;
	}
}

UCLASS()
class ACoverageClassFeaturesConcreteGameplayActor : ACoverageClassFeaturesAbstractGameplayBase
{
	UPROPERTY()
	int Shield = 25;

	UPROPERTY()
	int DamageApplied = 0;

	// WorldStory: apply damage against Shield and record DamageApplied.
	UFUNCTION()
	void ApplyShieldDamage(int Damage)
	{
		if (Shield > 0)
		{
			Shield -= Damage;
		}
		DamageApplied = Damage;
	}

	// Observe the inherited GetBaseHealth default.
	UFUNCTION()
	int DefaultBaseHealth()
	{
		return GetBaseHealth();
	}

	// Observe ApplyShieldDamage(10): Shield 25 becomes 15.
	UFUNCTION()
	int ApplyShieldDamageNominal()
	{
		Shield = 25;
		DamageApplied = 0;
		ApplyShieldDamage(10);
		return Shield;
	}

	// Observe ApplyShieldDamage(0): Shield stays 25.
	UFUNCTION()
	int ApplyShieldDamageZeroBoundary()
	{
		Shield = 25;
		ApplyShieldDamage(0);
		return Shield;
	}
}
/** @end */

/**
 * @begin abstract-class-specifier-sets-flag
 * @summary UCLASS(Abstract) sets CLASS_Abstract. The generated object is not instantiated; an unset handle is null. Value remains an exposed UPROPERTY.
 * @topic Deferred
 */
UCLASS(Abstract)
class UAbstractTestObj : UObject
{
	UPROPERTY()
	int Value;

	// Observe that an unset abstract handle is null.
	UFUNCTION()
	int DefaultHandleIsNull()
	{
		UAbstractTestObj Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin access-modifiers
 * @summary Private, protected, and public access inside a UCLASS. After BeginPlay, TestResult is 1 on the base and DerivedTestResult is 1 on the derived actor. Keep those UPROPERTY names; C++ VerifyByPath reads them.
 * @topic BeginPlay
 */
UCLASS()
class AAccessModifierBase : AActor
{
	private int PrivateValue = 100;

	protected int ProtectedValue = 200;

	int PublicValue = 300;

	UPROPERTY()
	int TestResult = 0;

	// WorldStory: same-class access writes private, protected, and public members.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		PrivateValue = 111;
		ProtectedValue = 222;
		PublicValue = 333;

		if (PrivateValue == 111)
		{
			if (ProtectedValue == 222)
			{
				if (PublicValue == 333)
				{
					TestResult = 1;
				}
			}
		}
	}

	// Observe that an unset base handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		AAccessModifierBase Actor;
		return Actor == nullptr;
	}

	// Observe TestResult before BeginPlay.
	UFUNCTION()
	int TestResultDefault()
	{
		return TestResult;
	}
}

UCLASS()
class AAccessModifierDerived : AAccessModifierBase
{
	UPROPERTY()
	int DerivedTestResult = 0;

	// WorldStory: derived BeginPlay may write protected and public members.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Super::BeginPlay();

		ProtectedValue = 444;
		PublicValue = 555;

		if (ProtectedValue == 444)
		{
			if (PublicValue == 555)
			{
				DerivedTestResult = 1;
			}
		}
	}

	// Observe DerivedTestResult before BeginPlay.
	UFUNCTION()
	int DerivedTestResultDefault()
	{
		return DerivedTestResult;
	}
}
/** @end */

/**
 * @begin actor-component-initialization
 * @summary A DefaultComponent is available at BeginPlay. BeginPlayCalled and RootComponentAvailableAtBeginPlay become 1; RootComp is owned and registered.
 * @topic BeginPlay
 */
UCLASS()
class AComponentInitActor : AActor
{
	UPROPERTY()
	int BeginPlayCalled = 0;

	UPROPERTY()
	int RootComponentAvailableAtBeginPlay = 0;

	UPROPERTY(DefaultComponent)
	USceneComponent RootComp;

	// WorldStory: BeginPlay records that RootComp is already available.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCalled = 1;
		if (RootComp != nullptr)
		{
			RootComponentAvailableAtBeginPlay = 1;
		}
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		AComponentInitActor Actor;
		return Actor == nullptr;
	}

	// Observe initialization counters before BeginPlay.
	UFUNCTION()
	int CountersDefault()
	{
		return BeginPlayCalled + RootComponentAvailableAtBeginPlay;
	}
}
/** @end */

/**
 * @begin actor-construction-script
 * @summary UserConstructionScript then BeginPlay. ConstructionScriptCalled is >0 on spawn and BeginPlaySawConstruction becomes 1.
 * @topic BeginPlay
 */
UCLASS()
class AConstructionActor : AActor
{
	UPROPERTY()
	int ConstructionScriptCalled = 0;

	UPROPERTY()
	int BeginPlaySawConstruction = 0;

	// WorldStory: UserConstructionScript increments ConstructionScriptCalled.
	UFUNCTION(BlueprintOverride)
	void UserConstructionScript()
	{
		ConstructionScriptCalled++;
	}

	// WorldStory: BeginPlay records that construction already ran.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (ConstructionScriptCalled > 0)
		{
			BeginPlaySawConstruction = 1;
		}
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		AConstructionActor Actor;
		return Actor == nullptr;
	}

	// Observe construction counters before spawn.
	UFUNCTION()
	int CountersDefault()
	{
		return ConstructionScriptCalled + BeginPlaySawConstruction;
	}
}
/** @end */

/**
 * @begin actor-lifecycle
 * @summary Actor BeginPlay/Tick/EndPlay/Destroyed overrides. After spawn+BeginPlay, BeginPlayCalled is 1. Pre-BeginPlay counters stay 0.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ALifecycleActor : AActor
{
	UPROPERTY()
	int BeginPlayCalled = 0;

	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	int EndPlayCalled = 0;

	UPROPERTY()
	int DestroyedCalled = 0;

	UPROPERTY()
	float AccumulatedDeltaTime = 0.0f;

	// WorldStory: BeginPlay records that play started.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCalled = 1;
	}

	// WorldStory: Tick counts frames and accumulates delta time.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount++;
		AccumulatedDeltaTime += DeltaSeconds;
	}

	// WorldStory: EndPlay records that play ended.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		EndPlayCalled = 1;
	}

	// WorldStory: Destroyed records that the actor was destroyed.
	UFUNCTION(BlueprintOverride)
	void Destroyed()
	{
		DestroyedCalled = 1;
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ALifecycleActor Actor;
		return Actor == nullptr;
	}

	// Observe lifecycle counters before BeginPlay.
	UFUNCTION()
	int CountersBeforeBeginPlay()
	{
		return BeginPlayCalled + TickCount + EndPlayCalled + DestroyedCalled;
	}

	// Observe Tick with a zero delta.
	UFUNCTION()
	int TickZeroDeltaBoundary()
	{
		Tick(0.0f);
		return TickCount;
	}
}
/** @end */

/**
 * @begin blueprint-child-compiles
 * @summary A Blueprint child of a script actor preserves BeginPlay. BeginPlayCount defaults to 0 and becomes 1 after the runner's BeginPlay. Keep BeginPlayCount.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestScriptClassBlueprintChildCompiles : AActor
{
	UPROPERTY()
	int BeginPlayCount = 0;

	// WorldStory: BeginPlay increments BeginPlayCount.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCount += 1;
	}

	// Observe BeginPlayCount before play.
	UFUNCTION()
	int BeginPlayCountDefault()
	{
		return BeginPlayCount;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestScriptClassBlueprintChildCompiles Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that writing this actor leaves another at its default.
	UFUNCTION()
	bool CopyIndependence(ATestScriptClassBlueprintChildCompiles Second)
	{
		if (Second is null)
		{
			throw("BlueprintChildCompiles setup: required Second is null");
		}
		BeginPlayCount = 1;
		return Second.BeginPlayCount == 0;
	}
}
/** @end */

/**
 * @begin blueprint-type-class-specifier-sets-meta
 * @summary UCLASS(BlueprintType) publishes BlueprintType meta. Value defaults to 0, writing 0 stays 0, and a second instance stays independent.
 * @topic Deferred
 */
UCLASS(BlueprintType)
class UBlueprintTypeTestObj : UObject
{
	UPROPERTY()
	int Value;

	// Observe the default Value.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe writing Value to 0.
	UFUNCTION()
	int ZeroBoundary()
	{
		Value = 0;
		return Value;
	}

	// Observe that writing this object leaves another at its default.
	UFUNCTION()
	bool CopyIndependence(UBlueprintTypeTestObj Second)
	{
		if (Second is null)
		{
			throw("BlueprintTypeClassSpecifierSetsMeta setup: required Second is null");
		}
		Value = 7;
		if (Value != 7)
		{
			return false;
		}
		return Second.Value == 0;
	}
}
/** @end */

/**
 * @begin body-only-provider-initial
 * @summary Body-only soft-reload initial source. GetValue returns 1; a live Consumer Provider property is null. The reload file replaces the GetValue body with 2.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationSoftProvider : UObject
{
	// Observe GetValue: the initial body returns 1.
	UFUNCTION()
	int GetValue()
	{
		return 1;
	}

	// Observe that a nullptr provider handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UClassGeneratorPropagationSoftProvider Provider = nullptr;
		return Provider == nullptr;
	}

	// Observe GetValue on this provider and a second live provider.
	UFUNCTION()
	int GetValueOnTwo(UClassGeneratorPropagationSoftProvider Second)
	{
		if (Second is null)
		{
			throw("BodyOnlyProviderInitial setup: required Second is null");
		}
		return GetValue() + Second.GetValue();
	}
}

UCLASS()
class UClassGeneratorPropagationSoftConsumer : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationSoftProvider Provider;

	// Observe that a live consumer's Provider is null.
	UFUNCTION()
	bool ProviderDefaultIsNull()
	{
		return Provider == nullptr;
	}
}
/** @end */

/**
 * @begin body-only-provider-reload
 * @summary Body-only soft-reload source. GetValue returns 2; a live Consumer Provider property is still null.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationSoftProvider : UObject
{
	// Observe GetValue: the reloaded body returns 2.
	UFUNCTION()
	int GetValue()
	{
		return 2;
	}

	// Observe that a nullptr provider handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UClassGeneratorPropagationSoftProvider Provider = nullptr;
		return Provider == nullptr;
	}

	// Observe GetValue on this provider and a second live provider.
	UFUNCTION()
	int GetValueOnTwo(UClassGeneratorPropagationSoftProvider Second)
	{
		if (Second is null)
		{
			throw("BodyOnlyProviderReload setup: required Second is null");
		}
		return GetValue() + Second.GetValue();
	}
}

UCLASS()
class UClassGeneratorPropagationSoftConsumer : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationSoftProvider Provider;

	// Observe that a live consumer's Provider is still null.
	UFUNCTION()
	bool ProviderDefaultIsNull()
	{
		return Provider == nullptr;
	}
}
/** @end */

/**
 * @begin can-spawn-in-test-world
 * @summary A spawned script actor observes BeginPlay. BeginPlayObserved becomes 1 after the runner enters the world and defaults to 0 before play. Keep BeginPlayObserved.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestScriptClassCanSpawnInTestWorld : AActor
{
	UPROPERTY()
	int BeginPlayObserved = 0;

	// WorldStory: BeginPlay records that play started.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayObserved = 1;
	}

	// Observe BeginPlayObserved before play.
	UFUNCTION()
	int BeginPlayObservedDefault()
	{
		return BeginPlayObserved;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestScriptClassCanSpawnInTestWorld Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that writing this actor leaves another at its default.
	UFUNCTION()
	bool CopyIndependence(ATestScriptClassCanSpawnInTestWorld Second)
	{
		if (Second is null)
		{
			throw("CanSpawnInTestWorld setup: required Second is null");
		}
		BeginPlayObserved = 1;
		return Second.BeginPlayObserved == 0;
	}
}
/** @end */

/**
 * @begin cdo-has-expected-defaults
 * @summary CDO and spawned-instance defaults: DefaultCounter=21, bDefaultFlag=true, DefaultLabel="CDOStable". Keep those UPROPERTY names.
 * @topic Deferred
 */
UCLASS()
class ATestScriptClassCDOHasExpectedDefaults : AActor
{
	UPROPERTY()
	int DefaultCounter = 21;

	UPROPERTY()
	bool bDefaultFlag = true;

	UPROPERTY()
	FString DefaultLabel = "CDOStable";

	// Observe the CDO defaults on this instance.
	UFUNCTION()
	bool DefaultsNominal()
	{
		if (DefaultCounter != 21)
		{
			return false;
		}
		if (!bDefaultFlag)
		{
			return false;
		}
		return DefaultLabel == "CDOStable";
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestScriptClassCDOHasExpectedDefaults Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that writing this actor leaves another at its CDO defaults.
	UFUNCTION()
	bool CopyIndependence(ATestScriptClassCDOHasExpectedDefaults Second)
	{
		if (Second is null)
		{
			throw("CDOHasExpectedDefaults setup: required Second is null");
		}
		DefaultCounter = 0;
		bDefaultFlag = false;
		DefaultLabel = "";
		if (Second.DefaultCounter != 21)
		{
			return false;
		}
		if (!Second.bDefaultFlag)
		{
			return false;
		}
		return Second.DefaultLabel == "CDOStable";
	}
}
/** @end */

/**
 * @begin class-casting
 * @summary Generated-class Cast<T> upcast, downcast, and invalid cast. After BeginPlay, UpcastSuccess, DowncastSuccess, and InvalidCastFailed are 1. Keep those UPROPERTY names; C++ VerifyByPath reads them.
 * @topic BeginPlay
 */
UCLASS()
class ACastBase : AActor
{
	UPROPERTY()
	int BaseValue = 100;
}

UCLASS()
class ACastDerived : ACastBase
{
	UPROPERTY()
	int DerivedValue = 200;
}

UCLASS()
class ACastTester : AActor
{
	UPROPERTY()
	int UpcastSuccess = 0;

	UPROPERTY()
	int DowncastSuccess = 0;

	UPROPERTY()
	int InvalidCastFailed = 0;

	// WorldStory: BeginPlay upcasts, downcasts, and records an invalid cast as null.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ACastDerived Derived = Cast<ACastDerived>(SpawnActor(ACastDerived::StaticClass()));
		if (Derived != nullptr)
		{
			Derived.DerivedValue = 300;

			ACastBase Base = Derived;
			if (Base != nullptr)
			{
				if (Base.BaseValue == 100)
				{
					UpcastSuccess = 1;
				}
			}

			ACastDerived DownCasted = Cast<ACastDerived>(Base);
			if (DownCasted != nullptr)
			{
				if (DownCasted.DerivedValue == 300)
				{
					DowncastSuccess = 1;
				}
			}

			ACastTester InvalidCast = Cast<ACastTester>(Base);
			if (InvalidCast == nullptr)
			{
				InvalidCastFailed = 1;
			}
		}
	}

	// Observe that an unset tester handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACastTester Actor;
		return Actor == nullptr;
	}

	// Observe cast counters before BeginPlay.
	UFUNCTION()
	int CountersBeforeBeginPlay()
	{
		return UpcastSuccess + DowncastSuccess + InvalidCastFailed;
	}

	// Observe that casting nullptr yields a null derived handle.
	UFUNCTION()
	bool CastNullIsNull()
	{
		ACastDerived DownCasted = Cast<ACastDerived>(nullptr);
		return DownCasted == nullptr;
	}
}
/** @end */

/**
 * @begin compiles-to-u-class
 * @summary A script actor compiles to a generated UClass. Spawned SpawnMarker is 7 and the class is AActor-derived. Keep SpawnMarker for VerifyByPath.
 * @topic Deferred
 */
UCLASS()
class ATestScriptClassCompilesToUClass : AActor
{
	UPROPERTY()
	int SpawnMarker = 7;

	UPROPERTY()
	int EmptyMarker = 0;

	// Observe the SpawnMarker default.
	UFUNCTION()
	int SpawnMarkerDefault()
	{
		return SpawnMarker;
	}

	// Observe the EmptyMarker default.
	UFUNCTION()
	int EmptyMarkerDefault()
	{
		return EmptyMarker;
	}

	// Observe that the generated class is an AActor child.
	UFUNCTION()
	bool IsActorChild()
	{
		return ATestScriptClassCompilesToUClass::StaticClass().IsChildOf(AActor::StaticClass());
	}

	// Observe that writing this actor leaves another at SpawnMarker 7.
	UFUNCTION()
	bool CopyIndependence(ATestScriptClassCompilesToUClass Second)
	{
		if (Second is null)
		{
			throw("CompilesToUClass setup: required Second is null");
		}
		SpawnMarker = 1;
		return Second.SpawnMarker == 7;
	}
}
/** @end */

/**
 * @begin component-declaration
 * @summary DefaultComponent attach tree. After BeginPlay, ComponentCount is 23 (3 created + 10+10 attach). Keep ComponentCount.
 * @topic BeginPlay
 */
UCLASS()
class AComponentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent ChildComponent;

	UPROPERTY(DefaultComponent, Attach=Root)
	UStaticMeshComponent MeshComponent;

	UPROPERTY()
	int ComponentCount = 0;

	// WorldStory: BeginPlay counts created components and successful attaches.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Root != nullptr)
			ComponentCount++;
		if (ChildComponent != nullptr)
			ComponentCount++;
		if (MeshComponent != nullptr)
			ComponentCount++;

		if (ChildComponent != nullptr && ChildComponent.GetAttachParent() == Root)
			ComponentCount += 10;
		if (MeshComponent != nullptr && MeshComponent.GetAttachParent() == Root)
			ComponentCount += 10;
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		AComponentActor Actor;
		return Actor == nullptr;
	}

	// Observe ComponentCount before BeginPlay.
	UFUNCTION()
	int CountBeforeBeginPlay()
	{
		return ComponentCount;
	}
}
/** @end */

/**
 * @begin component-lifecycle
 * @summary Component BeginPlay/Tick/EndPlay on a DefaultComponent. After play, LifecycleComp.BeginPlayCalled is 1; TickCount and AccumulatedDeltaTime record ticks; EndPlayCalled becomes 1 after DestroyComponent.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ULifecycleComponent : UActorComponent
{
	UPROPERTY()
	int BeginPlayCalled = 0;

	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	int EndPlayCalled = 0;

	UPROPERTY()
	float AccumulatedDeltaTime = 0.0f;

	// WorldStory: BeginPlay records that the component entered play.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCalled = 1;
	}

	// WorldStory: Tick counts frames and accumulates delta time.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount++;
		AccumulatedDeltaTime += DeltaSeconds;
	}

	// WorldStory: EndPlay records that the component left play.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		EndPlayCalled = 1;
	}

	// Observe that an unset component handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ULifecycleComponent Comp;
		return Comp == nullptr;
	}

	// Observe lifecycle counters before play.
	UFUNCTION()
	int CountersDefault()
	{
		return BeginPlayCalled + TickCount + EndPlayCalled;
	}

	// Observe Tick with a zero delta.
	UFUNCTION()
	int TickZeroDeltaBoundary()
	{
		Tick(0.0f);
		return TickCount;
	}
}

UCLASS()
class AComponentOwnerActor : AActor
{
	UPROPERTY(DefaultComponent)
	ULifecycleComponent LifecycleComp;

	// Observe that an unset owner handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		AComponentOwnerActor Actor;
		return Actor == nullptr;
	}
}
/** @end */

/**
 * @begin component-specifier-metadata
 * @summary DefaultComponent AttachSocket/ShowOnActor metadata. After BeginPlay, ChildAttachedToRoot is true. Keep ChildAttachedToRoot and ChildAttachSocket.
 * @topic BeginPlay
 */
UCLASS()
class AComponentSpecifierMetadataActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="CoverageSocket", ShowOnActor, EditAnywhere, BlueprintReadOnly)
	USceneComponent Child;

	UPROPERTY()
	bool ChildAttachedToRoot = false;

	UPROPERTY()
	FName ChildAttachSocket;

	// WorldStory: BeginPlay records attach parent and socket.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ChildAttachedToRoot = Child.GetAttachParent() == Root;
		ChildAttachSocket = Child.GetAttachSocketName();
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		AComponentSpecifierMetadataActor Actor;
		return Actor == nullptr;
	}

	// Observe ChildAttachedToRoot before BeginPlay.
	UFUNCTION()
	bool ChildAttachedDefaultFalse()
	{
		return ChildAttachedToRoot == false;
	}
}
/** @end */

/**
 * @begin component-types
 * @summary Mixed DefaultComponent types including a script UActorComponent. After BeginPlay, ComponentTypeCount is 4. Keep ComponentTypeCount.
 * @topic BeginPlay
 */
UCLASS()
class UCoverageComponentTypesLogicComponent : UActorComponent
{
	// Observe that an unset logic-component handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageComponentTypesLogicComponent Comp;
		return Comp == nullptr;
	}
}

UCLASS()
class AComponentTypesActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent SceneRoot;

	UPROPERTY(DefaultComponent, Attach=SceneRoot)
	UStaticMeshComponent StaticMesh;

	UPROPERTY(DefaultComponent, Attach=SceneRoot)
	USceneComponent ChildScene;

	UPROPERTY(DefaultComponent)
	UCoverageComponentTypesLogicComponent ActorComp;

	UPROPERTY()
	int ComponentTypeCount = 0;

	// WorldStory: BeginPlay counts each materialized default component.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (SceneRoot != nullptr)
			ComponentTypeCount++;
		if (StaticMesh != nullptr)
			ComponentTypeCount++;
		if (ChildScene != nullptr)
			ComponentTypeCount++;
		if (ActorComp != nullptr)
			ComponentTypeCount++;
	}

	// Observe that an unset actor handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		AComponentTypesActor Actor;
		return Actor == nullptr;
	}

	// Observe ComponentTypeCount before BeginPlay.
	UFUNCTION()
	int CountBeforeBeginPlay()
	{
		return ComponentTypeCount;
	}
}
/** @end */

/**
 * @begin composition-references
 * @summary UObject, actor, component, and TSubclassOf member references. After BeginPlay, MemberObjectAssigned/ActorReferenceAssigned/ComponentReferenceAssigned/SubclassAssigned are all true. Keep those UPROPERTY names.
 * @topic BeginPlay
 */
UCLASS()
class UCoverageMemberObject : UObject
{
	UPROPERTY()
	int Value = 31;

	// Observe the member-object Value default.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}
}

UCLASS()
class UCoverageMemberComponent : UActorComponent
{
	UPROPERTY()
	int ComponentValue = 41;
}

UCLASS()
class ACoverageCompositionReferenceActor : AActor
{
	UPROPERTY()
	UCoverageMemberObject MemberObject;

	UPROPERTY()
	AActor OtherActor;

	UPROPERTY(DefaultComponent)
	UCoverageMemberComponent MemberComponent;

	UPROPERTY()
	TSubclassOf<AActor> ActorClass;

	UPROPERTY()
	bool MemberObjectAssigned = false;

	UPROPERTY()
	bool ActorReferenceAssigned = false;

	UPROPERTY()
	bool ComponentReferenceAssigned = false;

	UPROPERTY()
	bool SubclassAssigned = false;

	// WorldStory: BeginPlay assigns member object, self actor, subclass, and component flags.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MemberObject = Cast<UCoverageMemberObject>(NewObject(this, UCoverageMemberObject::StaticClass()));
		OtherActor = this;
		ActorClass = ACoverageCompositionReferenceActor::StaticClass();

		MemberObjectAssigned = MemberObject != nullptr && MemberObject.Value == 31;
		ActorReferenceAssigned = OtherActor == this;
		ComponentReferenceAssigned = MemberComponent != nullptr && MemberComponent.ComponentValue == 41;
		SubclassAssigned = ActorClass.Get() == ACoverageCompositionReferenceActor::StaticClass();
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageCompositionReferenceActor Actor;
		return Actor == nullptr;
	}

	// Observe the Assigned flags before BeginPlay.
	UFUNCTION()
	bool FlagsDefaultFalse()
	{
		if (MemberObjectAssigned)
		{
			return false;
		}
		if (ActorReferenceAssigned)
		{
			return false;
		}
		if (ComponentReferenceAssigned)
		{
			return false;
		}
		return SubclassAssigned == false;
	}
}
/** @end */

/**
 * @begin container-subtype-initial
 * @summary TArray inner-type dependency initial source. Item.Value defaults to 1; live Container.Items is empty.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationItem : UObject
{
	UPROPERTY()
	int Value = 1;

	// Observe the Item.Value default.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe writing Value to 0.
	UFUNCTION()
	int EmptyValueBoundary()
	{
		Value = 0;
		return Value;
	}

	// Observe that writing this item leaves another at 1.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationItem Second)
	{
		if (Second is null)
		{
			throw("ContainerSubtypeInitial setup: required Second is null");
		}
		Value = 9;
		return Second.Value == 1;
	}
}

UCLASS()
class UClassGeneratorPropagationContainer : UObject
{
	UPROPERTY()
	TArray<UClassGeneratorPropagationItem> Items;

	// Observe that live Items is empty.
	UFUNCTION()
	int ItemsEmptyDefault()
	{
		return Items.Num();
	}
}
/** @end */

/**
 * @begin container-subtype-reload
 * @summary TArray inner-type dependency reload source. Item.Value stays 1; AddedValue defaults to 2; live Container.Items is still empty.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationItem : UObject
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;

	// Observe that Value stays 1 after reload.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe the AddedValue default.
	UFUNCTION()
	int AddedValueDefault()
	{
		return AddedValue;
	}

	// Observe that writing AddedValue leaves another at 2.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationItem Second)
	{
		if (Second is null)
		{
			throw("ContainerSubtypeReload setup: required Second is null");
		}
		AddedValue = 0;
		return Second.AddedValue == 2;
	}
}

UCLASS()
class UClassGeneratorPropagationContainer : UObject
{
	UPROPERTY()
	TArray<UClassGeneratorPropagationItem> Items;

	// Observe that live Items is still empty.
	UFUNCTION()
	int ItemsEmptyDefault()
	{
		return Items.Num();
	}
}
/** @end */

/**
 * @begin cyclic-property-initial
 * @summary Cyclic property dependency initial source. Live CycleA.Other and CycleB.Other default to null.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationCycleA : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationCycleB Other;

	// Observe that Other defaults to null.
	UFUNCTION()
	bool OtherDefaultIsNull()
	{
		return Other == nullptr;
	}

	// Observe that a nullptr CycleA handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UClassGeneratorPropagationCycleA Node = nullptr;
		return Node == nullptr;
	}

	// Observe that assigning a handle aliases the same object.
	UFUNCTION()
	bool AssignAliases()
	{
		UClassGeneratorPropagationCycleA Alias = this;
		return Alias == this;
	}
}

UCLASS()
class UClassGeneratorPropagationCycleB : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationCycleA Other;

	// Observe that Other defaults to null.
	UFUNCTION()
	bool OtherDefaultIsNull()
	{
		return Other == nullptr;
	}
}
/** @end */

/**
 * @begin cyclic-property-reload
 * @summary Cyclic property dependency reload source. AddedValue defaults to 2; Other properties remain null on live nodes.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationCycleA : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationCycleB Other;

	UPROPERTY()
	int AddedValue = 2;

	// Observe the AddedValue default.
	UFUNCTION()
	int AddedValueDefault()
	{
		return AddedValue;
	}

	// Observe writing AddedValue to 0.
	UFUNCTION()
	int AddedValueEmptyBoundary()
	{
		AddedValue = 0;
		return AddedValue;
	}

	// Observe that Other remains null.
	UFUNCTION()
	bool OtherDefaultIsNull()
	{
		return Other == nullptr;
	}

	// Observe that writing this node leaves another at 2.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationCycleA Second)
	{
		if (Second is null)
		{
			throw("CyclicPropertyReload setup: required Second is null");
		}
		AddedValue = 9;
		return Second.AddedValue == 2;
	}
}

UCLASS()
class UClassGeneratorPropagationCycleB : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationCycleA Other;
}
/** @end */

/**
 * @begin default-keyword-containers-and-components
 * @summary default Tags/DefaultNames/Mesh configuration. After BeginPlay, NameCount is 3, HasBaseName and HasDerivedName are true, and MeshVisible is false. Keep those UPROPERTY names.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageClassFeaturesDefaultContainerComponentActor : AActor
{
	UPROPERTY()
	TArray<FName> DefaultNames;

	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UStaticMeshComponent Mesh;

	default Tags.Add(n"Base");
	default Tags.Add(n"Shared");
	default Tags.Add(n"Leaf");
	default DefaultNames.Add(n"Base");
	default DefaultNames.Add(n"Shared");
	default DefaultNames.Add(n"Leaf");
	default Mesh.SetCastShadow(false);
	default Mesh.SetRelativeLocation(FVector(12.0f, 34.0f, 56.0f));
	default Mesh.SetVisibility(false);

	UPROPERTY()
	int NameCount = 0;

	UPROPERTY()
	bool HasBaseName = false;

	UPROPERTY()
	bool HasDerivedName = false;

	UPROPERTY()
	bool MeshCastShadow = true;

	UPROPERTY()
	bool MeshVisible = true;

	UPROPERTY()
	FVector MeshRelativeLocation;

	// WorldStory: BeginPlay snapshots tags and mesh visibility.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		NameCount = Tags.Num();
		HasBaseName = Tags.Contains(n"Base");
		HasDerivedName = Tags.Contains(n"Leaf");
		MeshVisible = Mesh.IsVisible();
		MeshRelativeLocation = Mesh.RelativeLocation;
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageClassFeaturesDefaultContainerComponentActor Actor;
		return Actor == nullptr;
	}

	// Observe NameCount before BeginPlay.
	UFUNCTION()
	int NameCountBeforeBeginPlay()
	{
		return NameCount;
	}

	// Observe MeshVisible before BeginPlay.
	UFUNCTION()
	bool MeshVisibleDefaultTrue()
	{
		return MeshVisible;
	}
}
/** @end */

/**
 * @begin default-keyword-methods
 * @summary default SetReplicates/SetReplicateMovement. A spawned actor reports GetIsReplicated and IsReplicatingMovement true; ReplicatedValue is CPF_Net default 1.
 * @topic Deferred
 */
UCLASS()
class ACoverageClassFeaturesDefaultMethodActor : AActor
{
	UPROPERTY(Replicated)
	int ReplicatedValue = 1;

	default SetReplicates(true);
	default SetReplicateMovement(true);

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageClassFeaturesDefaultMethodActor Actor;
		return Actor == nullptr;
	}

	// Observe the ReplicatedValue default.
	UFUNCTION()
	int ReplicatedValueDefault()
	{
		return ReplicatedValue;
	}

	// Observe writing ReplicatedValue to 0.
	UFUNCTION()
	bool ReplicatedValueZeroBoundary()
	{
		ReplicatedValue = 0;
		return ReplicatedValue == 0;
	}
}
/** @end */

/**
 * @begin default-to-instanced-class-specifier-sets-flag
 * @summary DefaultToInstanced sets CLASS_DefaultToInstanced. The generated UInstancedTestObj exists; Value defaults to 0 and assigned values are copy-independent.
 * @topic Deferred
 */
UCLASS(DefaultToInstanced)
class UInstancedTestObj : UObject
{
	UPROPERTY()
	int Value;

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UInstancedTestObj Obj;
		return Obj == nullptr;
	}

	// Observe the default Value.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe that writing this object leaves another at its default.
	UFUNCTION()
	bool CopyIndependence(UInstancedTestObj Second)
	{
		if (Second is null)
		{
			throw("DefaultToInstancedClassSpecifierSetsFlag setup: required Second is null");
		}
		Value = 9;
		if (Value != 9)
		{
			return false;
		}
		return Second.Value == 0;
	}
}
/** @end */

/**
 * @begin deprecated-class-specifier-sets-flag
 * @summary Deprecated sets CLASS_Deprecated. The generated UDeprecatedTestObj exists; Value defaults to 0 and assigned values are copy-independent.
 * @topic Deferred
 */
UCLASS(Deprecated)
class UDeprecatedTestObj : UObject
{
	UPROPERTY()
	int Value;

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UDeprecatedTestObj Obj;
		return Obj == nullptr;
	}

	// Observe the default Value.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe that writing this object leaves another at its default.
	UFUNCTION()
	bool CopyIndependence(UDeprecatedTestObj Second)
	{
		if (Second is null)
		{
			throw("DeprecatedClassSpecifierSetsFlag setup: required Second is null");
		}
		Value = 9;
		if (Value != 9)
		{
			return false;
		}
		return Second.Value == 0;
	}
}
/** @end */

/**
 * @begin empty-actor-compiles-and-spawns
 * @summary An empty actor compiles, spawns, BeginPlay, and Destroy. C++ counts 0 declared user properties, so this class must not grow a UPROPERTY.
 * @topic Deferred
 */
UCLASS()
class AEmptyScriptActor : AActor
{
	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		AEmptyScriptActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that the generated class is an AActor child.
	UFUNCTION()
	bool IsActorChild()
	{
		return AEmptyScriptActor::StaticClass().IsChildOf(AActor::StaticClass());
	}

	// Observe that two spawned handles remain distinct objects.
	UFUNCTION()
	bool TwoHandlesIndependent(AEmptyScriptActor Second)
	{
		if (Second is null)
		{
			throw("EmptyActorCompilesAndSpawns setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin fixing-rejected-reload-fixed
 * @summary Reload pair fixed full-reload source: the corrected UCLASS publishes Value default 3.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorNameConflictRecovery : UObject
{
	UPROPERTY()
	int Value = 3;

	// Observe the fixed Value default.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UClassGeneratorNameConflictRecovery Object = nullptr;
		return Object == nullptr;
	}

	// Observe that writing this object leaves another at 3.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorNameConflictRecovery Second)
	{
		if (Second is null)
		{
			throw("FixingRejectedReloadFixed setup: required Second is null");
		}
		Value = 0;
		return Second.Value == 3;
	}
}
/** @end */

/**
 * @begin fixing-rejected-reload-initial
 * @summary Reload pair initial source: CompileAnnotatedModuleFromMemory publishes UClassGeneratorNameConflictRecovery with Value default 1.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorNameConflictRecovery : UObject
{
	UPROPERTY()
	int Value = 1;

	// Observe the initial Value default.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UClassGeneratorNameConflictRecovery Object = nullptr;
		return Object == nullptr;
	}

	// Observe that writing this object leaves another at 1.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorNameConflictRecovery Second)
	{
		if (Second is null)
		{
			throw("FixingRejectedReloadInitial setup: required Second is null");
		}
		Value = 0;
		return Second.Value == 1;
	}
}
/** @end */

/**
 * @begin function-only-class-compiles-and-executes
 * @summary A function-only UObject with no user properties. GetValue returns 17; C++ counts 0 declared user properties.
 */
UCLASS()
class UFunctionOnlyScriptClass : UObject
{
	// Observe GetValue: it returns 17.
	UFUNCTION()
	int GetValue()
	{
		return 17;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UFunctionOnlyScriptClass Object = nullptr;
		return Object == nullptr;
	}

	// Observe that repeating GetValue is stable.
	UFUNCTION()
	bool RepeatCall()
	{
		int First = GetValue();
		int Second = GetValue();
		if (First != 17)
		{
			return false;
		}
		return Second == 17;
	}
}
/** @end */

/**
 * @begin generated-class-consistency
 * @summary An abstract BlueprintType generated class keeps Score and GetScore. The class is Abstract so NewObject of this type is unavailable; an unset handle is null.
 * @topic Deferred
 */
UCLASS(Abstract, BlueprintType)
class UCompilerConsistencyCarrier : UObject
{
	UPROPERTY()
	int Score;

	// Observe GetScore: it returns Score.
	UFUNCTION()
	int GetScore()
	{
		return Score;
	}

	// Observe that an unset abstract handle is null.
	UFUNCTION()
	int DefaultHandleIsNull()
	{
		UCompilerConsistencyCarrier Unset;
		if (Unset is null)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin hide-categories-class-specifier-sets-meta
 * @summary HideCategories="Rendering" publishes HideCategories metadata. The generated UHideCategoriesTestObj exists; Value defaults to 0 and assigned values are copy-independent.
 * @topic Deferred
 */
UCLASS(HideCategories = "Rendering")
class UHideCategoriesTestObj : UObject
{
	UPROPERTY()
	int Value;

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UHideCategoriesTestObj Obj;
		return Obj == nullptr;
	}

	// Observe the default Value.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe that writing this object leaves another at its default.
	UFUNCTION()
	bool CopyIndependence(UHideCategoriesTestObj Second)
	{
		if (Second is null)
		{
			throw("HideCategoriesClassSpecifierSetsMeta setup: required Second is null");
		}
		Value = 9;
		if (Value != 9)
		{
			return false;
		}
		return Second.Value == 0;
	}
}
/** @end */

/**
 * @begin interface-implementation
 * @summary A native interface implementer. After BeginPlay, InterfaceCastWorked is true, NativeValue is 100, NativeMarker is FromClassFeatures, and AdjustedValue is 12. Keep those UPROPERTY names.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ANativeInterfaceFeatureActor : AActor, UAngelscriptNativeParentInterface
{
	UPROPERTY()
	int NativeValue = 100;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	UPROPERTY()
	int AdjustedValue = 0;

	UPROPERTY()
	bool InterfaceCastWorked = false;

	// Observe GetNativeValue: it returns NativeValue.
	UFUNCTION()
	int GetNativeValue() const
	{
		return NativeValue;
	}

	// Observe SetNativeMarker: it writes NativeMarker.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Observe AdjustNativeValue: it adds Delta into the inout Value.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// WorldStory: BeginPlay casts to the native interface and writes marker/adjusted value.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject Self = this;
		UAngelscriptNativeParentInterface InterfaceRef = Cast<UAngelscriptNativeParentInterface>(Self);
		if (InterfaceRef != nullptr)
		{
			InterfaceCastWorked = true;
			NativeValue = InterfaceRef.GetNativeValue();
			InterfaceRef.SetNativeMarker(n"FromClassFeatures");

			int Value = 5;
			InterfaceRef.AdjustNativeValue(7, Value);
			AdjustedValue = Value;
		}
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ANativeInterfaceFeatureActor Actor;
		return Actor == nullptr;
	}

	// Observe NativeValue before BeginPlay.
	UFUNCTION()
	int NativeValueDefault()
	{
		return NativeValue;
	}

	// Observe InterfaceCastWorked before BeginPlay.
	UFUNCTION()
	bool CastFlagDefaultFalse()
	{
		return InterfaceCastWorked == false;
	}

	// Observe AdjustNativeValue with a zero delta.
	UFUNCTION()
	int AdjustNativeValueZeroDeltaBoundary()
	{
		int Value = 5;
		AdjustNativeValue(0, Value);
		return Value;
	}
}
/** @end */

/**
 * @begin method-signature-initial
 * @summary Method-signature dependency initial source. Echo returns the same Payload handle; Payload.Value defaults to 1.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationPayload : UObject
{
	UPROPERTY()
	int Value = 1;

	// Observe the Payload.Value default.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe that writing this payload leaves another at 1.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationPayload Second)
	{
		if (Second is null)
		{
			throw("MethodSignatureInitial setup: required Second is null");
		}
		Value = 0;
		return Second.Value == 1;
	}
}

UCLASS()
class UClassGeneratorPropagationSignatureUser : UObject
{
	// Observe Echo: it returns the same Payload handle.
	UFUNCTION()
	UClassGeneratorPropagationPayload Echo(UClassGeneratorPropagationPayload Payload)
	{
		return Payload;
	}

	// Observe Echo of a live payload: identity is preserved.
	UFUNCTION()
	UClassGeneratorPropagationPayload EchoIdentity(UClassGeneratorPropagationPayload Payload)
	{
		return Echo(Payload);
	}

	// Observe Echo(nullptr).
	UFUNCTION()
	UClassGeneratorPropagationPayload EchoNullDefault()
	{
		return Echo(nullptr);
	}
}
/** @end */

/**
 * @begin method-signature-reload
 * @summary Method-signature dependency reload source. Echo still returns the same Payload handle; AddedValue defaults to 2.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationPayload : UObject
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;

	// Observe the AddedValue default.
	UFUNCTION()
	int AddedValueDefault()
	{
		return AddedValue;
	}

	// Observe that writing AddedValue leaves another at 2.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationPayload Second)
	{
		if (Second is null)
		{
			throw("MethodSignatureReload setup: required Second is null");
		}
		AddedValue = 0;
		return Second.AddedValue == 2;
	}
}

UCLASS()
class UClassGeneratorPropagationSignatureUser : UObject
{
	// Observe Echo: it returns the same Payload handle.
	UFUNCTION()
	UClassGeneratorPropagationPayload Echo(UClassGeneratorPropagationPayload Payload)
	{
		return Payload;
	}

	// Observe Echo of a live payload: identity is preserved after reload.
	UFUNCTION()
	UClassGeneratorPropagationPayload EchoIdentity(UClassGeneratorPropagationPayload Payload)
	{
		return Echo(Payload);
	}

	// Observe Echo(nullptr) after reload.
	UFUNCTION()
	UClassGeneratorPropagationPayload EchoNullDefault()
	{
		return Echo(nullptr);
	}
}
/** @end */

/**
 * @begin multi-hop-property-initial
 * @summary Multi-hop chain initial source. Leaf.Value defaults to 1; Middle.Leaf and Root.Middle are null on live owners.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationLeaf : UObject
{
	UPROPERTY()
	int Value = 1;

	// Observe the Leaf.Value default.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe writing Value to 0.
	UFUNCTION()
	int EmptyValueBoundary()
	{
		Value = 0;
		return Value;
	}

	// Observe that writing this leaf leaves another at 1.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationLeaf Second)
	{
		if (Second is null)
		{
			throw("MultiHopPropertyInitial setup: required Second is null");
		}
		Value = 9;
		return Second.Value == 1;
	}
}

UCLASS()
class UClassGeneratorPropagationMiddle : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationLeaf Leaf;

	// Observe that live Middle.Leaf is null.
	UFUNCTION()
	bool LeafDefaultIsNull()
	{
		return Leaf == nullptr;
	}
}

UCLASS()
class UClassGeneratorPropagationRoot : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationMiddle Middle;
}
/** @end */

/**
 * @begin multi-hop-property-reload
 * @summary Multi-hop chain reload source. Leaf.Value stays 1; AddedValue defaults to 2; Middle.Leaf and Root.Middle still null on live owners.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationLeaf : UObject
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;

	// Observe that Value stays 1 after reload.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe the AddedValue default.
	UFUNCTION()
	int AddedValueDefault()
	{
		return AddedValue;
	}

	// Observe writing AddedValue to 0.
	UFUNCTION()
	int AddedValueEmptyBoundary()
	{
		AddedValue = 0;
		return AddedValue;
	}

	// Observe that writing this leaf leaves another at 2.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationLeaf Second)
	{
		if (Second is null)
		{
			throw("MultiHopPropertyReload setup: required Second is null");
		}
		AddedValue = 9;
		return Second.AddedValue == 2;
	}
}

UCLASS()
class UClassGeneratorPropagationMiddle : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationLeaf Leaf;
}

UCLASS()
class UClassGeneratorPropagationRoot : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationMiddle Middle;
}
/** @end */

/**
 * @begin multi-spawn-keeps-state-isolation
 * @summary Two spawned instances keep isolated LocalState. LocalState defaults to 3; after First=11, Second stays 3. Keep LocalState.
 * @topic Deferred
 */
UCLASS()
class ATestScriptClassMultiSpawnKeepsStateIsolation : AActor
{
	UPROPERTY()
	int LocalState = 3;

	// Observe the LocalState default.
	UFUNCTION()
	int LocalStateDefault()
	{
		return LocalState;
	}

	// Observe that writing this actor leaves another at 3.
	UFUNCTION()
	int MutatedFirstKeepsSecond(ATestScriptClassMultiSpawnKeepsStateIsolation Second)
	{
		if (Second is null)
		{
			throw("MultiSpawnKeepsStateIsolation setup: required Second is null");
		}
		LocalState = 11;
		return Second.LocalState;
	}

	// Observe writing LocalState to 0.
	UFUNCTION()
	int EmptyZeroBoundary()
	{
		LocalState = 0;
		return LocalState;
	}
}
/** @end */

/**
 * @begin namespaced-u-class-publishes-reflection-artifacts
 * @summary A namespaced UObject publishes StoredValue and GetStoredValue. StoredValue CDO default is 29. Keep StoredValue.
 * @topic Deferred
 */
namespace ScriptClassNamespace
{
	UCLASS()
	class UNamespacedScriptClass : UObject
	{
		UPROPERTY()
		int StoredValue = 29;

		// Observe GetStoredValue: it returns StoredValue.
		UFUNCTION()
		int GetStoredValue()
		{
			return StoredValue;
		}

		// Observe the CDO StoredValue default through the getter and the field.
		UFUNCTION()
		bool StoredDefault()
		{
			if (GetStoredValue() != 29)
			{
				return false;
			}
			return StoredValue == 29;
		}

		// Observe that a nullptr handle is null.
		UFUNCTION()
		bool NullDefault()
		{
			UNamespacedScriptClass Object = nullptr;
			return Object == nullptr;
		}

		// Observe that writing this object leaves another at 29.
		UFUNCTION()
		bool CopyIndependence(UNamespacedScriptClass Second)
		{
			if (Second is null)
			{
				throw("NamespacedUClassPublishesReflectionArtifacts setup: required Second is null");
			}
			StoredValue = 0;
			if (Second.StoredValue != 29)
			{
				return false;
			}
			return Second.GetStoredValue() == 29;
		}
	}
}
/** @end */

/**
 * @begin non-u-class-type-cannot-spawn
 * @summary A UObject script class compiles but is not actor-derived. NewObject succeeds and world SpawnActor returns null. Keep Value.
 * @topic Deferred
 */
UCLASS()
class UTestScriptClassNonUClassTypeCannotSpawn : UObject
{
	UPROPERTY()
	int Value = 5;

	// Observe the Value default.
	UFUNCTION()
	bool ValueDefault()
	{
		return Value == 5;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UTestScriptClassNonUClassTypeCannotSpawn Object = nullptr;
		return Object == nullptr;
	}

	// Observe that writing this object leaves another at 5.
	UFUNCTION()
	bool CopyIndependence(UTestScriptClassNonUClassTypeCannotSpawn Second)
	{
		if (Second is null)
		{
			throw("NonUClassTypeCannotSpawn setup: required Second is null");
		}
		Value = 0;
		return Second.Value == 5;
	}
}
/** @end */

/**
 * @begin pawn-lifecycle
 * @summary Pawn BeginPlay plus supported UFUNCTION lifecycle. BeginPlayCalled is 1; SetupPlayerInputComponent/PossessedBy reflection write 1; UnPossessed BlueprintOverride writes UnPossessedCalled=1. Keep those UPROPERTY names.
 */
UCLASS()
class ALifecyclePawn : APawn
{
	UPROPERTY()
	int SetupInputCalled = 0;

	UPROPERTY()
	int PossessedByCalled = 0;

	UPROPERTY()
	int UnPossessedCalled = 0;

	UPROPERTY()
	int UnPossessedOldControllerReceived = 0;

	UPROPERTY()
	int BeginPlayCalled = 0;

	// WorldStory: BeginPlay records that the pawn entered play.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCalled = 1;
	}

	// Observe SetupPlayerInputComponent: it records that input was set up.
	UFUNCTION()
	void SetupPlayerInputComponent(UInputComponent PlayerInputComponent)
	{
		SetupInputCalled = 1;
	}

	// Observe PossessedBy: it records that a controller possessed the pawn.
	UFUNCTION()
	void PossessedBy(AController NewController)
	{
		PossessedByCalled = 1;
	}

	// WorldStory: UnPossessed records the old controller when present.
	UFUNCTION(BlueprintOverride)
	void UnPossessed(AController OldController)
	{
		UnPossessedCalled = 1;
		if (OldController != nullptr)
		{
			UnPossessedOldControllerReceived = 1;
		}
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ALifecyclePawn Pawn;
		return Pawn == nullptr;
	}

	// Observe lifecycle counters before play.
	UFUNCTION()
	int CountersDefault()
	{
		return BeginPlayCalled + SetupInputCalled + PossessedByCalled
			+ UnPossessedCalled + UnPossessedOldControllerReceived;
	}

	// Observe PossessedBy with a null controller.
	UFUNCTION()
	int PossessedByNullBoundary()
	{
		PossessedBy(nullptr);
		return PossessedByCalled;
	}
}
/** @end */

/**
 * @begin recompile-class-switch-initial
 * @summary Recompile pair BEFORE class switch. GenerationValue defaults to 1. Keep GenerationValue; the after file replaces the default with 2.
 * @topic Deferred
 */
UCLASS()
class ATestScriptClassRecompileDoesNotCrashClassSwitch : AActor
{
	UPROPERTY()
	int GenerationValue = 1;

	// Observe the initial GenerationValue default.
	UFUNCTION()
	bool GenerationValueDefault()
	{
		return GenerationValue == 1;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestScriptClassRecompileDoesNotCrashClassSwitch Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that writing this actor leaves another at 1.
	UFUNCTION()
	bool CopyIndependence(ATestScriptClassRecompileDoesNotCrashClassSwitch Second)
	{
		if (Second is null)
		{
			throw("RecompileClassSwitchInitial setup: required Second is null");
		}
		GenerationValue = 99;
		return Second.GenerationValue == 1;
	}
}
/** @end */

/**
 * @begin recompile-class-switch-reloaded
 * @summary Recompile pair AFTER class switch. GenerationValue is 2 and AddedAfterRecompile is 17. Keep those UPROPERTY names.
 * @topic Deferred
 */
UCLASS()
class ATestScriptClassRecompileDoesNotCrashClassSwitch : AActor
{
	UPROPERTY()
	int GenerationValue = 2;

	UPROPERTY()
	int AddedAfterRecompile = 17;

	// Observe the recompiled defaults.
	UFUNCTION()
	bool RecompiledDefaults()
	{
		if (GenerationValue != 2)
		{
			return false;
		}
		return AddedAfterRecompile == 17;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestScriptClassRecompileDoesNotCrashClassSwitch Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that writing this actor leaves another at 2 and 17.
	UFUNCTION()
	bool CopyIndependence(ATestScriptClassRecompileDoesNotCrashClassSwitch Second)
	{
		if (Second is null)
		{
			throw("RecompileClassSwitchReloaded setup: required Second is null");
		}
		GenerationValue = 0;
		AddedAfterRecompile = 0;
		if (Second.GenerationValue != 2)
		{
			return false;
		}
		return Second.AddedAfterRecompile == 17;
	}
}
/** @end */

/**
 * @begin rename-replaces-new-class
 * @summary Rename pair AFTER replacement. ATestScriptClassRenameNew Version=2 on the renamed CDO. Keep Version.
 * @topic Deferred
 */
UCLASS()
class ATestScriptClassRenameNew : AActor
{
	UPROPERTY()
	int Version = 2;

	// Observe the new-class Version default.
	UFUNCTION()
	bool VersionDefault()
	{
		return Version == 2;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestScriptClassRenameNew Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that writing this actor leaves another at 2.
	UFUNCTION()
	bool CopyIndependence(ATestScriptClassRenameNew Second)
	{
		if (Second is null)
		{
			throw("RenameReplacesNewClass setup: required Second is null");
		}
		Version = 0;
		return Second.Version == 2;
	}
}
/** @end */

/**
 * @begin rename-replaces-old-class
 * @summary Rename pair BEFORE replacement. ATestScriptClassRenameOld Version=1 is the retained-then-replaced class. Keep Version.
 * @topic Deferred
 */
UCLASS()
class ATestScriptClassRenameOld : AActor
{
	UPROPERTY()
	int Version = 1;

	// Observe the old-class Version default.
	UFUNCTION()
	bool VersionDefault()
	{
		return Version == 1;
	}

	// Observe that a nullptr handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestScriptClassRenameOld Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that writing this actor leaves another at 1.
	UFUNCTION()
	bool CopyIndependence(ATestScriptClassRenameOld Second)
	{
		if (Second is null)
		{
			throw("RenameReplacesOldClass setup: required Second is null");
		}
		Version = 0;
		return Second.Version == 1;
	}
}
/** @end */

/**
 * @begin single-hop-property-initial
 * @summary Single-hop full-reload initial source. Provider.Value defaults to 1; Consumer.Provider is null on a live consumer.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationProvider : UObject
{
	UPROPERTY()
	int Value = 1;

	// Observe the Provider.Value default.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe writing Value to 0.
	UFUNCTION()
	int EmptyValueBoundary()
	{
		Value = 0;
		return Value;
	}

	// Observe that writing this provider leaves another at 1.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationProvider Second)
	{
		if (Second is null)
		{
			throw("SingleHopPropertyInitial setup: required Second is null");
		}
		Value = 9;
		return Second.Value == 1;
	}
}

UCLASS()
class UClassGeneratorPropagationConsumer : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationProvider Provider;

	// Observe that a live consumer's Provider is null.
	UFUNCTION()
	bool ProviderDefaultIsNull()
	{
		return Provider == nullptr;
	}
}
/** @end */

/**
 * @begin single-hop-property-reload
 * @summary Single-hop full-reload source. Provider.Value stays 1; AddedValue defaults to 2; Consumer.Provider is still null on a live consumer.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationProvider : UObject
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;

	// Observe that Value stays 1 after reload.
	UFUNCTION()
	int ValueDefault()
	{
		return Value;
	}

	// Observe the AddedValue default.
	UFUNCTION()
	int AddedValueDefault()
	{
		return AddedValue;
	}

	// Observe writing AddedValue to 0.
	UFUNCTION()
	int AddedValueEmptyBoundary()
	{
		AddedValue = 0;
		return AddedValue;
	}

	// Observe that writing this provider leaves another at 2.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationProvider Second)
	{
		if (Second is null)
		{
			throw("SingleHopPropertyReload setup: required Second is null");
		}
		AddedValue = 9;
		return Second.AddedValue == 2;
	}
}

UCLASS()
class UClassGeneratorPropagationConsumer : UObject
{
	UPROPERTY()
	UClassGeneratorPropagationProvider Provider;
}
/** @end */

/**
 * @begin subsystem-lifecycle-reflection-boundaries
 * @summary Script subsystem Initialize/Deinitialize/OnWorldBeginPlay. C++ looks up BP_Initialize / BP_Deinitialize / BP_OnWorldBeginPlay UFunctions on the generated classes.
 * @topic Deferred
 */
UCLASS()
class UCoverageLifecycleWorldSubsystem : UScriptWorldSubsystem
{
	UPROPERTY()
	int InitializeCount = 0;

	UPROPERTY()
	int DeinitializeCount = 0;

	UPROPERTY()
	int WorldBeginPlayCount = 0;

	// WorldStory: Initialize increments InitializeCount.
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
		InitializeCount++;
	}

	// WorldStory: Deinitialize increments DeinitializeCount.
	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
		DeinitializeCount++;
	}

	// WorldStory: OnWorldBeginPlay increments WorldBeginPlayCount.
	UFUNCTION(BlueprintOverride)
	void OnWorldBeginPlay()
	{
		WorldBeginPlayCount++;
	}

	// Observe that an unset world-subsystem handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageLifecycleWorldSubsystem Sub;
		return Sub == nullptr;
	}

	// Observe subsystem counters at defaults.
	UFUNCTION()
	int CountersDefault()
	{
		return InitializeCount + DeinitializeCount + WorldBeginPlayCount;
	}

	// Observe Initialize writing 1.
	UFUNCTION()
	int InitializeNominal()
	{
		Initialize();
		return InitializeCount;
	}
}

UCLASS()
class UCoverageLifecycleGameInstanceSubsystem : UScriptGameInstanceSubsystem
{
	UPROPERTY()
	int InitializeCount = 0;

	UPROPERTY()
	int DeinitializeCount = 0;

	// WorldStory: Initialize increments InitializeCount.
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
		InitializeCount++;
	}

	// WorldStory: Deinitialize increments DeinitializeCount.
	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
		DeinitializeCount++;
	}

	// Observe Initialize then Deinitialize.
	UFUNCTION()
	int InitializeThenDeinitialize()
	{
		Initialize();
		Deinitialize();
		return InitializeCount + DeinitializeCount;
	}
}
/** @end */

/**
 * @begin super-class-dependency-initial
 * @summary Super-class dependency initial source. ReadValue returns Value (default 1).
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationBase : UObject
{
	UPROPERTY()
	int Value = 1;
}

UCLASS()
class UClassGeneratorPropagationChild : UClassGeneratorPropagationBase
{
	// Observe ReadValue: the initial body returns Value.
	UFUNCTION()
	int ReadValue()
	{
		return Value;
	}

	// Observe the ReadValue default.
	UFUNCTION()
	int ReadValueDefault()
	{
		return ReadValue();
	}

	// Observe ReadValue after writing Value to 0.
	UFUNCTION()
	int EmptyValueBoundary()
	{
		Value = 0;
		return ReadValue();
	}

	// Observe that a nullptr child handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UClassGeneratorPropagationChild Child = nullptr;
		return Child == nullptr;
	}

	// Observe that writing this child leaves another ReadValue at 1.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationChild Second)
	{
		if (Second is null)
		{
			throw("SuperClassDependencyInitial setup: required Second is null");
		}
		Value = 9;
		return Second.ReadValue() == 1;
	}
}
/** @end */

/**
 * @begin super-class-dependency-reload
 * @summary Super-class dependency reload source. ReadValue returns Value + AddedValue (1 + 2 == 3). The child inherits AddedValue from the reloaded base.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorPropagationBase : UObject
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;
}

UCLASS()
class UClassGeneratorPropagationChild : UClassGeneratorPropagationBase
{
	// Observe ReadValue: the reloaded body returns Value + AddedValue.
	UFUNCTION()
	int ReadValue()
	{
		return Value + AddedValue;
	}

	// Observe the ReadValue default after reload.
	UFUNCTION()
	int ReadValueDefault()
	{
		return ReadValue();
	}

	// Observe ReadValue after writing both values to 0.
	UFUNCTION()
	int EmptyValuesBoundary()
	{
		Value = 0;
		AddedValue = 0;
		return ReadValue();
	}

	// Observe the inherited AddedValue default.
	UFUNCTION()
	int AddedValueDefault()
	{
		return AddedValue;
	}

	// Observe that writing this child leaves another ReadValue at 3.
	UFUNCTION()
	bool CopyIndependence(UClassGeneratorPropagationChild Second)
	{
		if (Second is null)
		{
			throw("SuperClassDependencyReload setup: required Second is null");
		}
		Value = 9;
		AddedValue = 9;
		return Second.ReadValue() == 3;
	}
}
/** @end */

/**
 * @begin t-subclass-of-parameter-and-u-class-conversions
 * @topic IsolatedEngine
 * @summary TSubclassOf parameter and UClass conversions. StaticClassToSubclassParameter, TSubclassOfToUClassParameter, NullSubclassParameter, and DefaultObjectMatchesSubclass are the global names C++ InvokeGlobal uses.
 */
UCLASS()
class ACoverageSubclassParamBaseActor : AActor
{
}

UCLASS()
class ACoverageSubclassParamDerivedActor : ACoverageSubclassParamBaseActor
{
	// Observe that an unset base handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageSubclassParamBaseActor Actor;
		return Actor == nullptr;
	}
}

// Observe a TSubclassOf<AActor> parameter: valid child classes return 1.
UFUNCTION()
int AcceptSubclass(TSubclassOf<AActor> ActorClass)
{
	if (!ActorClass.IsValid())
	{
		return 0;
	}
	if (!ActorClass.IsChildOf(AActor::StaticClass()))
	{
		return 0;
	}
	return 1;
}

// Observe converting TSubclassOf to UClass and matching the derived static class.
UFUNCTION()
int AcceptExactDerived(TSubclassOf<ACoverageSubclassParamBaseActor> ActorClass)
{
	UClass Class = ActorClass;
	if (Class == ACoverageSubclassParamDerivedActor::StaticClass())
	{
		return 1;
	}
	return 0;
}

// Observe passing a derived StaticClass into a TSubclassOf<AActor> parameter.
UFUNCTION()
int StaticClassToSubclassParameter()
{
	return AcceptSubclass(ACoverageSubclassParamDerivedActor::StaticClass());
}

// Observe converting a TSubclassOf value into a UClass parameter.
UFUNCTION()
int TSubclassOfToUClassParameter()
{
	TSubclassOf<ACoverageSubclassParamBaseActor> ActorClass = ACoverageSubclassParamDerivedActor::StaticClass();
	return AcceptExactDerived(ActorClass);
}

// Observe an empty TSubclassOf parameter.
UFUNCTION()
int NullSubclassParameter()
{
	TSubclassOf<AActor> ActorClass;
	return AcceptSubclass(ActorClass);
}

// Observe GetDefaultObject on a TSubclassOf of the derived actor.
UFUNCTION()
int DefaultObjectMatchesSubclass()
{
	TSubclassOf<AActor> ActorClass = ACoverageSubclassParamDerivedActor::StaticClass();
	AActor DefaultActor = ActorClass.GetDefaultObject();
	if (DefaultActor == nullptr)
	{
		return 0;
	}
	if (!DefaultActor.IsA(ACoverageSubclassParamDerivedActor::StaticClass()))
	{
		return 0;
	}
	return 1;
}
/** @end */

/**
 * @begin u-class-abstract-actor-spawn-is-rejected
 * @summary An abstract actor compiles but SpawnActor rejects it. AbstractValue defaults to 19 on a concrete spawn; ConcreteValue defaults to 23.
 * @topic Deferred
 */
UCLASS(Abstract)
class ACoverageUClassUnspawnableAbstractActor : AActor
{
	UPROPERTY()
	int AbstractValue = 19;

	// Observe that an unset abstract handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassUnspawnableAbstractActor Actor;
		return Actor == nullptr;
	}
}

UCLASS()
class ACoverageUClassSpawnableConcreteActor : ACoverageUClassUnspawnableAbstractActor
{
	UPROPERTY()
	int ConcreteValue = 0;

	default ConcreteValue = 23;

	// Observe that an unset concrete handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassSpawnableConcreteActor Actor;
		return Actor == nullptr;
	}

	// Observe the inherited AbstractValue default.
	UFUNCTION()
	int AbstractValueDefault()
	{
		return AbstractValue;
	}

	// Observe the ConcreteValue default.
	UFUNCTION()
	int ConcreteValueDefault()
	{
		return ConcreteValue;
	}

	// Observe writing ConcreteValue to 0.
	UFUNCTION()
	int ConcreteValueZeroBoundary()
	{
		ConcreteValue = 0;
		return ConcreteValue;
	}
}
/** @end */

/**
 * @begin u-class-base-type-declarations
 * @summary UObject, AActor, UActorComponent, and USceneComponent UCLASS bases. Each generated class is a child of the matching native base.
 * @topic Deferred
 */
UCLASS()
class UCoverageUClassBaseObject : UObject
{
	// Observe that an unset object handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassBaseObject Obj;
		return Obj == nullptr;
	}
}

UCLASS()
class ACoverageUClassBaseActor : AActor
{
	// Observe that an unset actor handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassBaseActor Actor;
		return Actor == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases()
	{
		ACoverageUClassBaseActor First;
		ACoverageUClassBaseActor Second;
		First = Second;
		return First is Second;
	}
}

UCLASS()
class UCoverageUClassBaseActorComponent : UActorComponent
{
	// Observe that an unset actor-component handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassBaseActorComponent Comp;
		return Comp == nullptr;
	}
}

UCLASS()
class UCoverageUClassBaseSceneComponent : USceneComponent
{
	// Observe that an unset scene-component handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassBaseSceneComponent Comp;
		return Comp == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-behavior-flags
 * @summary Transient/Deprecated/NotPlaceable versus a default-placeable actor. C++ checks CLASS_Transient, CLASS_Deprecated, CLASS_NotPlaceable, and placeable.
 * @topic Deferred
 */
UCLASS(Transient, Deprecated)
class UCoverageUClassTransientDeprecatedObject : UObject
{
	// Observe that an unset transient/deprecated handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassTransientDeprecatedObject Obj;
		return Obj == nullptr;
	}
}

UCLASS(NotPlaceable)
class ACoverageUClassNotPlaceableActor : AActor
{
	// Observe that an unset not-placeable handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassNotPlaceableActor Actor;
		return Actor == nullptr;
	}
}

UCLASS()
class ACoverageUClassDefaultPlaceableActor : AActor
{
	// Observe that an unset placeable handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassDefaultPlaceableActor Actor;
		return Actor == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases()
	{
		ACoverageUClassDefaultPlaceableActor First;
		ACoverageUClassDefaultPlaceableActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin u-class-blueprint-and-abstract-specifiers
 * @summary Blueprintable Abstract versus NotBlueprintable BlueprintType. The abstract class is CLASS_Abstract and IsBlueprintBase; the variable-only class is BlueprintType and not a blueprint base.
 * @topic Deferred
 */
UCLASS(Blueprintable, Abstract)
class ACoverageUClassAbstractBlueprintableActor : AActor
{
	// Observe that an unset abstract handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassAbstractBlueprintableActor Actor;
		return Actor == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases()
	{
		ACoverageUClassAbstractBlueprintableActor First;
		ACoverageUClassAbstractBlueprintableActor Second;
		First = Second;
		return First is Second;
	}
}

UCLASS(NotBlueprintable, BlueprintType)
class UCoverageUClassBlueprintVariableOnlyObject : UObject
{
	// Observe that an unset variable-only handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassBlueprintVariableOnlyObject Obj;
		return Obj == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-common-engine-base-declarations
 * @summary Common engine UCLASS bases from Pawn through LocalPlayerSubsystem. Each generated class is a child of the matching native engine type.
 */
UCLASS()
class ACoverageUClassPawn : APawn
{
	// Observe that an unset pawn handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassPawn Pawn;
		return Pawn == nullptr;
	}
}

UCLASS()
class ACoverageUClassCharacter : ACharacter
{
	// Observe that an unset character handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassCharacter Character;
		return Character == nullptr;
	}
}

UCLASS()
class ACoverageUClassPlayerController : APlayerController
{
}

UCLASS()
class ACoverageUClassGameMode : AGameModeBase
{
}

UCLASS()
class ACoverageUClassGameState : AGameStateBase
{
}

UCLASS()
class ACoverageUClassPlayerState : APlayerState
{
}

UCLASS()
class ACoverageUClassHUD : AHUD
{
}

UCLASS()
class UCoverageUClassUserWidget : UUserWidget
{
	// Observe that an unset widget handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassUserWidget Widget;
		return Widget == nullptr;
	}
}

UCLASS()
class UCoverageUClassWorldSubsystem : UScriptWorldSubsystem
{
	// Observe that an unset world-subsystem handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassWorldSubsystem Sub;
		return Sub == nullptr;
	}
}

UCLASS()
class UCoverageUClassGameInstanceSubsystem : UScriptGameInstanceSubsystem
{
}

UCLASS()
class UCoverageUClassLocalPlayerSubsystem : UScriptLocalPlayerSubsystem
{
	// Observe that an unset local-player-subsystem handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassLocalPlayerSubsystem Sub;
		return Sub == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-common-lifecycle-function-surface
 * @summary AHUD DrawHUD plus UUserWidget lifecycle override surface. ReceiveDrawHUD exposes SizeX/SizeY; OnInitialized/Construct/Destruct/Tick UFunctions exist.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassSurfaceHUD : AHUD
{
	// WorldStory: DrawHUD is the HUD override surface.
	UFUNCTION(BlueprintOverride)
	void DrawHUD(int SizeX, int SizeY)
	{
	}

	// Observe that an unset HUD handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassSurfaceHUD HUD;
		return HUD == nullptr;
	}

	// Observe that an empty DrawHUD(0, 0) completes.
	UFUNCTION()
	int DrawHUDEmptyCompletes()
	{
		DrawHUD(0, 0);
		return 0;
	}
}

UCLASS()
class UCoverageUClassSurfaceWidget : UUserWidget
{
	// WorldStory: OnInitialized is the widget initialize override.
	UFUNCTION(BlueprintOverride)
	void OnInitialized()
	{
	}

	// WorldStory: Construct is the widget construct override.
	UFUNCTION(BlueprintOverride)
	void Construct()
	{
	}

	// WorldStory: Destruct is the widget destruct override.
	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
	}

	// WorldStory: Tick is the widget tick override.
	UFUNCTION(BlueprintOverride)
	void Tick(FGeometry MyGeometry, float InDeltaTime)
	{
	}

	// Observe that an unset widget handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassSurfaceWidget Widget;
		return Widget == nullptr;
	}

	// Observe that empty OnInitialized/Construct/Destruct complete.
	UFUNCTION()
	int OnInitializedEmptyCompletes()
	{
		OnInitialized();
		Construct();
		Destruct();
		return 0;
	}
}
/** @end */

/**
 * @begin u-class-component-derived-type-matrix
 * @summary Derived-component type matrix. StaticMesh is a UStaticMeshComponent and a USceneComponent; CharacterMovement is a UCharacterMovementComponent and not a USceneComponent.
 */
UCLASS()
class UCoverageUClassDerivedStaticMeshComponent : UStaticMeshComponent
{
	// Observe that the derived static mesh is a UStaticMeshComponent child.
	UFUNCTION()
	bool IsChildOfNative()
	{
		return UCoverageUClassDerivedStaticMeshComponent::StaticClass().IsChildOf(UStaticMeshComponent::StaticClass());
	}

	// Observe that the derived static mesh is a USceneComponent child.
	UFUNCTION()
	bool IsSceneComponent()
	{
		return UCoverageUClassDerivedStaticMeshComponent::StaticClass().IsChildOf(USceneComponent::StaticClass());
	}

	// Observe that a nullptr static-mesh handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UCoverageUClassDerivedStaticMeshComponent Component = nullptr;
		return Component == nullptr;
	}
}

UCLASS()
class UCoverageUClassDerivedSkeletalMeshComponent : USkeletalMeshComponent
{
}

UCLASS()
class UCoverageUClassDerivedCapsuleComponent : UCapsuleComponent
{
}

UCLASS()
class UCoverageUClassDerivedBoxComponent : UBoxComponent
{
}

UCLASS()
class UCoverageUClassDerivedSphereComponent : USphereComponent
{
}

UCLASS()
class UCoverageUClassDerivedSpringArmComponent : USpringArmComponent
{
}

UCLASS()
class UCoverageUClassDerivedCameraComponent : UCameraComponent
{
}

UCLASS()
class UCoverageUClassDerivedPointLightComponent : UPointLightComponent
{
}

UCLASS()
class UCoverageUClassDerivedArrowComponent : UArrowComponent
{
}

UCLASS()
class UCoverageUClassDerivedCharacterMovementComponent : UCharacterMovementComponent
{
	// Observe that the derived movement component is a UCharacterMovementComponent child.
	UFUNCTION()
	bool IsChildOfNative()
	{
		return UCoverageUClassDerivedCharacterMovementComponent::StaticClass().IsChildOf(UCharacterMovementComponent::StaticClass());
	}

	// Observe that character movement is not a USceneComponent.
	UFUNCTION()
	bool NotSceneComponentBoundary()
	{
		return !UCoverageUClassDerivedCharacterMovementComponent::StaticClass().IsChildOf(USceneComponent::StaticClass());
	}
}
/** @end */

/**
 * @begin u-class-component-runtime-operation-surface
 * @summary Runtime NewObject/attach/detach/DestroyComponent on script components. After BeginPlay, DefaultSceneFoundByClass/DefaultLogicFoundByClass and the runtime created/attached/detached flags are set. Keep those UPROPERTY.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassRuntimeSceneComponent : USceneComponent
{
	UPROPERTY()
	int Marker = 17;

	// Observe the scene-component Marker default.
	UFUNCTION()
	int MarkerDefault()
	{
		return Marker;
	}
}

UCLASS()
class UCoverageUClassRuntimeLogicComponent : UActorComponent
{
	UPROPERTY()
	int Marker = 23;

	// Observe the logic-component Marker default.
	UFUNCTION()
	int MarkerDefault()
	{
		return Marker;
	}
}

UCLASS()
class ACoverageUClassComponentRuntimeActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCoverageUClassRuntimeSceneComponent DefaultScene;

	UPROPERTY(DefaultComponent)
	UCoverageUClassRuntimeLogicComponent DefaultLogic;

	UPROPERTY()
	UCoverageUClassRuntimeSceneComponent RuntimeScene;

	UPROPERTY()
	UCoverageUClassRuntimeLogicComponent RuntimeLogic;

	UPROPERTY()
	bool DefaultSceneFoundByClass = false;

	UPROPERTY()
	bool DefaultLogicFoundByClass = false;

	UPROPERTY()
	bool RuntimeSceneCreated = false;

	UPROPERTY()
	bool RuntimeLogicCreated = false;

	UPROPERTY()
	bool RuntimeSceneInitiallyDetached = false;

	UPROPERTY()
	bool RuntimeSceneAttached = false;

	UPROPERTY()
	bool RuntimeSceneDetached = false;

	UPROPERTY()
	bool RuntimeSceneRegistered = false;

	UPROPERTY()
	bool RuntimeSceneFoundByClass = false;

	UPROPERTY()
	bool RuntimeSceneIncludedInAllComponents = false;

	UPROPERTY()
	bool RuntimeLogicRegistered = false;

	UPROPERTY()
	bool RuntimeLogicFoundByClass = false;

	UPROPERTY()
	bool RuntimeLogicIncludedInAllComponents = false;

	UPROPERTY()
	bool RuntimeSceneDestroyed = false;

	UPROPERTY()
	bool RuntimeLogicDestroyed = false;

	// WorldStory: BeginPlay finds default components, creates runtime ones, attaches, detaches, and destroys them.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DefaultSceneFoundByClass = Cast<UCoverageUClassRuntimeSceneComponent>(
			GetComponentByClass(UCoverageUClassRuntimeSceneComponent::StaticClass())) == DefaultScene;
		DefaultLogicFoundByClass = Cast<UCoverageUClassRuntimeLogicComponent>(
			GetComponentByClass(UCoverageUClassRuntimeLogicComponent::StaticClass())) == DefaultLogic;

		RuntimeScene = Cast<UCoverageUClassRuntimeSceneComponent>(
			NewObject(this, UCoverageUClassRuntimeSceneComponent::StaticClass(), n"CoverageRuntimeScene", true));
		RuntimeLogic = Cast<UCoverageUClassRuntimeLogicComponent>(
			NewObject(this, UCoverageUClassRuntimeLogicComponent::StaticClass(), n"CoverageRuntimeLogic", true));
		RuntimeSceneCreated = RuntimeScene != nullptr && RuntimeScene.GetOwner() == this && RuntimeScene.GetWorld() == GetWorld();
		RuntimeLogicCreated = RuntimeLogic != nullptr && RuntimeLogic.GetOwner() == this && RuntimeLogic.GetWorld() == GetWorld();
		if (RuntimeScene == nullptr || RuntimeLogic == nullptr)
		{
			return;
		}

		RuntimeSceneInitiallyDetached = !RuntimeScene.IsAttachedTo(Root);
		RuntimeScene.AttachToComponent(Root, n"RuntimeSocket",
			EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
		RuntimeSceneAttached = RuntimeScene.IsAttachedTo(Root) &&
			RuntimeScene.GetAttachSocketName() == n"RuntimeSocket";

		RuntimeScene.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false);
		RuntimeSceneDetached = !RuntimeScene.IsAttachedTo(Root);

		RuntimeScene.AttachToComponent(Root, NAME_None,
			EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
		RuntimeSceneFoundByClass = Cast<UCoverageUClassRuntimeSceneComponent>(
			GetComponentByClass(UCoverageUClassRuntimeSceneComponent::StaticClass())) != nullptr;
		RuntimeLogicFoundByClass = Cast<UCoverageUClassRuntimeLogicComponent>(
			GetComponentByClass(UCoverageUClassRuntimeLogicComponent::StaticClass())) != nullptr;

		RuntimeScene.DestroyComponent();
		RuntimeLogic.DestroyComponent();
		RuntimeSceneDestroyed = RuntimeScene.IsBeingDestroyed();
		RuntimeLogicDestroyed = RuntimeLogic.IsBeingDestroyed();
	}

	// Observe that an unset actor handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassComponentRuntimeActor Actor;
		return Actor == nullptr;
	}

	// Observe runtime flags before BeginPlay.
	UFUNCTION()
	bool FlagsDefaultFalse()
	{
		if (DefaultSceneFoundByClass)
		{
			return false;
		}
		if (RuntimeSceneCreated)
		{
			return false;
		}
		if (RuntimeSceneDestroyed)
		{
			return false;
		}
		return RuntimeLogicDestroyed == false;
	}
}
/** @end */

/**
 * @begin u-class-config-and-inline-creation-specifiers
 * @summary Config/DefaultConfig/DefaultToInstanced/EditInlineNew/HideDropdown. Class config name is Game; ConfigValue defaults to 7; EditorValue defaults to 11.
 */
UCLASS(Config=Game, DefaultConfig, DefaultToInstanced, EditInlineNew, HideDropdown)
class UCoverageUClassConfigInlineObject : UObject
{
	UPROPERTY(Config)
	int ConfigValue = 7;

	// Observe that an unset config-inline handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassConfigInlineObject Obj;
		return Obj == nullptr;
	}

	// Observe the ConfigValue default.
	UFUNCTION()
	int ConfigValueDefault()
	{
		return ConfigValue;
	}

	// Observe writing ConfigValue to 0.
	UFUNCTION()
	int ConfigValueZeroBoundary()
	{
		ConfigValue = 0;
		return ConfigValue;
	}
}

UCLASS(Config=Editor)
class UCoverageUClassEditorConfigObject : UObject
{
	UPROPERTY(Config)
	int EditorValue = 11;

	// Observe the EditorValue default.
	UFUNCTION()
	int EditorValueDefault()
	{
		return EditorValue;
	}
}
/** @end */

/**
 * @begin u-class-display-and-blueprint-meta
 * @summary DisplayName/ShortTooltip/ToolTip/IsBlueprintBase class meta. DisplayName is "Coverage Metadata Actor". Keep the UCLASS meta block C++ reads.
 * @topic Deferred
 */
UCLASS(meta = (
	DisplayName = "Coverage Metadata Actor",
	ShortTooltip = "Short class tooltip",
	ToolTip = "Full class tooltip",
	IsBlueprintBase = "true",
	ChildCanTick,
	IgnoreCategoryKeywordsInSubclasses))
class ACoverageMetaUClassActor : AActor
{
	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageMetaUClassActor Actor;
		return Actor == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases()
	{
		ACoverageMetaUClassActor First;
		ACoverageMetaUClassActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin u-class-display-and-category-metadata
 * @summary ClassGroup/HideCategories/DisplayName/ShowCategories metadata. ClassGroupNames is Coverage; HideCategories is Rendering.
 * @topic Deferred
 */
UCLASS(ClassGroup="Coverage", HideCategories="Rendering", meta=(DisplayName="Coverage Metadata Object", ToolTip="Full class tooltip", ShortTooltip="Short class tooltip", IsBlueprintBase="true", ChildCanTick, IgnoreCategoryKeywordsInSubclasses))
class UCoverageUClassDisplayMetadataObject : UObject
{
	// Observe that an unset display-metadata handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassDisplayMetadataObject Obj;
		return Obj == nullptr;
	}
}

UCLASS(HideCategories="Rendering")
class UCoverageUClassHiddenCategoryBaseObject : UObject
{
	// Observe that an unset hidden-category handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassHiddenCategoryBaseObject Obj;
		return Obj == nullptr;
	}
}

UCLASS(HideCategories="Rendering", meta=(ShowCategories="Rendering", AutoExpandCategories="Coverage", AutoCollapseCategories="Advanced"))
class UCoverageUClassShownCategoryObject : UCoverageUClassHiddenCategoryBaseObject
{
	// Observe that an unset shown-category handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassShownCategoryObject Obj;
		return Obj == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases()
	{
		UCoverageUClassShownCategoryObject First;
		UCoverageUClassShownCategoryObject Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin u-class-game-framework-event-function-surface
 * @summary Character/GameMode/PlayerState/GameState event override surface. K2_OnStartCrouch/OnEndCrouch/UpdateCustomMovement exist; OnRep_CoverageFlag is generated. Keep bCoverageFlag and OnRep_CoverageFlag.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassEventCharacter : ACharacter
{
	// WorldStory: OnStartCrouch is the character crouch-start override.
	UFUNCTION(BlueprintOverride)
	void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
	{
	}

	// WorldStory: OnEndCrouch is the character crouch-end override.
	UFUNCTION(BlueprintOverride)
	void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
	{
	}

	// WorldStory: UpdateCustomMovement is the custom-movement override.
	UFUNCTION(BlueprintOverride)
	void UpdateCustomMovement(float DeltaTime)
	{
	}

	// Observe that an unset character handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassEventCharacter Character;
		return Character == nullptr;
	}

	// Observe empty crouch/movement overrides at zero values.
	UFUNCTION()
	int OnStartCrouchZeroBoundary()
	{
		OnStartCrouch(0.0f, 0.0f);
		OnEndCrouch(0.0f, 0.0f);
		UpdateCustomMovement(0.0f);
		return 0;
	}
}

UCLASS()
class ACoverageUClassEventGameMode : AGameModeBase
{
	// WorldStory: OnPostLogin is the post-login override.
	UFUNCTION(BlueprintOverride)
	void OnPostLogin(APlayerController NewPlayer)
	{
	}

	// WorldStory: OnLogout is the logout override.
	UFUNCTION(BlueprintOverride)
	void OnLogout(AController ExitingController)
	{
	}

	// WorldStory: OnChangeName is the name-change override.
	UFUNCTION(BlueprintOverride)
	void OnChangeName(AController Other, const FString&in NewName, bool bNameChange)
	{
	}

	// WorldStory: OnRestartPlayer is the restart-player override.
	UFUNCTION(BlueprintOverride)
	void OnRestartPlayer(AController NewPlayer)
	{
	}

	// WorldStory: OnSwapPlayerControllers is the swap-controllers override.
	UFUNCTION(BlueprintOverride)
	void OnSwapPlayerControllers(APlayerController OldPC, APlayerController NewPC)
	{
	}

	// Observe that an unset game-mode handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassEventGameMode Mode;
		return Mode == nullptr;
	}
}

UCLASS()
class ACoverageUClassEventPlayerState : APlayerState
{
	// WorldStory: OverrideWith copies from an old player state.
	UFUNCTION(BlueprintOverride)
	void OverrideWith(APlayerState OldPlayerState)
	{
	}

	// WorldStory: CopyProperties copies into a new player state.
	UFUNCTION(BlueprintOverride)
	void CopyProperties(APlayerState NewPlayerState)
	{
	}

	// Observe that an unset player-state handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassEventPlayerState State;
		return State == nullptr;
	}
}

UCLASS()
class ACoverageUClassEventGameState : AGameStateBase
{
	UPROPERTY(ReplicatedUsing=OnRep_CoverageFlag)
	bool bCoverageFlag = false;

	// Observe OnRep_CoverageFlag: the generated rep notify.
	UFUNCTION()
	void OnRep_CoverageFlag()
	{
	}

	// Observe the bCoverageFlag default.
	UFUNCTION()
	bool CoverageFlagDefaultFalse()
	{
		return bCoverageFlag == false;
	}

	// Observe that an empty OnRep_CoverageFlag completes.
	UFUNCTION()
	int OnRepEmptyCompletes()
	{
		OnRep_CoverageFlag();
		return 0;
	}
}
/** @end */

/**
 * @begin u-class-game-framework-reference-surface
 * @summary Game-framework UCLASS methods and object references. Generated classes inherit Character/PlayerState/PlayerController/GameModeBase/GameStateBase. ReadHealth is 44; BuildPlayerLabel("X") is "CoveragePlayer_X".
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassFrameworkCharacter : ACharacter
{
	UPROPERTY()
	int Health = 44;

	// Observe ReadHealth: it returns Health.
	UFUNCTION()
	int ReadHealth()
	{
		return Health;
	}

	// Observe the ReadHealth default.
	UFUNCTION()
	int ReadHealthDefault()
	{
		return ReadHealth();
	}
}

UCLASS()
class ACoverageUClassFrameworkPlayerState : APlayerState
{
	UPROPERTY()
	FString PublicName = "CoveragePlayer";

	// Observe BuildPlayerLabel: it concatenates PublicName, underscore, and Suffix.
	UFUNCTION()
	FString BuildPlayerLabel(const FString&in Suffix)
	{
		return PublicName + "_" + Suffix;
	}

	// Observe BuildPlayerLabel("X").
	UFUNCTION()
	FString BuildLabelNominal()
	{
		return BuildPlayerLabel("X");
	}

	// Observe BuildPlayerLabel("").
	UFUNCTION()
	FString BuildLabelEmptySuffix()
	{
		return BuildPlayerLabel("");
	}
}

UCLASS()
class ACoverageUClassFrameworkController : APlayerController
{
	UPROPERTY()
	ACoverageUClassFrameworkCharacter CharacterRef;

	UPROPERTY()
	APlayerState PlayerStateRef;

	UPROPERTY()
	TSubclassOf<ACharacter> CharacterClass = ACoverageUClassFrameworkCharacter::StaticClass();

	// Observe AssignRefs: it stores character and player-state handles.
	UFUNCTION()
	void AssignRefs(ACoverageUClassFrameworkCharacter InCharacter, APlayerState InPlayerState)
	{
		CharacterRef = InCharacter;
		PlayerStateRef = InPlayerState;
	}

	// Observe that CharacterRef defaults to null.
	UFUNCTION()
	bool CharacterRefDefaultNull()
	{
		return CharacterRef == nullptr;
	}
}

UCLASS()
class ACoverageUClassFrameworkGameMode : AGameModeBase
{
	UPROPERTY()
	TSubclassOf<APawn> PawnClassRef = ACoverageUClassFrameworkCharacter::StaticClass();

	// Observe RoutePlayers: it scores a new player as 10 and a leaving controller as 1.
	UFUNCTION()
	int RoutePlayers(APlayerController NewPlayer, AController LeavingController)
	{
		int Score = 0;
		if (NewPlayer != nullptr)
		{
			Score += 10;
		}
		if (LeavingController != nullptr)
		{
			Score += 1;
		}
		return Score;
	}

	// Observe RoutePlayers(nullptr, nullptr).
	UFUNCTION()
	int RoutePlayersBothNull()
	{
		return RoutePlayers(nullptr, nullptr);
	}
}

UCLASS()
class ACoverageUClassFrameworkGameState : AGameStateBase
{
	UPROPERTY()
	TArray<APlayerState> ScriptPlayerStates;

	// Observe AddScriptPlayerState: it appends a player state.
	UFUNCTION()
	void AddScriptPlayerState(APlayerState State)
	{
		ScriptPlayerStates.Add(State);
	}

	// Observe that ScriptPlayerStates defaults to empty.
	UFUNCTION()
	bool PlayerStatesEmptyDefault()
	{
		return ScriptPlayerStates.Num() == 0;
	}
}
/** @end */

/**
 * @begin u-class-hud-draw-hud-reflection-dispatch-boundary
 * @summary AHUD DrawHUD BlueprintOverride dispatch. After ReceiveDrawHUD(640, 360), DrawHUDCount is 1, DrawHUDMarker is 77, LastDrawHUDSizeX is 640, and LastDrawHUDSizeY is 360. Keep those UPROPERTY names.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassDispatchHUD : AHUD
{
	UPROPERTY()
	int DrawHUDCount = 0;

	UPROPERTY()
	int DrawHUDMarker = 0;

	UPROPERTY()
	int LastDrawHUDSizeX = 0;

	UPROPERTY()
	int LastDrawHUDSizeY = 0;

	// WorldStory: DrawHUD records count, marker, and last sizes.
	UFUNCTION(BlueprintOverride)
	void DrawHUD(int SizeX, int SizeY)
	{
		DrawHUDCount++;
		DrawHUDMarker = 77;
		LastDrawHUDSizeX = SizeX;
		LastDrawHUDSizeY = SizeY;
	}

	// Observe that an unset HUD handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassDispatchHUD HUD;
		return HUD == nullptr;
	}

	// Observe DrawHUD counters at defaults.
	UFUNCTION()
	int CountersDefault()
	{
		return DrawHUDCount + DrawHUDMarker + LastDrawHUDSizeX + LastDrawHUDSizeY;
	}

	// Observe DrawHUD(0, 0) as the zero-size boundary.
	UFUNCTION()
	int ZeroSizeBoundary()
	{
		DrawHUD(0, 0);
		return LastDrawHUDSizeX + LastDrawHUDSizeY;
	}

	// Observe DrawHUD(640, 360) writing DrawHUDMarker 77.
	UFUNCTION()
	int DrawHUDNominal()
	{
		DrawHUD(640, 360);
		return DrawHUDMarker;
	}
}
/** @end */

/**
 * @begin u-class-ignore-category-keywords-in-subclasses
 * @summary IgnoreCategoryKeywordsInSubclasses inheritance cut-off. The base publishes HideCategories/AutoExpand/AutoCollapse; the child does not inherit those keys.
 * @topic Deferred
 */
UCLASS(HideCategories="Rendering", meta=(AutoExpandCategories="Coverage", AutoCollapseCategories="Advanced", IgnoreCategoryKeywordsInSubclasses, HideFunctions="CoverageIgnoredFunction", SparseClassDataTypes="CoverageIgnoredSparseData"))
class UCoverageUClassIgnoredCategoryBaseObject : UObject
{
	// Observe that an unset base handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassIgnoredCategoryBaseObject Obj;
		return Obj == nullptr;
	}
}

UCLASS()
class UCoverageUClassIgnoredCategoryChildObject : UCoverageUClassIgnoredCategoryBaseObject
{
	// Observe that an unset child handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassIgnoredCategoryChildObject Obj;
		return Obj == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases()
	{
		UCoverageUClassIgnoredCategoryChildObject First;
		UCoverageUClassIgnoredCategoryChildObject Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin u-class-non-actor-component-specifier-metadata-boundary
 * @summary DefaultComponent/ShowOnActor on a non-actor UObject owner. The owner is not an AActor; DefaultComponent metadata stays property-local; Logic is the component type.
 */
UCLASS()
class UCoverageUClassNonActorSpecifierComponent : UActorComponent
{
	// Observe that an unset component handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassNonActorSpecifierComponent Comp;
		return Comp == nullptr;
	}
}

UCLASS()
class UCoverageUClassNonActorComponentSpecifierBaseOwner : UObject
{
	UPROPERTY(DefaultComponent, ShowOnActor)
	UCoverageUClassNonActorSpecifierComponent Logic;

	// Observe that an unset owner handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassNonActorComponentSpecifierBaseOwner Owner;
		return Owner == nullptr;
	}

	// Observe that Logic defaults to null on a non-actor owner.
	UFUNCTION()
	bool LogicDefaultIsNull()
	{
		return Logic == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-private-allow-private-access-property-visibility
 * @summary AllowPrivateAccess versus hidden private UPROPERTY visibility. ReadValues returns 37+41+43=121. Keep ReadValues and the three private property names.
 * @topic Deferred
 */
UCLASS()
class UCoverageUClassPrivatePropertyVisibilityObject : UObject
{
	UPROPERTY(BlueprintReadWrite, meta=(AllowPrivateAccess))
	private int AllowedPrivateValue = 37;

	UPROPERTY(BlueprintReadWrite)
	private int HiddenPrivateValue = 41;

	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess))
	private int ReadOnlyPrivateValue = 43;

	// Observe ReadValues: it sums the three private fields.
	UFUNCTION(BlueprintCallable)
	int ReadValues()
	{
		return AllowedPrivateValue + HiddenPrivateValue + ReadOnlyPrivateValue;
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassPrivatePropertyVisibilityObject Obj;
		return Obj == nullptr;
	}

	// Observe the ReadValues default.
	UFUNCTION()
	int ReadValuesDefault()
	{
		return ReadValues();
	}

	// Observe that two instances both report 121.
	UFUNCTION()
	bool CopyIndependence(UCoverageUClassPrivatePropertyVisibilityObject Second)
	{
		if (Second is null)
		{
			throw("UClassPrivateAllowPrivateAccessPropertyVisibility setup: required Second is null");
		}
		if (ReadValues() != 121)
		{
			return false;
		}
		return Second.ReadValues() == 121;
	}
}
/** @end */

/**
 * @begin u-class-script-only-and-display-name-metadata
 * @summary Script-only class plus fallback versus explicit DisplayName. The plain script class still publishes a UClass with a non-empty DisplayName; explicit DisplayName is "Coverage Explicit Display Object".
 */
class FCoverageUClassPlainScriptState
{
	int Value = 5;

	// Observe the script-state Value default.
	int ValueDefault()
	{
		return Value;
	}

	// Observe writing Value to 0.
	int ZeroBoundary()
	{
		Value = 0;
		return Value;
	}

	// Observe that writing this state leaves another at 5.
	bool CopyIndependence()
	{
		FCoverageUClassPlainScriptState Other;
		Value = 9;
		if (Value != 9)
		{
			return false;
		}
		return Other.Value == 5;
	}
}

UCLASS()
class UCoverageUClassDefaultDisplayNameObject : UObject
{
	// Observe that an unset default-display-name handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassDefaultDisplayNameObject Obj;
		return Obj == nullptr;
	}
}

UCLASS(meta=(DisplayName="Coverage Explicit Display Object"))
class UCoverageUClassExplicitDisplayNameObject : UObject
{
	// Observe that an unset explicit-display-name handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassExplicitDisplayNameObject Obj;
		return Obj == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-specifier-cross-product-matrix
 * @summary Full supported-specifier cross product plus inherited combinations. The all-specifiers actor keeps Abstract/Transient/Deprecated/NotPlaceable; ConfigValue defaults to 101; EditorValue defaults to 202.
 */
UCLASS(Blueprintable, BlueprintType, Abstract, Transient, Deprecated, NotPlaceable, Config=Game, DefaultConfig, DefaultToInstanced, EditInlineNew, HideDropdown, ClassGroup="CoverageGroup", HideCategories="Rendering", ComponentWrapperClass, meta=(DisplayName="Coverage All Specifiers", ToolTip="All supported specifiers", ShortTooltip="All specifiers", ConversionRoot, HideFunctions="HiddenA,HiddenB", SparseClassDataTypes="SparseData", AutoExpandCategories="Expanded", AutoCollapseCategories="Collapsed", CollapseCategories, DontCollapseCategories, ChildCanTick))
class ACoverageUClassAllSupportedSpecifiersActor : AActor
{
	UPROPERTY(Config)
	int ConfigValue = 101;

	// Observe that an unset all-specifiers handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassAllSupportedSpecifiersActor Actor;
		return Actor == nullptr;
	}

	// Observe the ConfigValue default.
	UFUNCTION()
	int ConfigValueDefault()
	{
		return ConfigValue;
	}

	// Observe writing ConfigValue to 0.
	UFUNCTION()
	int ConfigValueZeroBoundary()
	{
		ConfigValue = 0;
		return ConfigValue;
	}
}

UCLASS(NotBlueprintable, BlueprintType, Config=Editor, DefaultToInstanced)
class UCoverageUClassVariableOnlyConfigObject : UObject
{
	UPROPERTY(Config)
	int EditorValue = 202;

	// Observe the EditorValue default.
	UFUNCTION()
	int EditorValueDefault()
	{
		return EditorValue;
	}
}

UCLASS(Transient, Deprecated, DefaultToInstanced, EditInlineNew, Config=Game, DefaultConfig)
class UCoverageUClassCombinationBaseObject : UObject
{
}

UCLASS(Blueprintable)
class UCoverageUClassCombinationChildObject : UCoverageUClassCombinationBaseObject
{
	// Observe that an unset combination-child handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassCombinationChildObject Obj;
		return Obj == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-specifier-duplicate-ordering-matrix
 * @summary Duplicate Config/metadata last-wins ordering. Config=Game then Config=Editor yields ClassConfigName=Editor; the reverse yields Game. EditorConfigValue defaults to 31; GameConfigValue defaults to 37.
 */
UCLASS(Config=Game, Config=Editor, DefaultConfig)
class UCoverageUClassConfigLastWinsEditorObject : UObject
{
	UPROPERTY(Config)
	int EditorConfigValue = 31;

	// Observe that an unset last-wins-editor handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassConfigLastWinsEditorObject Obj;
		return Obj == nullptr;
	}

	// Observe the EditorConfigValue default.
	UFUNCTION()
	int ValueDefault()
	{
		return EditorConfigValue;
	}

	// Observe writing EditorConfigValue to 0.
	UFUNCTION()
	int ValueZeroBoundary()
	{
		EditorConfigValue = 0;
		return EditorConfigValue;
	}
}

UCLASS(Config=Editor, Config=Game, DefaultConfig)
class UCoverageUClassConfigLastWinsGameObject : UObject
{
	UPROPERTY(Config)
	int GameConfigValue = 37;

	// Observe the GameConfigValue default.
	UFUNCTION()
	int ValueDefault()
	{
		return GameConfigValue;
	}
}

UCLASS(ClassGroup="FirstGroup", ClassGroup="SecondGroup", HideCategories="Rendering", HideCategories="Input", meta=(DisplayName="First Display", DisplayName="Second Display", ShortTooltip="First Short", ShortTooltip="Second Short", ToolTip="First ToolTip", ToolTip="Second ToolTip"))
class UCoverageUClassDuplicateMetadataObject : UObject
{
	// Observe that an unset duplicate-metadata handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassDuplicateMetadataObject Obj;
		return Obj == nullptr;
	}
}

UCLASS(Blueprintable, NotBlueprintable, Blueprintable, BlueprintType)
class UCoverageUClassRepeatedBlueprintSpecifiersObject : UObject
{
	// Observe that an unset repeated-blueprint handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassRepeatedBlueprintSpecifiersObject Obj;
		return Obj == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-specifier-list-syntax-boundary-matrix
 * @summary List-syntax UCLASS specifiers. The current fork does not serialize lists; CLASS_DefaultConfig stays false and ClassGroupNames/HideCategories/DisplayName stay empty.
 * @topic Deferred
 */
UCLASS(ClassGroup=(ListGroup), HideCategories=(Rendering,Input), DefaultConfig=(Ignored), ComponentWrapperClass=(Ignored), meta=(DisplayName=("List Display"), ShortTooltip=("List Short"), ToolTip=("List ToolTip"), ShowCategories=(Rendering,Input), AutoExpandCategories=(Coverage,Advanced), AutoCollapseCategories=(Collapsed), HideFunctions=(HiddenA,HiddenB), SparseClassDataTypes=(SparseA,SparseB), ConversionRoot=(Ignored), ChildCanTick=(Ignored), CollapseCategories=(Ignored), DontCollapseCategories=(Ignored)))
class UCoverageUClassListSyntaxObject : UObject
{
	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassListSyntaxObject Obj;
		return Obj == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases()
	{
		UCoverageUClassListSyntaxObject First;
		UCoverageUClassListSyntaxObject Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin u-class-specifier-order-and-boundary-combinations
 * @summary Specifier ordering: last Blueprintable/NotBlueprintable wins. Blueprintable then NotBlueprintable is not a blueprint base; the reverse is.
 */
UCLASS(Blueprintable, NotBlueprintable, BlueprintType)
class UCoverageUClassBlueprintOrderNotBaseObject : UObject
{
	// Observe that an unset not-base handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassBlueprintOrderNotBaseObject Obj;
		return Obj == nullptr;
	}
}

UCLASS(NotBlueprintable, Blueprintable, BlueprintType)
class UCoverageUClassBlueprintOrderBaseObject : UObject
{
	// Observe that an unset base handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassBlueprintOrderBaseObject Obj;
		return Obj == nullptr;
	}
}

UCLASS(DefaultConfig)
class UCoverageUClassDefaultConfigWithoutConfigObject : UObject
{
	// Observe that an unset default-config-without-config handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassDefaultConfigWithoutConfigObject Obj;
		return Obj == nullptr;
	}
}

UCLASS(NotPlaceable, Abstract, Blueprintable)
class ACoverageUClassAbstractNotPlaceableActor : AActor
{
	// Observe that an unset abstract not-placeable handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassAbstractNotPlaceableActor Actor;
		return Actor == nullptr;
	}
}

UCLASS(HideCategories="Rendering", meta=(ShowCategories="Rendering", HideCategories="Input", ClassGroupNames="MetaGroup"))
class ACoverageUClassMetaOverridesActor : AActor
{
	// Observe that an unset meta-overrides handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ACoverageUClassMetaOverridesActor Actor;
		return Actor == nullptr;
	}
}

UCLASS(ClassGroup="FirstGroup", meta=(ClassGroupNames="SecondGroup"))
class UCoverageUClassClassGroupOverrideObject : UObject
{
	// Observe that an unset class-group-override handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassClassGroupOverrideObject Obj;
		return Obj == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-specifiers-and-metadata
 * @summary Specifier/metadata bundle on a UObject. CLASS_DefaultToInstanced/EditInlineNew/ HideDropDown/Config/DefaultConfig, ClassConfigName=Game, ConfigValue CPF_Config, ClassGroupNames=Coverage. ConfigValue defaults to 7.
 */
UCLASS(DefaultToInstanced, EditInlineNew, HideDropdown, Config=Game, DefaultConfig, ClassGroup="Coverage", HideCategories="Rendering", ComponentWrapperClass, meta=(DisplayName="Coverage Specifier Object", ShortTooltip="Short coverage tooltip", ToolTip="Full coverage tooltip", IsBlueprintBase="true", ChildCanTick, IgnoreCategoryKeywordsInSubclasses))
class UCoverageSpecifierObject : UObject
{
	UPROPERTY(Config)
	int ConfigValue = 7;

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageSpecifierObject Obj;
		return Obj == nullptr;
	}

	// Observe the ConfigValue default.
	UFUNCTION()
	int ConfigValueDefault()
	{
		return ConfigValue;
	}

	// Observe writing ConfigValue to 0.
	UFUNCTION()
	int ConfigValueZeroBoundary()
	{
		ConfigValue = 0;
		return ConfigValue;
	}
}
/** @end */

/**
 * @begin u-class-subsystem-function-surface
 * @summary Script subsystem ShouldCreateSubsystem plus lifecycle ticks. C++ looks up BP_ShouldCreateSubsystem / BP_Initialize / BP_Deinitialize / BP_PostInitialize / BP_OnWorldBeginPlay. ShouldCreateSubsystem(nullptr) is false.
 * @topic Deferred
 */
UCLASS()
class UCoverageUClassSurfaceWorldSubsystem : UScriptWorldSubsystem
{
	// WorldStory: ShouldCreateSubsystem is true only when Outer is non-null.
	UFUNCTION(BlueprintOverride)
	bool ShouldCreateSubsystem(UObject Outer) const
	{
		return Outer != nullptr;
	}

	// WorldStory: Initialize is the world-subsystem initialize override.
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
	}

	// WorldStory: Deinitialize is the world-subsystem deinitialize override.
	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
	}

	// WorldStory: PostInitialize is the world-subsystem post-initialize override.
	UFUNCTION(BlueprintOverride)
	void PostInitialize()
	{
	}

	// WorldStory: OnWorldBeginPlay is the world-begin-play override.
	UFUNCTION(BlueprintOverride)
	void OnWorldBeginPlay()
	{
	}

	// WorldStory: OnWorldComponentsUpdated is the components-updated override.
	UFUNCTION(BlueprintOverride)
	void OnWorldComponentsUpdated()
	{
	}

	// WorldStory: UpdateStreamingState is the streaming-state override.
	UFUNCTION(BlueprintOverride)
	void UpdateStreamingState()
	{
	}

	// WorldStory: Tick is the world-subsystem tick override.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
	}

	// Observe that an unset world-subsystem handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassSurfaceWorldSubsystem Sub;
		return Sub == nullptr;
	}

	// Observe ShouldCreateSubsystem(nullptr).
	UFUNCTION()
	bool ShouldCreateNullOuter()
	{
		return ShouldCreateSubsystem(nullptr) == false;
	}

	// Observe that empty Initialize/PostInitialize/OnWorldBeginPlay/Tick/Deinitialize complete.
	UFUNCTION()
	int EmptyLifecycleCompletes()
	{
		Initialize();
		PostInitialize();
		OnWorldBeginPlay();
		Tick(0.0f);
		Deinitialize();
		return 0;
	}
}

UCLASS()
class UCoverageUClassSurfaceGameInstanceSubsystem : UScriptGameInstanceSubsystem
{
	// WorldStory: ShouldCreateSubsystem is true only when Outer is non-null.
	UFUNCTION(BlueprintOverride)
	bool ShouldCreateSubsystem(UObject Outer) const
	{
		return Outer != nullptr;
	}

	// WorldStory: Initialize is the game-instance-subsystem initialize override.
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
	}

	// WorldStory: Deinitialize is the game-instance-subsystem deinitialize override.
	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
	}

	// WorldStory: Tick is the game-instance-subsystem tick override.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
	}

	// Observe ShouldCreateSubsystem(nullptr).
	UFUNCTION()
	bool ShouldCreateNullOuter()
	{
		return ShouldCreateSubsystem(nullptr) == false;
	}
}

UCLASS()
class UCoverageUClassSurfaceLocalPlayerSubsystem : UScriptLocalPlayerSubsystem
{
	// WorldStory: ShouldCreateSubsystem is true only when Outer is non-null.
	UFUNCTION(BlueprintOverride)
	bool ShouldCreateSubsystem(UObject Outer) const
	{
		return Outer != nullptr;
	}

	// WorldStory: Initialize is the local-player-subsystem initialize override.
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
	}

	// WorldStory: Deinitialize is the local-player-subsystem deinitialize override.
	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
	}

	// Observe ShouldCreateSubsystem(nullptr).
	UFUNCTION()
	bool ShouldCreateNullOuter()
	{
		return ShouldCreateSubsystem(nullptr) == false;
	}
}
/** @end */

/**
 * @begin u-class-u-object-default-object-and-method-dispatch
 * @summary UObject CDO defaults plus UFUNCTION dispatch. CDO Counter is 12 and Label is Seed; AddCounter(8) returns 20; BuildLabel("Done") is "Seed_Done". Keep Counter, Label, AddCounter, and BuildLabel.
 * @topic Deferred
 */
UCLASS(BlueprintType)
class UCoverageUClassPlainDataObject : UObject
{
	UPROPERTY()
	int Counter = 12;

	UPROPERTY()
	FString Label = "Seed";

	// Observe AddCounter: it adds Value into Counter and returns the new total.
	UFUNCTION()
	int AddCounter(int Value)
	{
		Counter += Value;
		return Counter;
	}

	// Observe BuildLabel: it concatenates Label, underscore, and Suffix.
	UFUNCTION()
	FString BuildLabel(const FString&in Suffix)
	{
		return Label + "_" + Suffix;
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		UCoverageUClassPlainDataObject Obj;
		return Obj == nullptr;
	}

	// Observe AddCounter(8) from Counter 12.
	UFUNCTION()
	int AddCounterNominal()
	{
		Counter = 12;
		return AddCounter(8);
	}

	// Observe AddCounter(0) leaving Counter at 12.
	UFUNCTION()
	int AddCounterZeroBoundary()
	{
		Counter = 12;
		return AddCounter(0);
	}

	// Observe BuildLabel("Done") from Label Seed.
	UFUNCTION()
	FString BuildLabelNominal()
	{
		Label = "Seed";
		return BuildLabel("Done");
	}

	// Observe BuildLabel("") from Label Seed.
	UFUNCTION()
	FString BuildLabelEmptySuffix()
	{
		Label = "Seed";
		return BuildLabel("");
	}
}
/** @end */

/**
 * @begin widget-lifecycle
 * @summary UUserWidget OnInitialized/Construct/Destruct/Tick overrides. NewObject widgets expose those UFunctions; default counters stay 0 until called.
 * @topic Deferred
 */
UCLASS()
class ULifecycleWidget : UUserWidget
{
	UPROPERTY()
	int ConstructCalled = 0;

	UPROPERTY()
	int DestructCalled = 0;

	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	int OnInitializedCalled = 0;

	// WorldStory: OnInitialized records that the widget was initialized.
	UFUNCTION(BlueprintOverride)
	void OnInitialized()
	{
		OnInitializedCalled = 1;
	}

	// WorldStory: Construct records that the widget was built.
	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		ConstructCalled = 1;
	}

	// WorldStory: Destruct records that the widget was torn down.
	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
		DestructCalled = 1;
	}

	// WorldStory: Tick counts frames.
	UFUNCTION(BlueprintOverride)
	void Tick(FGeometry MyGeometry, float InDeltaTime)
	{
		TickCount++;
	}

	// Observe that an unset handle is null.
	UFUNCTION()
	bool DefaultHandleIsNull()
	{
		ULifecycleWidget Widget;
		return Widget == nullptr;
	}

	// Observe lifecycle counters at defaults.
	UFUNCTION()
	int CountersDefault()
	{
		return OnInitializedCalled + ConstructCalled + DestructCalled + TickCount;
	}

	// Observe OnInitialized writing 1.
	UFUNCTION()
	int OnInitializedNominal()
	{
		OnInitialized();
		return OnInitializedCalled;
	}

	// Observe Construct writing 1.
	UFUNCTION()
	int ConstructNominal()
	{
		Construct();
		return ConstructCalled;
	}
}
/** @end */
