/**
 * @summary Composite TSubclassOf lifecycle sequence scenarios.
 * @topic Containers, TSubclassOf, GameHost, Advance, UObject
 */

/**
 * @begin TSubclassOfSequence
 * @summary Multi-step set/clear cycles, factory reconfiguration, and hierarchy narrowing.
 */
UCLASS()
class UTSubclassOfSequenceBase : UObject
{
}

UCLASS()
class UTSubclassOfSequenceDerived : UTSubclassOfSequenceBase
{
}

bool RepeatedSetClearCyclesKeepStateCorrect()
{
	UClass Base = UTSubclassOfSequenceBase::StaticClass();
	UClass Derived = UTSubclassOfSequenceDerived::StaticClass();

	TSubclassOf<UObject> Class;

	Class = Base;
	if (!Class.IsValid() || Class.Get() != Base)
	{
		return false;
	}

	Class = nullptr;
	if (Class.IsValid())
	{
		return false;
	}

	Class = Derived;
	if (!Class.IsValid() || Class.Get() != Derived)
	{
		return false;
	}

	Class = nullptr;
	if (Class.IsValid())
	{
		return false;
	}

	Class = Base;
	return Class.IsValid() && Class.Get() == Base;
}

bool LatestAssignConfiguresFactory()
{
	TSubclassOf<UObject> Class;
	Class = UTSubclassOfSequenceBase::StaticClass();
	Class = UTSubclassOfSequenceDerived::StaticClass();
	if (Class.Get() != UTSubclassOfSequenceDerived::StaticClass())
	{
		return false;
	}

	UObject Produced = NewObject(GetTransientPackage(), Class, FName("TSubclassSeq_Produced"), true);
	return Produced != nullptr
		&& Cast<UTSubclassOfSequenceDerived>(Produced) != nullptr;
}

bool ReadAndQueryHierarchy(const TSubclassOf<UObject>& Value)
{
	return Value.IsValid()
		&& Value.IsChildOf(UTSubclassOfSequenceBase::StaticClass());
}

void PublishDerivedClass(TSubclassOf<UObject>& Result)
{
	Result = UTSubclassOfSequenceDerived::StaticClass();
}

void NarrowToDerivedClass(TSubclassOf<UObject>& Value)
{
	Value = UTSubclassOfSequenceDerived::StaticClass();
}

bool Verify_TSubclassOfSequence()
{
	if (!RepeatedSetClearCyclesKeepStateCorrect()) return false;
	if (!LatestAssignConfiguresFactory()) return false;

	TSubclassOf<UObject> Published;
	PublishDerivedClass(Published);
	if (!ReadAndQueryHierarchy(Published)) return false;

	TSubclassOf<UObject> Narrowed = UTSubclassOfSequenceBase::StaticClass();
	NarrowToDerivedClass(Narrowed);
	return Narrowed.Get() == UTSubclassOfSequenceDerived::StaticClass()
		&& ReadAndQueryHierarchy(Narrowed);
}
/** @end */
