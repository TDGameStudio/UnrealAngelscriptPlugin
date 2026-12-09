/**
 * @summary A debugger marker probe whose getter reads a property declared only on the base class. The derived class must not redeclare Health, so the getter resolves the inherited property address.
 * @topic Debugger, GameHost, Positive
 */

/**
 * @begin InheritedGetterTracksBasePropertyAddress
 * @summary A debugger marker probe whose getter reads a property declared only on the base class. The derived class must not redeclare Health, so the getter resolves the inherited property address.
 */
UCLASS()
class ADebuggerValueBaseProbe : AActor
{
	UPROPERTY()
	int Health = 42;
}

UCLASS()
class ADebuggerValueDerivedProbe : ADebuggerValueBaseProbe
{
	/** Reads the property inherited from the base probe. */
	UFUNCTION()
	int GetHealth() const
	{
		return Health;
	}

	/** Observe that the inherited property keeps its default. */
	UFUNCTION()
	bool InheritedHealthDefaultsToFortyTwo()
	{
		return Health == 42;
	}

	/** Observe that the derived getter reads the base property. */
	UFUNCTION()
	bool DerivedGetterResolvesBaseProperty()
	{
		if (GetHealth() != 42)
		{
			return false;
		}

		return Health == 42;
	}

	/** Observe that writing the inherited property is visible to the getter. */
	UFUNCTION()
	bool InheritedHealthWriteIsVisibleToGetter()
	{
		Health = 0;
		return GetHealth() == 0;
	}
}
/** @end */
