/**
 * @summary TArray C++ <-> AS round-trip tests via static UAngelscriptContainerTestLibrary across const&, out&, inout&, and return.
 * @topic Containers, TArray, GameHost, RoundTrip, UObject
 */

/**
 * @begin IntArrayRoundTrip
 * @summary TArray<int32> round trip across out&, inout&, const&, and return.
 */
bool Verify_IntArrayRoundTrip()
{
	TArray<int32> Values;
	UAngelscriptContainerTestLibrary::FillIntArray(Values, 3);
	if (Values.Num() != 3 || Values[0] != 0 || Values[1] != 1 || Values[2] != 2)
	{
		return false;
	}

	UAngelscriptContainerTestLibrary::AppendIntArray(Values, 99);
	if (Values.Num() != 4 || Values[3] != 99)
	{
		return false;
	}

	TArray<int32> Echo = UAngelscriptContainerTestLibrary::EchoIntArray(Values);
	if (Echo.Num() != 4 || Echo[0] != 0 || Echo[3] != 99)
	{
		return false;
	}

	return UAngelscriptContainerTestLibrary::SumIntArray(Echo) == 102;
}
/** @end */

/**
 * @begin StringArrayRoundTrip
 * @summary TArray<FString> round trip across inout&, const&, and return.
 */
bool Verify_StringArrayRoundTrip()
{
	TArray<FString> Values;
	Values.Add("alpha");
	UAngelscriptContainerTestLibrary::AppendStringArray(Values, "beta");
	if (Values.Num() != 2 || Values[0] != "alpha" || Values[1] != "beta")
	{
		return false;
	}

	TArray<FString> Echo = UAngelscriptContainerTestLibrary::EchoStringArray(Values);
	return Echo.Num() == 2 && Echo[0] == "alpha" && Echo[1] == "beta";
}
/** @end */

/**
 * @begin ColorArrayRoundTrip
 * @summary TArray<FLinearColor> round trip across out&, const&, and return.
 */
bool Verify_ColorArrayRoundTrip()
{
	TArray<FLinearColor> Values;
	UAngelscriptContainerTestLibrary::FillColorArray(Values, 3);
	if (Values.Num() != 3)
	{
		return false;
	}

	TArray<FLinearColor> Echo = UAngelscriptContainerTestLibrary::EchoColorArray(Values);
	if (Echo.Num() != 3 || !Echo[0].Equals(Values[0], 0.001f) || !Echo[2].Equals(Values[2], 0.001f))
	{
		return false;
	}

	FLinearColor Sum = UAngelscriptContainerTestLibrary::SumColorArray(Echo);
	FLinearColor Expected = Values[0] + Values[1] + Values[2];
	return Sum.Equals(Expected, 0.001f);
}
/** @end */

/**
 * @begin RotatorArrayRoundTrip
 * @summary TArray<FRotator> round trip across out&, const&, and return.
 */
bool Verify_RotatorArrayRoundTrip()
{
	TArray<FRotator> Values;
	UAngelscriptContainerTestLibrary::FillRotatorArray(Values, 2);
	if (Values.Num() != 2)
	{
		return false;
	}

	TArray<FRotator> Echo = UAngelscriptContainerTestLibrary::EchoRotatorArray(Values);
	return Echo.Num() == 2
		&& Echo[0].Equals(Values[0], 0.001f)
		&& Echo[1].Equals(Values[1], 0.001f);
}
/** @end */

/**
 * @begin TransformArrayRoundTrip
 * @summary TArray<FTransform> round trip across out&, const&, and return.
 */
bool Verify_TransformArrayRoundTrip()
{
	TArray<FTransform> Values;
	UAngelscriptContainerTestLibrary::FillTransformArray(Values, 2);
	if (Values.Num() != 2)
	{
		return false;
	}

	TArray<FTransform> Echo = UAngelscriptContainerTestLibrary::EchoTransformArray(Values);
	return Echo.Num() == 2
		&& Echo[0].GetLocation().Equals(Values[0].GetLocation(), 0.001f)
		&& Echo[1].GetLocation().Equals(Values[1].GetLocation(), 0.001f);
}
/** @end */

/**
 * @begin ObjectArrayRoundTrip
 * @summary TArray<UObject> round trip across inout&, const&, and return.
 */
UCLASS()
class UTArrayRoundTripItem : UObject
{
	UPROPERTY()
	int32 Tag = 0;
}

bool Verify_ObjectArrayRoundTrip()
{
	UTArrayRoundTripItem First = Cast<UTArrayRoundTripItem>(NewObject(nullptr, UTArrayRoundTripItem::StaticClass()));
	UTArrayRoundTripItem Second = Cast<UTArrayRoundTripItem>(NewObject(nullptr, UTArrayRoundTripItem::StaticClass()));
	First.Tag = 11;
	Second.Tag = 22;

	TArray<UObject> Values;
	Values.Add(First);
	UAngelscriptContainerTestLibrary::AppendObjectArray(Values, Second);
	if (Values.Num() != 2)
	{
		return false;
	}

	TArray<UObject> Echo = UAngelscriptContainerTestLibrary::EchoObjectArray(Values);
	return Echo.Num() == 2 && Echo[0] == First && Echo[1] == Second;
}
/** @end */
