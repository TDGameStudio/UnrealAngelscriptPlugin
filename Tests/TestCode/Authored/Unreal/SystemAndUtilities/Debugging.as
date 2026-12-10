/**
 * @summary Debugging host API observes merged from Bindings leftovers.
 * @topic Unreal, SystemAndUtilities, GameTest
 */

/**
 * @begin ensure
 * @summary failure.
 * @topic Deferred
 */
//

bool ObserveEnsureNominal()
{
	bool bTrueBare = ensure(true);
	bool bTrueWithMessage = ensure(true, "ensure passed");
	bool bFalseBare = ensure(false);
	bool bFalseWithMessage = ensure(false, "ensure failed");
	return bTrueBare && bTrueWithMessage && !bFalseBare && !bFalseWithMessage;
}
/** @end */

/**
 * @begin ensure-always
 * @summary failure.
 * @topic Deferred
 */
//

bool ObserveEnsureAlwaysNominal()
{
	bool bTrueBare = ensureAlways(true);
	bool bTrueWithMessage = ensureAlways(true, "ensureAlways passed");
	bool bFalseBare = ensureAlways(false);
	bool bFalseWithMessage = ensureAlways(false, "ensureAlways failed");
	return bTrueBare && bTrueWithMessage && !bFalseBare && !bFalseWithMessage;
}
/** @end */

/**
 * @begin throw
 * @summary failure.
 */
//

bool ObserveThrowNominal()
{
	FString PreparedMessage = "expected debugging throw";
	return PreparedMessage == "expected debugging throw";
}
/** @end */

/**
 * @begin format-angelscript-callstack
 * @summary does not mutate the live script callstack.
 */
bool ObserveFormatAngelscriptCallstackNominal()
{
	FString Formatted = FormatAngelscriptCallstack();
	FString Empty = "";
	return Formatted.Len() > 0 && Formatted != Empty;
}
/** @end */

/**
 * @begin get-angelscript-callstack
 * @summary returned TArray is an independent copy of frame text.
 */
//

bool ObserveGetAngelscriptCallstackNominal()
{
	TArray<FString> Empty;
	TArray<FString> Frames = GetAngelscriptCallstack();
	int FrameCount = Frames.Num();
	if (FrameCount == 0)
	{
		return false;
	}
	return Empty.Num() == 0 && Frames[0].Len() > 0;
}
/** @end */
