/**
 * @summary Extended FGuid host API coverage.
 * @topic Unreal, CoreStructs, TimeAndGuid, GameTest, JIT
 */

/**
 * @begin guid-new-and-invalidate
 * @summary Verify FGuid::NewGuid produces a valid unique GUID and Invalidate clears it.
 */
bool TestGuidNewAndInvalidate()
{
	FGuid A = FGuid::NewGuid();
	FGuid B = FGuid::NewGuid();
	bool bDistinct = A.IsValid() && B.IsValid() && A != B;
	A.Invalidate();
	return bDistinct && !A.IsValid();
}
/** @end */

/**
 * @begin guid-parse-roundtrip
 * @summary Verify FGuid ToString and Parse round-trip.
 */
bool TestGuidParseRoundTrip()
{
	FGuid Orig = FGuid::NewGuid();
	FString Text = Orig.ToString();
	FGuid Parsed;
	bool bParsed = FGuid::Parse(Text, Parsed);
	return bParsed && Parsed == Orig;
}
/** @end */
