/**
 * @summary Composite TObjectPtr lifecycle sequence scenarios.
 * @topic Containers, TObjectPtr, GameTest, Advance, UObject
 */

/**
 * @begin TObjectPtrSequence
 * @summary Multi-step assign/clear cycles, latest-assign, and publish/withdraw handoff.
 */
UCLASS()
class UTObjectPtrSequenceObject : UObject
{
}

bool RepeatedAssignClearCyclesKeepStateCorrect()
{
	UObject First = NewObject(GetTransientPackage(), UTObjectPtrSequenceObject::StaticClass(), FName("TObjPtrSeq_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTObjectPtrSequenceObject::StaticClass(), FName("TObjPtrSeq_1"), true);
	UObject Third = NewObject(GetTransientPackage(), UTObjectPtrSequenceObject::StaticClass(), FName("TObjPtrSeq_2"), true);
	if (First == nullptr || Second == nullptr || Third == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;

	Ptr = First;
	if (Ptr.Get() != First)
	{
		return false;
	}

	Ptr = nullptr;
	if (Ptr.Get() != nullptr)
	{
		return false;
	}

	Ptr = Second;
	if (Ptr.Get() != Second)
	{
		return false;
	}

	Ptr = nullptr;
	if (Ptr.Get() != nullptr)
	{
		return false;
	}

	Ptr = Third;
	return Ptr.Get() == Third;
}

bool LatestAssignWins()
{
	UObject First = NewObject(GetTransientPackage(), UTObjectPtrSequenceObject::StaticClass(), FName("TObjPtrSeq_Slot0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTObjectPtrSequenceObject::StaticClass(), FName("TObjPtrSeq_Slot1"), true);
	UObject Third = NewObject(GetTransientPackage(), UTObjectPtrSequenceObject::StaticClass(), FName("TObjPtrSeq_Slot2"), true);
	if (First == nullptr || Second == nullptr || Third == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;
	Ptr = First;
	Ptr = Second;
	Ptr = Third;
	return Ptr.Get() == Third && Ptr.Get() != First;
}

bool ReadAndConvertBack(const TObjectPtr<UObject>& Value)
{
	UObject Resolved = Value;
	return Resolved != nullptr;
}

void PublishNewObject(TObjectPtr<UObject>& Result)
{
	Result = NewObject(GetTransientPackage(), UTObjectPtrSequenceObject::StaticClass(), FName("TObjPtrSeq_Publish"), true);
}

void WithdrawPublishedObject(TObjectPtr<UObject>& Value)
{
	Value = nullptr;
}

bool Verify_TObjectPtrSequence()
{
	if (!RepeatedAssignClearCyclesKeepStateCorrect()) return false;
	if (!LatestAssignWins()) return false;

	TObjectPtr<UObject> Published;
	PublishNewObject(Published);
	if (!ReadAndConvertBack(Published)) return false;

	WithdrawPublishedObject(Published);
	return Published.Get() == nullptr;
}
/** @end */
