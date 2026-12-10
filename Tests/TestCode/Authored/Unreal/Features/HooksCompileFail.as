/**
 * @summary UCLASS hook forms that do not compile.
 * @topic Unreal, Features, GameTest, CompileFail
 */

/**
 * @begin duplicate-class-name-first-batch-file
 * @summary The first file of the conflicting hot-reload batch. On its own this class compiles and returns its value; the C++ diagnostic fires only when the file is batched with the seed that already published UDuplicateCarrier.
 * @topic Deferred
 */
UCLASS()
class UDuplicateCarrier : UObject
{
	// Reports the hot-reload batch value.
	UFUNCTION()
	int GetHotReloadValue()
	{
		return 2;
	}

	// Observe the value this file reports when compiled alone.
	UFUNCTION()
	bool FirstBatchFileReportsValue()
	{
		return GetHotReloadValue() == 2;
	}
}
/** @end */

/**
 * @begin duplicate-class-name-second-batch-file
 * @summary The second file of the conflicting hot-reload batch. Isolated, this empty carrier would compile; C++ fails the batch because the first module already published UDuplicateCarrier. Keep the class body empty — adding.
 * @topic Deferred
 */
UCLASS()
class UDuplicateCarrier : UObject
{
}
/** @end */

/**
 * @begin duplicate-class-name-seed-carrier
 * @summary The seed file of the hot-reload duplicate-class case. It compiles and publishes UDuplicateCarrier; the conflict C++ reports only arises later, when the batch adds another module declaring the same class name.
 * @topic Deferred
 */
UCLASS()
class UDuplicateCarrier : UObject
{
	// Reports the seed value.
	UFUNCTION()
	int GetSeedValue()
	{
		return 1;
	}

	// Observe that the seeded carrier publishes and returns 1.
	UFUNCTION()
	bool SeedCarrierReportsValue()
	{
		return GetSeedValue() == 1;
	}
}
/** @end */
