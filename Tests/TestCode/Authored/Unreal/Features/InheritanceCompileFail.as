/**
 * @summary Migrated Features InheritanceCompileFail scenarios (5 cases).
 * @topic Unreal, Features, GameTest, CompileFail
 */

/**
 * @begin abstract-base-component-requires-concrete-override
 * @summary A concrete actor that inherits an abstract DefaultComponent without an OverrideComponent is rejected. The missing override is the isolated failure; adding one would make the program compile.
 */
UCLASS(Abstract)
class AComponentVerifyClassAbstractBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UAngelscriptVerifyClassAbstractSceneComponent AbstractRoot;
}

UCLASS()
class AComponentVerifyClassConcreteMissingOverrideActor : AComponentVerifyClassAbstractBaseActor
{
}
/** @end */

/**
 * @begin inheritance-rejected
 * @summary A USTRUCT may not use inheritance syntax. This file is the illegal program itself; dropping ": FBaseStruct" would make it compile.
 */
USTRUCT()
struct FDerivedStruct : FBaseStruct
{
	UPROPERTY()
	int Value;
}
/** @end */

/**
 * @begin missing-override-target-fails-closed
 * @summary OverrideComponent naming a base component that does not exist is rejected. The isolated failure is OverrideComponent = MissingScene; dropping that specifier would make the program compile.
 * @topic Deferred
 */
UCLASS()
class UBaseOverrideMissingRoot : USceneComponent
{
}

UCLASS()
class UDerivedOverrideMissingRoot : UBaseOverrideMissingRoot
{
}

UCLASS()
class ABaseOverrideMissing : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UBaseOverrideMissingRoot RootScene;
}

UCLASS()
class ADerivedOverrideMissing : ABaseOverrideMissing
{
	UPROPERTY(OverrideComponent = MissingScene)
	UDerivedOverrideMissingRoot ReplacementRoot;
}
/** @end */

/**
 * @begin script-to-script-override-rejected
 * @summary Script-to-script actor inheritance with an overridden UFUNCTION remains unsupported when the derived class inherits ATestCaseInheritanceBase instead of ATestInheritanceBase. This is the After half of the ScriptToScript.
 */
UCLASS()
class ATestInheritanceBase : AActor
{
	// Parent value used by the unsupported script-to-script override pair.
	UFUNCTION()
	int GetTestCaseValue()
	{
		return 1;
	}
}

UCLASS()
class ATestInheritanceDerived : ATestCaseInheritanceBase
{
	// Child override that cannot bind because ATestCaseInheritanceBase is unknown.
	UFUNCTION()
	int GetTestCaseValue()
	{
		return 2;
	}
}
/** @end */

/**
 * @begin super-call-rejected
 * @summary Script-to-script Super:: calls remain unsupported when the derived class inherits ATestCaseInheritanceSuperBase instead of ATestInheritanceSuperBase. This is the After half of the Super reload pair; do not retarget the.
 */
UCLASS()
class ATestInheritanceSuperBase : AActor
{
	// Parent value the unsupported Super:: call would add to.
	UFUNCTION()
	int GetTestCaseValue()
	{
		return 10;
	}
}

UCLASS()
class ATestInheritanceSuperDerived : ATestCaseInheritanceSuperBase
{
	// Child Super:: override that cannot bind because ATestCaseInheritanceSuperBase is unknown.
	UFUNCTION()
	int GetTestCaseValue()
	{
		return Super::GetTestCaseValue() + 5;
	}
}
/** @end */
