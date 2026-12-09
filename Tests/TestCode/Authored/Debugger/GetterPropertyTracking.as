/**
 * @summary A debugger marker probe whose getter resolves the Health property address. The debug session reads Health through reflection and compares it against what the getter reports.
 * @topic Debugger, GameHost, Positive
 */

/**
 * @begin GetterPropertyTracking
 * @summary A debugger marker probe whose getter resolves the Health property address. The debug session reads Health through reflection and compares it against what the getter reports.
 */
UCLASS()
class ADebuggerValueGetterProbe : AActor
{
	UPROPERTY()
	int Health = 42;

	/** Reads the tracked property without modifying it. */
	UFUNCTION()
	int GetHealth() const
	{
		return Health;
	}

	/** Observe the nominal property value the debug session expects. */
	UFUNCTION()
	bool HealthDefaultsToFortyTwo()
	{
		return Health == 42;
	}

	/** Observe that the getter resolves to the property value. */
	UFUNCTION()
	bool GetHealthResolvesPropertyAddress()
	{
		if (GetHealth() != 42)
		{
			return false;
		}

		return Health == 42;
	}

	/** Observe the zero boundary that would mark a different probe. */
	UFUNCTION()
	bool HealthZeroBoundaryIsDistinct()
	{
		Health = 0;
		return GetHealth() == 0;
	}
}
/** @end */
