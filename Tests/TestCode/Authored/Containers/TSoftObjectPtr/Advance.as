/**
 * @summary Composite TSoftObjectPtr lifecycle sequence scenarios.
 * @topic Containers, TSoftObjectPtr, GameHost, Advance, UObject
 */

/**
 * @begin TSoftObjectPtrSequence
 * @summary Multi-step assign/reset cycles, pending-to-resolved swap, and path handoff.
 */
UCLASS()
class UTSoftObjectPtrSequenceObject : UObject
{
}

bool RepeatedAssignResetCyclesKeepStateCorrect()
{
	FSoftObjectPath FirstPath("/Game/AngelscriptTest/PackageA.AssetA");
	FSoftObjectPath SecondPath("/Game/AngelscriptTest/PackageB.AssetB");

	TSoftObjectPtr<UObject> Soft;

	Soft = FirstPath;
	if (Soft.ToSoftObjectPath() != FirstPath)
	{
		return false;
	}

	Soft.Reset();
	if (!Soft.IsNull())
	{
		return false;
	}

	Soft = SecondPath;
	if (Soft.ToSoftObjectPath() != SecondPath)
	{
		return false;
	}

	Soft.Reset();
	if (!Soft.IsNull())
	{
		return false;
	}

	Soft = FirstPath;
	return Soft.ToSoftObjectPath() == FirstPath;
}

bool PendingSwapsToResolvedWithoutReset()
{
	TSoftObjectPtr<UObject> Soft;
	Soft = FSoftObjectPath("/Game/AngelscriptTest/NotLoaded.Never");
	if (!Soft.IsPending())
	{
		return false;
	}

	UObject Target = NewObject(GetTransientPackage(), UTSoftObjectPtrSequenceObject::StaticClass(), FName("TSoftPtrSeq_Swap"), true);
	if (Target == nullptr)
	{
		return false;
	}

	Soft = Target;
	return Soft.IsValid() && Soft.Get() == Target && !Soft.IsPending();
}

bool ReadPathWithoutLoading(const TSoftObjectPtr<UObject>& Value)
{
	FSoftObjectPath Expected("/Game/AngelscriptTest/SomePackage.SomeAsset");
	return Value.ToSoftObjectPath() == Expected
		&& Value.GetAssetName() == "SomeAsset";
}

void PublishPendingPath(TSoftObjectPtr<UObject>& Result)
{
	Result = FSoftObjectPath("/Game/AngelscriptTest/NotLoaded.Never");
}

void ReplaceObjectWithPath(TSoftObjectPtr<UObject>& Value)
{
	Value = FSoftObjectPath("/Game/AngelscriptTest/NotLoaded.Never");
}

bool Verify_TSoftObjectPtrSequence()
{
	if (!RepeatedAssignResetCyclesKeepStateCorrect()) return false;
	if (!PendingSwapsToResolvedWithoutReset()) return false;

	TSoftObjectPtr<UObject> Canonical(FSoftObjectPath("/Game/AngelscriptTest/SomePackage.SomeAsset"));
	if (!ReadPathWithoutLoading(Canonical)) return false;

	TSoftObjectPtr<UObject> Pending;
	PublishPendingPath(Pending);
	if (!Pending.IsPending()) return false;

	UObject Live = NewObject(GetTransientPackage(), UTSoftObjectPtrSequenceObject::StaticClass(), FName("TSoftPtrSeq_Live"), true);
	if (Live == nullptr) return false;
	TSoftObjectPtr<UObject> Resolved = Live;
	ReplaceObjectWithPath(Resolved);
	return !Resolved.IsValid() && Resolved.IsPending();
}
/** @end */
