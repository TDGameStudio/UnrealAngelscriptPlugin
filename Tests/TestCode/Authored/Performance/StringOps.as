/**
 * @version v1
 * @summary Benchmark 5: FString concatenation, Len, ToUpper, and equality checks.
 * @topic Performance
 *
 * StringOps // Benchmark 5: FString concatenation, Len, ToUpper, and equality checks.
 */
/**
 * @begin StringOps
 * @summary Benchmark 5: FString concatenation, Len, ToUpper, and equality checks.
 * @topic Performance
 */
int32 Perf_StringOps(int32 N)
{
	FString Base = "alpha";
	FString Suffix = "_beta";
	int32 TotalLen = 0;
	for (int32 i = 0; i < N; ++i)
	{
		FString Combined = Base + Suffix;
		FString Upper = Combined.ToUpper();
		TotalLen += Upper.Len();
		if (Combined == "alpha_beta")
		{
			TotalLen += 1;
		}
	}
	return TotalLen;
}
/** @end */
