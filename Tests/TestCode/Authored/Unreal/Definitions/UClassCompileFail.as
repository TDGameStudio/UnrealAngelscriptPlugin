/**
 * @summary Migrated Definitions UClassCompileFail scenarios (43 cases).
 * @topic Unreal, Definitions, GameTest, CompileFail
 */

/**
 * @begin abstract-default-component
 * @summary DefaultComponent that uses an Abstract scene class is rejected. Abstract component classes cannot be added as default components.
 */
UCLASS(Abstract)
class UCoverageUClassAbstractDefaultSceneComponent : USceneComponent
{
}

UCLASS()
class ACoverageUClassAbstractDefaultComponentActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageUClassAbstractDefaultSceneComponent AbstractComponent;
}
/** @end */

/**
 * @begin abstract-override-component
 * @summary OverrideComponent that uses an Abstract scene class is rejected. Abstract component classes cannot be used as overrides.
 */
UCLASS(Abstract)
class UCoverageUClassAbstractOverrideSceneComponent : USceneComponent
{
}

UCLASS()
class ACoverageUClassAbstractOverrideBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;
}

UCLASS()
class ACoverageUClassAbstractOverrideChildActor : ACoverageUClassAbstractOverrideBaseActor
{
	UPROPERTY(OverrideComponent=Root)
	UCoverageUClassAbstractOverrideSceneComponent Replacement;
}
/** @end */

/**
 * @begin attach-socket-without-default
 * @summary AttachSocket without DefaultComponent is rejected. Attachments can only be specified on DefaultComponents.
 */
UCLASS()
class ACoverageUClassAttachSocketWithoutDefaultActor : AActor
{
	UPROPERTY(AttachSocket="LooseSocket")
	USceneComponent Child;
}
/** @end */

/**
 * @begin attach-without-default
 * @summary Attach without DefaultComponent is rejected. Attachments can only be specified on DefaultComponents.
 */
UCLASS()
class ACoverageUClassAttachWithoutDefaultActor : AActor
{
	UPROPERTY(Attach=Root)
	USceneComponent Child;
}
/** @end */

/**
 * @begin class-name-conflict-with-non-class-object-fails-closed
 * @summary A UCLASS whose name already belongs to a non-class Unreal object is rejected. Do not rename the class; that would make the program compile under the C++ fixture.
 * @topic Deferred
 */
UCLASS()
class UClassGeneratorNameConflictObject : UObject
{
	UPROPERTY()
	int Value = 1;
}
/** @end */

/**
 * @begin component-native-callbacks-unsupported
 * @summary Native-only component BlueprintOverride callbacks are rejected. OnComponentCreated, InitializeComponent, and OnComponentDestroyed do not exist in the script-visible superclass.
 */
UCLASS()
class ULifecycleComponentNativeCallbacksUnsupported : UActorComponent
{
	// Illegal BlueprintOverride of OnComponentCreated.
	UFUNCTION(BlueprintOverride)
	void OnComponentCreated()
	{
	}

	// Illegal BlueprintOverride of InitializeComponent.
	UFUNCTION(BlueprintOverride)
	void InitializeComponent()
	{
	}

	// Illegal BlueprintOverride of OnComponentDestroyed.
	UFUNCTION(BlueprintOverride)
	void OnComponentDestroyed(bool bDestroyingHierarchy)
	{
	}
}
/** @end */

/**
 * @begin component-unsupported-tick-surface
 * @summary Direct TickComponent override plus PrimaryComponentTick.bCanEverTick is rejected. ELevelTick is not a script data type and bCanEverTick is not a member of FActorComponentTickFunction.
 */
UCLASS()
class ULifecycleComponentUnsupportedTickSurface : UActorComponent
{
	default PrimaryComponentTick.bCanEverTick = true;

	// Illegal BlueprintOverride of TickComponent using ELevelTick.
	UFUNCTION(BlueprintOverride)
	void TickComponent(float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction&in ThisTickFunction)
	{
	}
}
/** @end */

/**
 * @begin duplicate-root
 * @summary Two RootComponent default components are rejected. An actor already has root component Root.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassDuplicateRootActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent OtherRoot;
}
/** @end */

