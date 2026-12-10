/**
 * @summary Verify native UE GameplayTags module APIs through UBlueprintGameplayTagLibrary without AngelscriptGameplayTags plugin mixins.
 * @topic Unreal, NavigationAndAI, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin native-gameplay-tag-validity-and-matching
 * @summary Verify UBlueprintGameplayTagLibrary tag validity, name inspection, equality, matching, literal construction, and debug string formatting.
 */
int VerifyGroup()
{
	FGameplayTag EmptyA;
	FGameplayTag EmptyB;

	if (UBlueprintGameplayTagLibrary::IsGameplayTagValid(EmptyA))
	{
		return 1;
	}
	if (UBlueprintGameplayTagLibrary::GetTagName(EmptyA) != NAME_None)
	{
		return 2;
	}
	if (!UBlueprintGameplayTagLibrary::EqualEqual_GameplayTag(EmptyA, EmptyB))
	{
		return 3;
	}
	if (UBlueprintGameplayTagLibrary::NotEqual_GameplayTag(EmptyA, EmptyB))
	{
		return 4;
	}

	FGameplayTag LiteralTag = UBlueprintGameplayTagLibrary::MakeLiteralGameplayTag(EmptyA);
	if (UBlueprintGameplayTagLibrary::IsGameplayTagValid(LiteralTag))
	{
		return 5;
	}

	if (UBlueprintGameplayTagLibrary::MatchesTag(EmptyA, EmptyB, true))
	{
		return 6;
	}

	FGameplayTagContainer EmptyContainer;
	if (UBlueprintGameplayTagLibrary::MatchesAnyTags(EmptyA, EmptyContainer, false))
	{
		return 7;
	}

	FString TagDebug = UBlueprintGameplayTagLibrary::GetDebugStringFromGameplayTag(EmptyA);
	if (TagDebug != "None" && !TagDebug.IsEmpty())
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin native-gameplay-tag-container-operations
 * @summary Verify UBlueprintGameplayTagLibrary container creation, breaking, counting, filtering, appending, equality, and debug strings.
 */
int VerifyGroup()
{
	FGameplayTag EmptyTag;
	TArray<FGameplayTag> TagArray;

	FGameplayTagContainer FromArray = UBlueprintGameplayTagLibrary::MakeGameplayTagContainerFromArray(TagArray);
	if (UBlueprintGameplayTagLibrary::GetNumGameplayTagsInContainer(FromArray) != 0)
	{
		return 1;
	}

	FGameplayTagContainer FromSingle = UBlueprintGameplayTagLibrary::MakeGameplayTagContainerFromTag(EmptyTag);
	if (UBlueprintGameplayTagLibrary::GetNumGameplayTagsInContainer(FromSingle) != 0)
	{
		return 2;
	}

	FGameplayTagContainer LiteralContainer = UBlueprintGameplayTagLibrary::MakeLiteralGameplayTagContainer(FromArray);
	if (!UBlueprintGameplayTagLibrary::EqualEqual_GameplayTagContainer(FromArray, LiteralContainer))
	{
		return 3;
	}
	if (UBlueprintGameplayTagLibrary::NotEqual_GameplayTagContainer(FromArray, LiteralContainer))
	{
		return 4;
	}

	UBlueprintGameplayTagLibrary::AddGameplayTag(LiteralContainer, EmptyTag);
	if (UBlueprintGameplayTagLibrary::RemoveGameplayTag(LiteralContainer, EmptyTag))
	{
		return 5;
	}

	UBlueprintGameplayTagLibrary::AppendGameplayTagContainers(LiteralContainer, FromSingle);
	if (UBlueprintGameplayTagLibrary::HasTag(LiteralContainer, EmptyTag, false))
	{
		return 6;
	}
	if (UBlueprintGameplayTagLibrary::HasAnyTags(LiteralContainer, FromSingle, false))
	{
		return 7;
	}
	if (!UBlueprintGameplayTagLibrary::HasAllTags(LiteralContainer, FromSingle, false))
	{
		return 8;
	}

	FGameplayTagContainer Filtered = UBlueprintGameplayTagLibrary::Filter(LiteralContainer, FromSingle, true);
	if (UBlueprintGameplayTagLibrary::GetNumGameplayTagsInContainer(Filtered) != 0)
	{
		return 9;
	}

	TArray<FGameplayTag> BrokenTags;
	UBlueprintGameplayTagLibrary::BreakGameplayTagContainer(LiteralContainer, BrokenTags);
	if (BrokenTags.Num() != 0)
	{
		return 10;
	}

	FString ContainerDebug = UBlueprintGameplayTagLibrary::GetDebugStringFromGameplayTagContainer(LiteralContainer);
	if (!ContainerDebug.IsEmpty())
	{
		return 11;
	}

	return 0;
}
/** @end */

/**
 * @begin native-gameplay-tag-queries
 * @summary Verify UBlueprintGameplayTagLibrary tag query construction, emptiness checks, and container evaluation.
 */
int VerifyGroup()
{
	FGameplayTagQuery DefaultQuery;
	if (!UBlueprintGameplayTagLibrary::IsTagQueryEmpty(DefaultQuery))
	{
		return 1;
	}

	FGameplayTagQuery CopyQuery = UBlueprintGameplayTagLibrary::MakeGameplayTagQuery(DefaultQuery);
	if (!UBlueprintGameplayTagLibrary::IsTagQueryEmpty(CopyQuery))
	{
		return 2;
	}

	FGameplayTagContainer EmptyContainer;
	FGameplayTagQuery MatchAny = UBlueprintGameplayTagLibrary::MakeGameplayTagQuery_MatchAnyTags(EmptyContainer);
	if (UBlueprintGameplayTagLibrary::DoesContainerMatchTagQuery(EmptyContainer, MatchAny))
	{
		return 3;
	}

	FGameplayTagQuery MatchAll = UBlueprintGameplayTagLibrary::MakeGameplayTagQuery_MatchAllTags(EmptyContainer);
	if (!UBlueprintGameplayTagLibrary::DoesContainerMatchTagQuery(EmptyContainer, MatchAll))
	{
		return 4;
	}

	FGameplayTagQuery MatchNo = UBlueprintGameplayTagLibrary::MakeGameplayTagQuery_MatchNoTags(EmptyContainer);
	if (!UBlueprintGameplayTagLibrary::DoesContainerMatchTagQuery(EmptyContainer, MatchNo))
	{
		return 5;
	}

	return 0;
}
/** @end */
