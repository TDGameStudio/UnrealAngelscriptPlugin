/**
 * @summary HotReload VersionPair Before. Namespace Square dispatch V1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Namespace Square dispatch V1.
 */
namespace HotReloadNamespaceFunctionBasic
{
	/** Square: exercises the square behaviour. */
	int Square(int X)
	{
		return X * X;
	}
}

UCLASS()
class UHotReloadNamespaceFunctionBasicCarrier : UObject
{
	/** Computes the square and returns the result. */
	UFUNCTION()
	int ComputeSquare(int X)
	{
		return HotReloadNamespaceFunctionBasic::Square(X);
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Namespace Square dispatch V2.
 */
namespace HotReloadNamespaceFunctionBasic
{
	/** Square: exercises the square behaviour. */
	int Square(int X)
	{
		return X * X + 1;
	}
}

UCLASS()
class UHotReloadNamespaceFunctionBasicCarrier : UObject
{
	/** Computes the square and returns the result. */
	UFUNCTION()
	int ComputeSquare(int X)
	{
		return HotReloadNamespaceFunctionBasic::Square(X);
	}
}
/** @end */
