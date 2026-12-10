/**
 * @summary Migrated Features PropertyAccessCompileFail scenarios (9 cases).
 * @topic Unreal, Features, GameTest, CompileFail
 */

/**
 * @begin blueprint-getter-synthetic-alias-does-not-compile
 * @summary Isolated compile-fail: a synthetic GetScore alias is not generated for the BlueprintGetter. C++ compiles this as BlueprintGetterSyntheticAliasDoesNotCompile and expects bCompiled==false with a diagnostic mentioning.
 * @topic Deferred
 */
#if EDITOR
UCLASS()
class AAutoAccessorGetterScriptActorFailure : AAngelscriptPropertyAccessorCarrier
{
	// The isolated failing program: GetScore is not a generated alias for FetchScore.
	UFUNCTION()
	int32 CheckSyntheticGetterAlias()
	{
		return GetScore();
	}
}
#endif
/** @end */

/**
 * @begin property-decorator-does-not-compile
 * @summary Isolated compile-fail: the removed `property` decorator on GetStored. C++ concatenates `property` into GetStored() and expects bCompiled==false with the diagnostic "The 'property' decorator has been removed".
 */
class FAutoAccessorDecoratorFailure
{
	int Stored = 3;

	// The isolated failing program: GetStored still uses the removed property decorator.
	int GetStored() property
	{
		return Stored;
	}
}
/** @end */

/**
 * @begin property-decorator-fails
 * @summary Isolated compile-fail: the removed `property` decorator on GetHealth. C++ PropertyDecoratorFails AssertFailsWithError "The 'property' decorator has been removed".
 */
class AActorPAProperty : AActor
{
	// The isolated failing program: GetHealth still uses the removed property decorator.
	int GetHealth() property
	{
		return 100;
	}
}
/** @end */

/**
 * @begin raw-field-synthetic-getter-does-not-compile
 * @summary Isolated compile-fail: a synthetic GetField alias is not generated for a raw field. C++ compiles this as RawFieldSyntheticGetterDoesNotCompile and expects bCompiled==false with a diagnostic mentioning GetField.
 * @topic Deferred
 */
#if EDITOR
UCLASS()
class AAutoAccessorRawFieldScriptActorFailure : AAngelscriptPropertyAccessorCarrier
{
	// The isolated failing program: GetField is not a generated alias for Field.
	UFUNCTION()
	int32 CheckSyntheticGetter()
	{
		return GetField();
	}
}
#endif
/** @end */

/**
 * @begin t-set-array-unsupported
 * @summary Isolated compile-fail: TSet.Array() is not a script-facing signature. C++ compiles TSetArrayConversion block 2 with CompileAndExpectFailure and expects "No matching signatures to 'TSet::Array()'".
 */
UCLASS()
class ACoverageTSetArrayConversionUnsupportedActor : AActor
{
	// The isolated failing program: TSet.Array() has no matching script signature.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TSet<int> Values;
		Values.Add(1);
		TArray<int> Converted = Values.Array();
	}
}
/** @end */

/**
 * @begin t-set-find-unsupported
 * @summary Isolated compile-fail: TSet.Find is not a script-facing signature. C++ compiles TSetAdvancedOperations block 2 with CompileAndExpectFailure and expects "No matching signatures to 'TSet::Find(const int)'".
 */
UCLASS()
class ACoverageTSetFindUnsupportedActor : AActor
{
	// The isolated failing program: TSet.Find has no matching script signature.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TSet<int> Values;
		Values.Add(1);
		Values.Find(1);
	}
}
/** @end */

/**
 * @begin t-set-set-operation-aliases-unsupported
 * @summary Isolated compile-fail: TSet Union / Intersect / Difference / Includes / FilterByPredicate aliases have no matching signatures. C++ compiles TSetSetOperations block 2 with CompileAndExpectFailure.
 */
UCLASS()
class ACoverageTSetSetOperationAliasesActor : AActor
{
	// The isolated failing program: the five set-operation aliases are not script-facing.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TSet<int> Values;
		TSet<int> Other;
		Values.Union(Other);
		Values.Intersect(Other);
		Values.Difference(Other);
		Values.Includes(Other);
		Values.FilterByPredicate(1);
	}
}
/** @end */

/**
 * @begin virtual-property-block-does-not-compile
 * @summary Isolated compile-fail: removed virtual property syntax. C++ concatenates `get; set;` into StoredValue { ... } and expects bCompiled==false with "Virtual property syntax has been removed".
 */
class FAutoAccessorVirtualPropertyFailure
{
	int Stored = 3;
	int StoredValue { get; set; }
}
/** @end */

/**
 * @begin virtual-property-fails
 * @summary Isolated compile-fail: a virtual property get/set block on Health. C++ VirtualPropertyFails AssertFailsWithError "Virtual property syntax has been removed".
 */
class AActorPAVirtual : AActor
{
	int Health
	{
		get
		{
			return 100;
		}

		set
		{
		}
	}
}
/** @end */
