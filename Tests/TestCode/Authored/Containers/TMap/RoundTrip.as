/**
 * @summary TMap C++ <-> AS round-trip tests via static UAngelscriptContainerTestLibrary across const&, out&, inout&, and return.
 * @topic Containers, TMap, GameTest, RoundTrip, UObject
 */

/**
 * @begin IntStringMapRoundTrip
 * @summary TMap<int32, FString> round trip across out&, inout&, const&, and return.
 */
bool Verify_IntStringMapRoundTrip()
{
	TMap<int32, FString> Values;
	UAngelscriptContainerTestLibrary::FillIntStringMap(Values, 3);
	if (Values.Num() != 3 || Values[0] != "Value_0" || Values[1] != "Value_1" || Values[2] != "Value_2")
	{
		return false;
	}

	UAngelscriptContainerTestLibrary::InsertIntStringMap(Values, 99, "NinetyNine");
	if (Values.Num() != 4 || !Values.Contains(99) || Values[99] != "NinetyNine")
	{
		return false;
	}

	TMap<int32, FString> Echo = UAngelscriptContainerTestLibrary::EchoIntStringMap(Values);
	return Echo.Num() == 4
		&& Echo[0] == "Value_0"
		&& Echo[2] == "Value_2"
		&& Echo[99] == "NinetyNine";
}
/** @end */

/**
 * @begin NameIntMapRoundTrip
 * @summary TMap<FName, int32> round trip across const& and return.
 */
bool Verify_NameIntMapRoundTrip()
{
	TMap<FName, int32> Values;
	Values.Add(FName("Alpha"), 10);
	Values.Add(FName("Beta"), 20);
	Values.Add(FName("Gamma"), 30);

	TMap<FName, int32> Echo = UAngelscriptContainerTestLibrary::EchoNameIntMap(Values);
	if (Echo.Num() != 3 || Echo[FName("Alpha")] != 10 || Echo[FName("Gamma")] != 30)
	{
		return false;
	}

	return UAngelscriptContainerTestLibrary::SumNameIntMap(Echo) == 60;
}
/** @end */
