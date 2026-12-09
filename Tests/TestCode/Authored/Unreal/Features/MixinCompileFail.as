/**
 * @summary Migrated Features MixinCompileFail scenarios (9 cases).
 * @topic Unreal, Features, GameHost, CompileFail
 */

/**
 * @begin mix-circular
 * @summary Circular mixin references are rejected. C++ compiles it as the module ASSyntaxMixCircular and expects the diagnostic to name the cycle.
 */
// The isolated failing program: UMixinA applies UMixinB.
mixin class UMixinA
{
	mixin UMixinB;
}

// The isolated failing program: UMixinB applies UMixinA, closing the cycle.
mixin class UMixinB
{
	mixin UMixinA;
}
/** @end */

/**
 * @begin mix-duplicate
 * @summary Applying the same mixin twice to one class is rejected. C++ compiles it as the module ASSyntaxMixDuplicate and expects the diagnostic to name the duplicate application.
 */
// A mixin class applied twice on the actor below.
mixin class UHealthMixinDup
{
	int Health = 100;
}

// The isolated failing program: the same mixin cannot be applied twice.
class AMixDupActor : AActor
{
	mixin UHealthMixinDup;
	mixin UHealthMixinDup;
}
/** @end */

/**
 * @begin mixin-class-syntax-rejected
 * @summary Mixin class syntax is unsupported on this fork, so this program is rejected. C++ compiles it as the module ASCoverageMixin_ClassSyntaxUnsupported and expects the diagnostic "Expected data type". Do not rewrite the mixin.
 */
// The isolated failing program: mixin class UCoverageMixinUnsupportedA.
mixin class UCoverageMixinUnsupportedA
{
	int SharedValue = 1;
}

// The isolated failing program: mixin class UCoverageMixinUnsupportedB.
mixin class UCoverageMixinUnsupportedB
{
	int SharedValue = 2;
}

// An actor that applies both unsupported mixin classes, which would also conflict.
UCLASS()
class ACoverageMixinUnsupportedMultipleConflictActor : AActor
{
	mixin UCoverageMixinUnsupportedA;
	mixin UCoverageMixinUnsupportedB;
}
/** @end */

/**
 * @begin mix-inherit-mixin
 * @summary A mixin class inheriting another mixin is rejected. C++ compiles it as the module ASSyntaxMixInheritMixin and expects the diagnostic to name the mixin inheritance.
 */
// A base mixin class used only so a child mixin can try to inherit it.
mixin class UBaseMixin
{
	int X = 0;
}

// The isolated failing program: mixin classes cannot inherit mixins.
mixin class UChildMixin : UBaseMixin
{
	int Y = 0;
}
/** @end */

/**
 * @begin mix-non-exist
 * @summary Applying a mixin type that does not exist is rejected. C++ compiles it as the module ASSyntaxMixNonExist and expects the diagnostic to name the missing mixin.
 */
// The isolated failing program: the applied mixin type is never declared.
class AMixNonExistActor : AActor
{
	mixin UNonExistentMixin;
}
/** @end */

/**
 * @begin mix-non-mixin
 * @summary Applying a non-mixin class as a mixin is rejected. C++ compiles it as the module ASSyntaxMixNonMixin and expects the diagnostic to name the ordinary class used as a mixin.
 */
// An ordinary actor class, not a mixin.
class ABaseMixN : AActor
{
}

// The isolated failing program: only mixin classes can be applied with mixin.
class AChildMixN : AActor
{
	mixin ABaseMixN;
}
/** @end */

/**
 * @begin mix-no-prefix
 * @summary A mixin class whose name has no U prefix is rejected. C++ compiles it as the module ASSyntaxMixNoPrefix and expects the diagnostic to name the missing prefix.
 */
// The isolated failing program: mixin class names must start with U.
mixin class HealthMixin
{
	int Health = 100;
}
/** @end */

/**
 * @begin mix-typo
 * @summary A mixin keyword typo `mixn` is rejected. C++ compiles it as the module ASSyntaxMixTypo and expects the diagnostic to name the unknown keyword.
 */
// The isolated failing program: mixn is not the mixin keyword.
mixn class UBadMixin
{
	int X = 0;
}
/** @end */

/**
 * @begin mix-u-prop-non-actor
 * @summary Applying a UPROPERTY mixin to a plain class is rejected. C++ compiles it as the module ASSyntaxMixUPropNonActor and expects the diagnostic to name the non-actor host.
 */
// A mixin that carries a UPROPERTY, which cannot land on a plain class.
mixin class UHealthMixinUPropN
{
	UPROPERTY()
	int Health = 100;
}

// The isolated failing program: a UPROPERTY mixin cannot be applied to a plain class.
class FMyPlainClass
{
	mixin UHealthMixinUPropN;
}
/** @end */
