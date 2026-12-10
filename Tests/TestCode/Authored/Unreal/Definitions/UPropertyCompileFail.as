/**
 * @summary Migrated Definitions UPropertyCompileFail scenarios (19 cases).
 * @topic Unreal, Definitions, GameTest, CompileFail
 */

/**
 * @begin auto-property-type
 * @summary auto is not a UPROPERTY type. This file is the illegal program itself; do not replace auto with an explicit type.
 * @topic Deferred
 */
class AUPropAutoActor : AActor
{
	UPROPERTY()
	auto X = 5;
}
/** @end */

/**
 * @begin empty-specifier-lone-comma
 * @summary An empty specifier list that is only a comma is rejected. This file is the illegal program itself; do not add a real specifier.
 */
class AUPropEmptyCommaActor : AActor
{
	UPROPERTY(,)
	int X = 0;
}
/** @end */

/**
 * @begin function-type-property
 * @summary A function type is not a UPROPERTY type. This file is the illegal program itself; do not replace void() with a value type.
 */
class AUPropFuncTypeActor : AActor
{
	UPROPERTY()
	void() Callback;
}
/** @end */

/**
 * @begin missing-closing-parenthesis
 * @summary A UPROPERTY missing its closing parenthesis is rejected. This file is the illegal program itself; do not close the specifier list.
 */
class AUPropMisParenActor : AActor
{
	UPROPERTY( int X = 0;
}
/** @end */

/**
 * @begin nested-t-array-bad-inner-type
 * @summary A nested TArray whose inner type does not exist is rejected. This file is the illegal program itself; do not declare FBogus.
 */
class AUPropNestedBadActor : AActor
{
	UPROPERTY()
	TArray<TArray<FBogus>> Nested;
}
/** @end */

/**
 * @begin non-existent-property-type
 * @summary A UPROPERTY whose type does not exist is rejected. This file is the illegal program itself; do not declare FNonExistentType.
 */
class AUPropNonExistActor : AActor
{
	UPROPERTY()
	FNonExistentType X;
}
/** @end */

/**
 * @begin not-replicated-only-allowed-on-structs
 * @summary Replicated plus NotReplicated on a UCLASS member is rejected. NotReplicated is only allowed on structs. This file is the illegal program itself; do not drop either specifier.
 */
class AUPropConflictRepActor : AActor
{
	UPROPERTY(Replicated, NotReplicated)
	int X = 0;
}
/** @end */

/**
 * @begin numeric-literal-specifier
 * @summary A numeric literal used as a UPROPERTY specifier is rejected. This file is the illegal program itself; do not replace 123 with a named specifier.
 */
class AUPropNumSpecActor : AActor
{
	UPROPERTY(123)
	int X = 0;
}
/** @end */

/**
 * @begin reference-type-property
 * @summary A reference type is not a UPROPERTY type. This file is the illegal program itself; do not replace int& with a value type.
 * @topic Deferred
 */
class AUPropRefTypeActor : AActor
{
	UPROPERTY()
	int& RefProp;
}
/** @end */

/**
 * @begin replicated-using-without-function
 * @summary ReplicatedUsing without a notify function name is rejected. This file is the illegal program itself; do not add OnRep_X.
 */
class AUPropRepNoFuncActor : AActor
{
	UPROPERTY(ReplicatedUsing)
	int X = 0;
}
/** @end */

/**
 * @begin t-array-non-existent-element
 * @summary A TArray UPROPERTY whose element type does not exist is rejected. This file is the illegal program itself; do not declare FNonExistent.
 */
class AUPropArrBadActor : AActor
{
	UPROPERTY()
	TArray<FNonExistent> Items;
}
/** @end */

/**
 * @begin t-map-non-existent-key
 * @summary A TMap UPROPERTY whose key type does not exist is rejected. This file is the illegal program itself; do not declare FNonExistent.
 */
class AUPropMapBadKeyActor : AActor
{
	UPROPERTY()
	TMap<FNonExistent, int> BadMap;
}
/** @end */

/**
 * @begin trailing-garbage-after-u-property
 * @summary Trailing tokens after a UPROPERTY() macro are rejected. This file is the illegal program itself; do not remove the garbage token.
 */
class AUPropGarbageActor : AActor
{
	UPROPERTY() garbage int X = 0;
}
/** @end */

/**
 * @begin t-subclass-of-non-u-object
 * @summary TSubclassOf of a non-UObject type is rejected. This file is the illegal program itself; do not replace int with a UObject-derived class.
 */
class AUPropSubNonObjActor : AActor
{
	UPROPERTY()
	TSubclassOf<int> BadClass;
}
/** @end */

/**
 * @begin unknown-property-specifier
 * @summary An unknown UPROPERTY specifier is rejected. This file is the illegal program itself; do not replace InvalidSpecifier with a known specifier.
 */
class AUPropInvalidActor : AActor
{
	UPROPERTY(InvalidSpecifier)
	int X = 0;
}
/** @end */

/**
 * @begin u-property-at-global-scope
 * @summary A UPROPERTY at global scope is rejected. This file is the illegal program itself; do not wrap the variable in a UCLASS.
 * @topic Deferred
 */
UPROPERTY() int GlobalVar = 0;
/** @end */

/**
 * @begin u-property-on-function
 * @summary A UPROPERTY on a function is rejected. This file is the illegal program itself; do not move the specifier onto a member variable.
 */
class AUPropOnFuncActor : AActor
{
	// The isolated failing program: UPROPERTY is not valid on a function.
	UPROPERTY()
	void Foo()
	{
	}
}
/** @end */

/**
 * @begin u-property-on-local-variable
 * @summary A UPROPERTY on a local variable is rejected. This file is the illegal program itself; do not move the specifier onto a member.
 */
class AUPropLocalVarActor : AActor
{
	// The isolated failing program: UPROPERTY is not valid on a local.
	void Foo()
	{
		UPROPERTY()
		int X = 0;
	}
}
/** @end */

/**
 * @begin void-property-type
 * @summary void is not a UPROPERTY type. This file is the illegal program itself; do not replace void with a value type.
 */
class AUPropVoidActor : AActor
{
	UPROPERTY()
	void X;
}
/** @end */