/**
 * @begin fixing-rejected-reload-rejected
 * @summary SoftReload of a UCLASS module into a USTRUCT is rejected. The type-kind swap requires a full reload instead of publishing the struct.
 * @topic Deferred
 */
USTRUCT()
struct FClassGeneratorNameConflictRecovery
{
	UPROPERTY()
	int Value = 2;
}
/** @end */

/**
 * @begin inherited-private-access-failure
 * @summary A derived class reading an inherited private member is rejected.
 */
UCLASS()
class UCoverageUClassPrivateBaseObject : UObject
{
	private int BaseSecret = 17;
}

UCLASS()
class UCoverageUClassPrivateDerivedObject : UCoverageUClassPrivateBaseObject
{
	// Illegal read of the base class private member.
	int ReadBaseSecret()
	{
		return BaseSecret;
	}
}
/** @end */

/**
 * @begin missing-attach-parent
 * @summary Attach parent name that does not exist is rejected. The parent must name a DefaultComponent on the same actor.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassMissingAttachParentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=MissingParent)
	USceneComponent Child;
}
/** @end */

/**
 * @begin missing-override-target
 * @summary OverrideComponent target missing on the base is rejected. The override name must match a component on the base class.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassMissingOverrideBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;
}

UCLASS()
class ACoverageUClassMissingOverrideChildActor : ACoverageUClassMissingOverrideBaseActor
{
	UPROPERTY(OverrideComponent=MissingScene)
	USceneComponent Replacement;
}
/** @end */

/**
 * @begin non-component-default
 * @summary DefaultComponent on a plain UObject is rejected. The property type must derive from UActorComponent.
 */
UCLASS()
class UCoverageUClassPlainDefaultObject : UObject
{
}

UCLASS()
class ACoverageUClassNonComponentDefaultActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageUClassPlainDefaultObject PlainObject;
}
/** @end */

/**
 * @begin non-component-override
 * @summary OverrideComponent on a plain UObject is rejected. The replacement type must be a component.
 */
UCLASS()
class UCoverageUClassPlainOverrideObject : UObject
{
}

UCLASS()
class ACoverageUClassNonComponentOverrideBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;
}

UCLASS()
class ACoverageUClassNonComponentOverrideChildActor : ACoverageUClassNonComponentOverrideBaseActor
{
	UPROPERTY(OverrideComponent=Root)
	UCoverageUClassPlainOverrideObject Replacement;
}
/** @end */

/**
 * @begin non-scene-attach
 * @summary Attach on a non-scene actor component is rejected. Attach requires a scene component type.
 */
UCLASS()
class UCoverageUClassPlainAttachLogicComponent : UActorComponent
{
}

UCLASS()
class ACoverageUClassNonSceneAttachActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCoverageUClassPlainAttachLogicComponent Logic;
}
/** @end */

/**
 * @begin non-scene-root
 * @summary RootComponent on a non-scene actor component is rejected. RootComponent requires a scene component type.
 */
UCLASS()
class UCoverageUClassPlainRootLogicComponent : UActorComponent
{
}

UCLASS()
class ACoverageUClassNonSceneRootActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UCoverageUClassPlainRootLogicComponent RootLogic;
}
/** @end */

/**
 * @begin override-and-default
 * @summary DefaultComponent combined with OverrideComponent is rejected. The two specifiers must not be used on the same property.
 */
UCLASS()
class ACoverageUClassOverrideAndDefaultActor : AActor
{
	UPROPERTY(DefaultComponent, OverrideComponent=Root)
	USceneComponent Root;
}
/** @end */

/**
 * @begin override-with-attach
 * @summary OverrideComponent also marked Attach is rejected. Attachments can only be specified on DefaultComponents.
 */
UCLASS()
class ACoverageUClassOverrideWithAttachBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent Child;
}

UCLASS()
class ACoverageUClassOverrideWithAttachChildActor : ACoverageUClassOverrideWithAttachBaseActor
{
	UPROPERTY(OverrideComponent=Child, Attach=Root)
	USceneComponent Replacement;
}
/** @end */

/**
 * @begin override-with-root
 * @summary OverrideComponent also marked RootComponent is rejected. RootComponent can only be specified on DefaultComponents.
 */
