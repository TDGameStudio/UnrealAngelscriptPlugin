/**
 * @summary World streaming access and null guards.
 * @topic Unreal, World, GameTest
 */

/**
 * @begin world-streaming-access
 * @summary Streaming-level access through a UWorld: the level count, their order, and each level's editor visibility. The check is reported as a bitmask rather than a single boolean, so a caller can tell which expectation failed —.
 * @topic Deferred
 */
namespace AccessTest
{
	/*
	 * Compare the world's streaming levels against the injected baselines and
	 * report each mismatch as its own bit.
	 */
	int VerifyWorldStreamingAccess(
		UWorld World,
		ULevelStreaming FirstLevel,
		ULevelStreaming SecondLevel,
		int LevelCount,
		bool FirstVisible,
		bool SecondVisible)
	{
		int MismatchMask = 0;

		if (World.GetStreamingLevels().Num() != LevelCount)
		{
			MismatchMask |= 1;
		}
		if (World.GetStreamingLevels().Num() <= 0 || World.GetStreamingLevels()[0] != FirstLevel)
		{
			MismatchMask |= 2;
		}
		if (World.GetStreamingLevels().Num() <= 1 || World.GetStreamingLevels()[1] != SecondLevel)
		{
			MismatchMask |= 4;
		}
		if (FirstLevel.GetShouldBeVisibleInEditor() != FirstVisible)
		{
			MismatchMask |= 8;
		}
		if (SecondLevel.GetShouldBeVisibleInEditor() != SecondVisible)
		{
			MismatchMask |= 16;
		}

		return MismatchMask;
	}

	/*
	 * Observe the nominal case: count, order, and both visibility flags all
	 * match the injected baselines.
	 */
	UFUNCTION()
	int WorldStreamingAccessMatchesBaselines(
		UWorld World,
		ULevelStreaming FirstLevel,
		ULevelStreaming SecondLevel,
		int LevelCount,
		bool FirstVisible,
		bool SecondVisible)
	{
		if (World == nullptr || FirstLevel == nullptr || SecondLevel == nullptr)
		{
			throw("TS-LANG-0293 setup: required World or streaming levels are null");
		}
		return VerifyWorldStreamingAccess(World, FirstLevel, SecondLevel, LevelCount, FirstVisible, SecondVisible);
	}

	/*
	 * Observe the empty-count boundary: expecting zero levels makes the count
	 * check fail against a world that has two.
	 */
	UFUNCTION()
	int WorldStreamingAccessEmptyCount(
		UWorld World,
		ULevelStreaming FirstLevel,
		ULevelStreaming SecondLevel,
		bool FirstVisible,
		bool SecondVisible)
	{
		if (World == nullptr || FirstLevel == nullptr || SecondLevel == nullptr)
		{
			throw("TS-LANG-0293 setup: required World or streaming levels are null");
		}
		return VerifyWorldStreamingAccess(World, FirstLevel, SecondLevel, 0, FirstVisible, SecondVisible);
	}

	/*
	 * Observe the swapped-order boundary: passing the two levels in reverse
	 * makes both identity checks fail.
	 */
	UFUNCTION()
	int WorldStreamingAccessSwappedOrder(
		UWorld World,
		ULevelStreaming FirstLevel,
		ULevelStreaming SecondLevel,
		int LevelCount,
		bool FirstVisible,
		bool SecondVisible)
	{
		if (World == nullptr || FirstLevel == nullptr || SecondLevel == nullptr)
		{
			throw("TS-LANG-0293 setup: required World or streaming levels are null");
		}
		return VerifyWorldStreamingAccess(World, SecondLevel, FirstLevel, LevelCount, SecondVisible, FirstVisible);
	}
}
/** @end */

/**
 * @begin world-streaming-null-guards
 * @summary World streaming getters compiled for both valid and null receivers: the C++ runner passes a valid world and level to the observers and separately exercises the null path, which throws at runtime rather than failing to.
 * @topic Deferred
 */
namespace StreamingTest
{
	// Counts a world's streaming levels.
	int GetStreamingLevelCount(UWorld World)
	{
		return World.GetStreamingLevels().Num();
	}

	// Reports a level's editor visibility.
	bool GetLevelVisibleInEditor(ULevelStreaming Level)
	{
		return Level.GetShouldBeVisibleInEditor();
	}

	// Observe the streaming count on a valid world.
	UFUNCTION()
	int GetStreamingLevelCountValid(UWorld World)
	{
		return GetStreamingLevelCount(World);
	}

	// Observe the editor visibility on a valid level.
	UFUNCTION()
	bool GetLevelVisibleInEditorValid(ULevelStreaming Level)
	{
		return GetLevelVisibleInEditor(Level);
	}
}
/** @end */
