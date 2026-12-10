/**
 * @summary TWeakObjectPtr Angelscript-native const&, inout&, and return round-trip tests.
 * @topic Containers, TWeakObjectPtr, GameTest, RoundTrip, UObject
 */

/**
 * @begin WeakObjectPtrRoundTrip
 * @summary TWeakObjectPtr live and null round-trip across const&, inout&, and return directions.
 */
UCLASS()
class UTWeakObjectPtrRoundTripObject : UObject
{
}

TWeakObjectPtr<UObject> EchoWeakObjectPtrLocal(const TWeakObjectPtr<UObject>& Value)
{
	return Value;
}

void ClearWeakObjectPtrLocal(TWeakObjectPtr<UObject>& Value)
{
	Value = nullptr;
}

bool Verify_WeakObjectPtrRoundTrip()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrRoundTripObject::StaticClass(), FName("TWeakObjRT_Target"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak = Target;
	TWeakObjectPtr<UObject> Echoed = EchoWeakObjectPtrLocal(Weak);
	if (!Echoed.IsValid() || Echoed.Get() != Target)
	{
		return false;
	}

	ClearWeakObjectPtrLocal(Echoed);
	if (Echoed.IsValid() || !Echoed.IsExplicitlyNull())
	{
		return false;
	}

	TWeakObjectPtr<UObject> NullWeak;
	TWeakObjectPtr<UObject> EchoNull = EchoWeakObjectPtrLocal(NullWeak);
	return !EchoNull.IsValid() && EchoNull.IsExplicitlyNull();
}
/** @end */
