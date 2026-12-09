/**
 * @summary HotReload VersionPair Before. ModuleRecordTracking Module A.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. ModuleRecordTracking Module A.
 */
UCLASS()
class UTrackedObjectA : UObject
{
	UPROPERTY()
	int ValueA;

	UTrackedObjectA()
	{
		ValueA = 10;
	}

	/** Returns the value a. */
	UFUNCTION()
	int GetValueA()
	{
		return ValueA;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. ModuleRecordTracking Module B.
 */
UCLASS()
class UTrackedObjectB : UObject
{
	UPROPERTY()
	int ValueB;

	UTrackedObjectB()
	{
		ValueB = 20;
	}

	/** Returns the value b. */
	UFUNCTION()
	int GetValueB()
	{
		return ValueB;
	}
}
/** @end */
