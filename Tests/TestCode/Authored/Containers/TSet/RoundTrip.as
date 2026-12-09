/**
 * @summary TSet C++ <-> AS round-trip tests via static UAngelscriptContainerTestLibrary across const&, out&, inout&, and return.
 * @topic Containers, TSet, GameHost, RoundTrip, UObject
 */

/**
 * @begin IntSetRoundTrip
 * @summary TSet<int32> round trip across out&, inout&, const&, and return.
 */
bool Verify_IntSetRoundTrip()
{
	TSet<int32> Values;
	UAngelscriptContainerTestLibrary::FillIntSet(Values, 3);
	if (Values.Num() != 3 || !Values.Contains(0) || !Values.Contains(1) || !Values.Contains(2))
	{
		return false;
	}

	UAngelscriptContainerTestLibrary::InsertIntSet(Values, 99);
	if (Values.Num() != 4 || !Values.Contains(99))
	{
		return false;
	}

	TSet<int32> Echo = UAngelscriptContainerTestLibrary::EchoIntSet(Values);
	return Echo.Num() == 4
		&& Echo.Contains(0)
		&& Echo.Contains(1)
		&& Echo.Contains(2)
		&& Echo.Contains(99);
}
/** @end */

/**
 * @begin StringSetRoundTrip
 * @summary TSet<FString> round trip across inout&, const&, and return.
 */
bool Verify_StringSetRoundTrip()
{
	TSet<FString> Values;
	Values.Add("alpha");
	UAngelscriptContainerTestLibrary::InsertStringSet(Values, "beta");
	if (Values.Num() != 2 || !Values.Contains("alpha") || !Values.Contains("beta"))
	{
		return false;
	}

	TSet<FString> Echo = UAngelscriptContainerTestLibrary::EchoStringSet(Values);
	return Echo.Num() == 2 && Echo.Contains("alpha") && Echo.Contains("beta");
}
/** @end */