UCLASS()
class ACoverageUClassOverrideWithRootBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;
}

UCLASS()
class ACoverageUClassOverrideWithRootChildActor : ACoverageUClassOverrideWithRootBaseActor
{
	UPROPERTY(OverrideComponent=Root, RootComponent)
	USceneComponent Replacement;
}
/** @end */

/**
 * @begin override-wrong-type
 * @summary OverrideComponent type that does not inherit the base component is rejected. The replacement must be a subclass of the overridden component type.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassOverrideWrongTypeBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent Mesh;
}

UCLASS()
class ACoverageUClassOverrideWrongTypeChildActor : ACoverageUClassOverrideWrongTypeBaseActor
{
	UPROPERTY(OverrideComponent=Mesh)
	USceneComponent Replacement;
}
/** @end */

/**
 * @begin pawn-unsupported-overrides
 * @summary Native-only APawn BlueprintOverride methods are rejected. SetupPlayerInputComponent and PossessedBy do not exist in the script-visible Pawn superclass, and UnPossessed does not match the supported signature.
 */
UCLASS()
class ALifecyclePawnUnsupportedOverrides : APawn
{
	// Illegal BlueprintOverride of SetupPlayerInputComponent.
	UFUNCTION(BlueprintOverride)
	void SetupPlayerInputComponent(UInputComponent PlayerInputComponent)
	{
	}

	// Illegal BlueprintOverride of PossessedBy.
	UFUNCTION(BlueprintOverride)
	void PossessedBy(AController NewController)
	{
	}

	// Illegal BlueprintOverride of UnPossessed.
	UFUNCTION(BlueprintOverride)
	void UnPossessed()
	{
	}
}
/** @end */

/**
 * @begin post-initialize-components-unsupported
 * @summary BlueprintOverride of PostInitializeComponents on AActor is rejected. That method does not exist in the script-visible Actor superclass.
 */
UCLASS()
class APostInitializeComponentsUnsupportedActor : AActor
{
	// Illegal BlueprintOverride of PostInitializeComponents.
	UFUNCTION(BlueprintOverride)
	void PostInitializeComponents()
	{
	}
}
/** @end */

/**
 * @begin private-access-failure
 * @summary Reading a private UCLASS member from a free function is rejected.
 */
UCLASS()
class UCoverageUClassPrivateAccessObject : UObject
{
	private int SecretValue = 42;
}

// Illegal read of a private member from a free function.
int ReadPrivateAccess(UCoverageUClassPrivateAccessObject Object)
{
	return Object.SecretValue;
}
/** @end */

/**
 * @begin protected-access-failure
 * @summary Reading a protected UCLASS member from a free function is rejected.
 */
UCLASS()
class UCoverageUClassProtectedAccessObject : UObject
{
	protected int ProtectedValue = 23;
}

// Illegal read of a protected member from a free function.
int ReadProtectedAccess(UCoverageUClassProtectedAccessObject Object)
{
	return Object.ProtectedValue;
}
/** @end */

/**
 * @begin public-keyword-boundary
 * @summary The public member keyword is rejected on a UCLASS. AngelScript UCLASS members do not use C++ public/private keywords as property introducers.
 */
UCLASS()
class AAccessModifierPublicKeywordBoundary : AActor
{
	public int UnsupportedPublicKeyword = 1;
}
/** @end */

/**
 * @begin root-without-default
 * @summary RootComponent without DefaultComponent is rejected. RootComponent can only be specified on DefaultComponents.
 */
UCLASS()
class ACoverageUClassRootWithoutDefaultActor : AActor
{
	UPROPERTY(RootComponent)
	USceneComponent Root;
}
/** @end */

/**
 * @begin script-interface-boundary
 * @summary A script-level interface declaration is rejected. This fork does not support AngelScript interface types.
 * @topic Deferred
 */
interface IClassFeaturesScriptInterface
{
	// Script interface method that must not compile in this fork.
	void Interact();
}
/** @end */

/**
 * @begin show-on-actor-with-instanced-object
 * @summary DefaultComponent plus ShowOnActor on a plain UObject is rejected. The property type must derive from UActorComponent.
 */
UCLASS()
class UCoverageUClassShowOnActorPlainObject : UObject
{
}

