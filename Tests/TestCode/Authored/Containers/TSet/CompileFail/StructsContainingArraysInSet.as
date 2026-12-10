/**
 * @summary TSet of a script USTRUCT without native hash specialization is rejected at compile time.
 * @topic Containers, TSet, GameTest, CompileFail
 */

/**
 * @begin StructsContainingArraysInSet
 * @summary TSet<FSetPayload> where FSetPayload is a script USTRUCT fails specialization.
 */
USTRUCT()
struct FSetPayload
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;

	UPROPERTY()
	TArray<int> Values;

	bool opEquals(const FSetPayload& Other) const
	{
		return Score == Other.Score;
	}
}

bool StructsContainingArraysInSet()
{
	FSetPayload First;
	First.Score = 1;
	TSet<FSetPayload> Payloads;
	Payloads.Add(First);
	return Payloads.Num() == 1;
}
/** @end */
