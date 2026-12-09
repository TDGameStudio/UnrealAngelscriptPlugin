/**
 * @summary Composite TWeakObjectPtr lifecycle sequence scenarios.
 * @topic Containers, TWeakObjectPtr, GameHost, Advance, UObject
 */

/**
 * @begin TWeakObjectPtrSequence
 * @summary Multi-step assign/clear cycles, latest-assign, and publish/withdraw handoff.
 */
UCLASS()
class UTWeakObjectPtrSequenceObject : UObject
{
}

bool RepeatedAssignClearCyclesKeepStateCorrect()
{
	UObject First = NewObject(GetTransientPackage(), UTWeakObjectPtrSequenceObject::StaticClass(), FName("TWeakObjSeq_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTWeakObjectPtrSequenceObject::StaticClass(), FName("TWeakObjSeq_1"), true);
	UObject Third = NewObject(GetTransientPackage(), UTWeakObjectPtrSequenceObject::StaticClass(), FName("TWeakObjSeq_2"), true);
	if (First == nullptr || Second == nullptr || Third == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;

	Weak = First;
	if (!Weak.IsValid() || Weak.Get() != First)
	{
		return false;
	}

	Weak = nullptr;
	if (Weak.IsValid() || !Weak.IsExplicitlyNull())
	{
		return false;
	}

	Weak = Second;
	if (!Weak.IsValid() || Weak.Get() != Second)
	{
		return false;
	}

	Weak = nullptr;
	if (Weak.IsValid())
	{
		return false;
	}

	Weak = Third;
	return Weak.IsValid() && Weak.Get() == Third;
}

bool LatestAssignWins()
{
	UObject First = NewObject(GetTransientPackage(), UTWeakObjectPtrSequenceObject::StaticClass(), FName("TWeakObjSeq_Slot0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTWeakObjectPtrSequenceObject::StaticClass(), FName("TWeakObjSeq_Slot1"), true);
	UObject Third = NewObject(GetTransientPackage(), UTWeakObjectPtrSequenceObject::StaticClass(), FName("TWeakObjSeq_Slot2"), true);
	if (First == nullptr || Second == nullptr || Third == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;
	Weak = First;
	Weak = Second;
	Weak = Third;
	return Weak.IsValid() && Weak.Get() == Third && Weak.Get() != First;
}

bool ReadAndConvertBack(const TWeakObjectPtr<UObject>& Value)
{
	if (!Value.IsValid())
	{
		return false;
	}

	UObject Resolved = Value.Get();
	return Resolved != nullptr;
}

void PublishNewObject(TWeakObjectPtr<UObject>& Result)
{
	Result = NewObject(GetTransientPackage(), UTWeakObjectPtrSequenceObject::StaticClass(), FName("TWeakObjSeq_Publish"), true);
}

void WithdrawPublishedObject(TWeakObjectPtr<UObject>& Value)
{
	Value = nullptr;
}

bool Verify_TWeakObjectPtrSequence()
{
	if (!RepeatedAssignClearCyclesKeepStateCorrect()) return false;
	if (!LatestAssignWins()) return false;

	TWeakObjectPtr<UObject> Published;
	PublishNewObject(Published);
	if (!ReadAndConvertBack(Published)) return false;

	WithdrawPublishedObject(Published);
	return !Published.IsValid() && Published.IsExplicitlyNull();
}
/** @end */