UCLASS()
class ACoverageUClassShowOnActorInstancedObjectActor : AActor
{
	UPROPERTY(DefaultComponent, ShowOnActor)
	UCoverageUClassShowOnActorPlainObject PlainObject;
}
/** @end */

/**
 * @begin show-on-actor-without-default
 * @summary ShowOnActor without DefaultComponent is rejected. ShowOnActor can only be used on default components in actors.
 */
UCLASS()
class ACoverageUClassShowOnActorWithoutDefaultActor : AActor
{
	UPROPERTY(ShowOnActor)
	USceneComponent VisibleChild;
}
/** @end */

/**
 * @begin struct-name-conflict-with-non-struct-object-fails-closed
 * @summary A USTRUCT whose name already belongs to a non-struct Unreal object is rejected. Do not rename the struct; that would make the program compile under the C++ fixture.
 * @topic Deferred
 */
USTRUCT()
struct FClassGeneratorNameConflictStruct
{
	UPROPERTY()
	int Value = 1;
}
/** @end */

/**
 * @begin unsupported-explicit-placeable
 * @summary Unknown UCLASS specifier Placeable is rejected.
 */
UCLASS(Placeable)
class ACoverageUClassUnsupportedExplicitPlaceableActor : AActor
{
}
/** @end */

/**
 * @begin unsupported-global-user-config
 * @summary Unknown UCLASS specifier GlobalUserConfig is rejected.
 */
UCLASS(GlobalUserConfig)
class UCoverageUClassUnsupportedGlobalUserConfigObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-non-transient
 * @summary Unknown UCLASS specifier NonTransient is rejected.
 */
UCLASS(NonTransient)
class UCoverageUClassUnsupportedNonTransientObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-not-blueprint-type
 * @summary Unknown UCLASS specifier NotBlueprintType is rejected.
 */
UCLASS(NotBlueprintType)
class UCoverageUClassUnsupportedNotBlueprintTypeObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-project-user-config
 * @summary Unknown UCLASS specifier ProjectUserConfig is rejected.
 */
UCLASS(ProjectUserConfig)
class UCoverageUClassUnsupportedProjectUserConfigObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-top-level-auto-collapse-categories
 * @summary Unknown UCLASS specifier AutoCollapseCategories is rejected at the class level.
 */
UCLASS(AutoCollapseCategories="Advanced")
class UCoverageUClassUnsupportedAutoCollapseCategoriesObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-top-level-auto-expand-categories
 * @summary Unknown UCLASS specifier AutoExpandCategories is rejected at the class level.
 */
UCLASS(AutoExpandCategories="Coverage")
class UCoverageUClassUnsupportedAutoExpandCategoriesObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-top-level-collapse-categories
 * @summary Unknown UCLASS specifier CollapseCategories is rejected at the class level.
 */
UCLASS(CollapseCategories)
class UCoverageUClassUnsupportedCollapseCategoriesObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-top-level-conversion-root
 * @summary Unknown UCLASS specifier ConversionRoot is rejected at the class level.
 */
UCLASS(ConversionRoot)
class UCoverageUClassUnsupportedConversionRootObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-top-level-dont-collapse-categories
 * @summary Unknown UCLASS specifier DontCollapseCategories is rejected at the class level.
 */
UCLASS(DontCollapseCategories)
class UCoverageUClassUnsupportedDontCollapseCategoriesObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-top-level-hide-functions
 * @summary Unknown UCLASS specifier HideFunctions is rejected at the class level.
 */
UCLASS(HideFunctions="HiddenA")
class UCoverageUClassUnsupportedHideFunctionsObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-top-level-show-categories
 * @summary Unknown UCLASS specifier ShowCategories is rejected at the class level.
 */
UCLASS(ShowCategories="Rendering")
class UCoverageUClassUnsupportedShowCategoriesObject : UObject
{
}
/** @end */

/**
 * @begin unsupported-top-level-sparse-class-data-types
 * @summary Unknown UCLASS specifier SparseClassDataTypes is rejected at the class level.
 */
UCLASS(SparseClassDataTypes="SparseData")
class UCoverageUClassUnsupportedSparseClassDataTypesObject : UObject
{
}
/** @end */
