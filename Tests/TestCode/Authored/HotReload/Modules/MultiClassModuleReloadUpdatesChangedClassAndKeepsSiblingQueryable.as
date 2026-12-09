/**
 * @summary HotReload VersionPair Before. Multi-class module; A changes, B stays queryable.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Multi-class module; A changes, B stays queryable.
 */
// Oracle Before: AddedA absent on A; ValueB present on B.
// FixtureIsolated. Load Before then After in recorded order.

UCLASS()
class UFullReloadMultiClassA : UObject
{
	UPROPERTY()
	int ValueA;

	UFullReloadMultiClassA()
	{
		ValueA = 1;
	}
}

UCLASS()
class UFullReloadMultiClassB : UObject
{
	UPROPERTY()
	int ValueB;

	UFullReloadMultiClassB()
	{
		ValueB = 10;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Multi-class module; A changes, B stays queryable.
 */
// Oracle After: A exposes AddedA; B remains queryable with ValueB.
// FixtureIsolated. Load Before then After in recorded order.

UCLASS()
class UFullReloadMultiClassA : UObject
{
	UPROPERTY()
	int ValueA;

	UPROPERTY()
	int AddedA;

	UFullReloadMultiClassA()
	{
		ValueA = 2;
		AddedA = 3;
	}
}

UCLASS()
class UFullReloadMultiClassB : UObject
{
	UPROPERTY()
	int ValueB;

	UFullReloadMultiClassB()
	{
		ValueB = 10;
	}
}
/** @end */
