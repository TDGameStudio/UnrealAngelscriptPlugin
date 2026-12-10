/**
 * @summary Strings fixture suite part 2 split from Strings.as.
 * @topic Unreal, CoreStructs, StringsAndFormatting, GameTest, JIT
 */

/**
 * @begin no-fixture
 * @summary no fixture.
 */
bool ObserveSurface003Nominal()
{
	FString Text;
	return Text.IsEmpty();
}
/** @end */

/**
 * @begin text
 * @summary Copy stays "alpha"; source becomes "alphax".
 */
bool ObserveTextNominal()
{
	FString Source = "alpha";
	FString Copied(Source);
	Source += "x";
	return Copied == "alpha" && Source == "alphax";
}
/** @end */

/**
 * @begin ordering
 * @summary beta > alpha, beta >= "beta".
 */
bool ObserveOrderingNominal()
{
	FString Alpha = "alpha";
	FString Beta = "beta";
	return (Alpha < Beta) && (Alpha <= FString("alpha")) && (Beta > Alpha) && (Beta >= FString("beta"));
}
/** @end */

/**
 * @begin reverse
 * @summary Returns a copy.
 */
bool ObserveReverseNominal()
{
	FString Reversed = FString("abc").Reverse();
	FString Empty = FString("").Reverse();
	return Reversed == "cba" && Empty.IsEmpty();
}
/** @end */

/**
 * @begin left
 * @summary Returns a copy.
 */
bool ObserveLeftNominal()
{
	FString Text = "abc";
	return Text.Left(2) == "ab" && Text.Left(0).IsEmpty();
}
/** @end */

/**
 * @begin left-chop
 * @summary LeftChop(0) is "abc".
 */
bool ObserveLeftChopNominal()
{
	FString Text = "abc";
	return Text.LeftChop(1) == "ab" && Text.LeftChop(0) == "abc";
}
/** @end */

/**
 * @begin right
 * @summary Verify Strings right behavior.
 */
bool ObserveRightNominal()
{
	FString Text = "abc";
	return Text.Right(2) == "bc" && Text.Right(0).IsEmpty();
}
/** @end */

/**
 * @begin right-chop
 * @summary RightChop(0) is "abc".
 */
bool ObserveRightChopNominal()
{
	FString Text = "abc";
	return Text.RightChop(1) == "bc" && Text.RightChop(0) == "abc";
}
/** @end */

/**
 * @begin mid
 * @summary Results "bc", "bc", and empty.
 */
bool ObserveMidNominal()
{
	FString Text = "abc";
	return Text.Mid(1) == "bc" && Text.Mid(1, 2) == "bc" && Text.Mid(3).IsEmpty();
}
/** @end */

/**
 * @begin replace-char-with-escaped-char
 * @summary source stays "a\nb".
 */
bool ObserveReplaceCharWithEscapedCharNominal()
{
	FString Text = "a\nb";
	FString Escaped = Text.ReplaceCharWithEscapedChar();
	return Escaped.Len() > Text.Len() && Text == "a\nb";
}
/** @end */

/**
 * @begin replace-escaped-char-with-char
 * @summary Observe the container API.
 */
// FString Text(ImplicitContributedValue);
// Inputs: "a\\nb", "ab" padded to 4, quoted "\"ab\"", "  ab  ", TrimChar 46
// ('.'), integer 7 as implicit construction.
// Expected observations: Unescape shrinks or restores control characters.
// LeftPad/RightPad reach Count. TrimQuotes writes OutQuotesRemoved true for
// quoted text and false for unquoted. Trims do not mutate the source.
// Boundary/ownership: All trim/pad helpers return copies. OutQuotesRemoved is
// a writeback bool.
bool ObserveReplaceEscapedCharWithCharNominal()
{
	FString Escaped = "a\\nb";
	FString Unescaped = Escaped.ReplaceEscapedCharWithChar();
	return Unescaped != Escaped && Unescaped.Len() > 0 && Escaped == "a\\nb";
}
/** @end */

/**
 * @begin left-pad
 * @summary a writeback bool.
 */
//

bool ObserveLeftPadNominal()
{
	FString Padded = FString("ab").LeftPad(4);
	FString NoPad = FString("abcd").LeftPad(2);
	return Padded.Len() == 4 && Padded.EndsWith("ab") && NoPad == "abcd";
}
/** @end */

/**
 * @begin right-pad
 * @summary a writeback bool.
 */
//

bool ObserveRightPadNominal()
{
	FString Padded = FString("ab").RightPad(4);
	return Padded.Len() == 4 && Padded.StartsWith("ab");
}
/** @end */

/**
 * @begin trim-quotes
 * @summary a writeback bool.
 */
//

bool ObserveTrimQuotesNominal()
{
	bool bRemoved = false;
	FString Quoted = FString("\"ab\"").TrimQuotes(bRemoved);
	bool bUnquotedRemoved = true;
	FString Unquoted = FString("ab").TrimQuotes(bUnquotedRemoved);
	return Quoted == "ab" && bRemoved && Unquoted == "ab" && !bUnquotedRemoved;
}
/** @end */

/**
 * @begin trim-start-and-end
 * @summary a writeback bool.
 */
//

bool ObserveTrimStartAndEndNominal()
{
	FString Trimmed = FString("  ab  ").TrimStartAndEnd();
	return Trimmed == "ab";
}
/** @end */

/**
 * @begin trim-start
 * @summary a writeback bool.
 */
//

bool ObserveTrimStartNominal()
{
	FString Trimmed = FString("  ab  ").TrimStart();
	return Trimmed == "ab  ";
}
/** @end */

/**
 * @begin trim-end
 * @summary a writeback bool.
 */
//

bool ObserveTrimEndNominal()
{
	FString Trimmed = FString("  ab  ").TrimEnd();
	return Trimmed == "  ab";
}
/** @end */

/**
 * @begin trim-char
 * @summary a writeback bool.
 * @topic Deferred
 */
//

bool ObserveTrimCharNominal()
{
	FString Trimmed = FString("..ab..").TrimChar(46);
	FString Empty = FString("").TrimChar(46);
	return Trimmed == "ab" && Empty.IsEmpty();
}
/** @end */

/**
 * @begin FString-Behavior_02-text
 * @summary a writeback bool.
 * @topic Deferred
 */
//

bool ObserveTextNominal()
{
	FString FromInt(7);
	FName ImplicitName = FName("Alpha");
	FString FromName = FString::Format("{}", ImplicitName);
	return FromInt.Contains("7") && FromName.Contains("Alpha");
}
/** @end */

/**
 * @begin literal-equals-literal-isempty
 * @summary Literal equals "literal"; default IsEmpty.
 */
bool ObserveSurface001Nominal()
{
	FString Text = "literal";
	FString Empty;
	return Text == "literal" && Empty.IsEmpty();
}
/** @end */

/**
 * @begin assignment-host
 * @summary Text becomes "beta" and stays "beta" after Other changes.
 */
bool ObserveAssignmentNominal()
{
	FString Text = "alpha";
	FString Other = "beta";
	Text = Other;
	Other = "gamma";
	return Text == "beta" && Other == "gamma";
}
/** @end */

/**
 * @begin add-assign-host
 * @summary the destination.
 */
bool ObserveAddAssignNominal()
{
	FString Text = "alpha";
	Text += "beta";
	Text += 7;
	int32 Value = 8;
	Text += Value;
	FString Empty = "";
	Empty += "x";
	return Text.StartsWith("alphabeta") && Text.Contains("7") && Text.Contains("8") && Empty == "x";
}
/** @end */

/**
 * @begin convert-tabs-to-spaces
 * @summary unchanged.
 */
bool ObserveConvertTabsToSpacesNominal()
{
	FString Text = "a\tb";
	FString Expanded = Text.ConvertTabsToSpaces(4);
	FString Empty = "".ConvertTabsToSpaces(4);
	return Expanded.Len() > Text.Len() && Expanded.Contains(" ") && Empty.IsEmpty();
}
/** @end */

/**
 * @begin to-upper
 * @summary unchanged.
 */
bool ObserveToUpperNominal()
{
	return FString("Alpha").ToUpper() == "ALPHA";
}
/** @end */

/**
 * @begin to-lower
 * @summary unchanged.
 */
bool ObserveToLowerNominal()
{
	return FString("Alpha").ToLower() == "alpha";
}
/** @end */

/**
 * @begin to-bool
 * @summary unchanged.
 */
bool ObserveToBoolNominal()
{
	return FString("True").ToBool() && !FString("0").ToBool();
}
/** @end */

/**
 * @begin to-display-name
 * @summary unchanged.
 * @topic Deferred
 */
bool ObserveToDisplayNameNominal()
{
	FString Display = FString("bHiddenFlag").ToDisplayName();
	FString BoolDisplay = FString("bHiddenFlag").ToDisplayName(true);
	return Display.Len() > 0 && BoolDisplay.Len() > 0 && Display != "bHiddenFlag";
}
/** @end */

/**
 * @begin to-string
 * @summary unchanged.
 */
bool ObserveToStringNominal()
{
	FVector Vector(1.0, 2.0, 3.0);
	FString Text = Vector.ToString();
	return Text.Len() > 0;
}
/** @end */

/**
 * @begin from-int
 * @summary unchanged.
 */
bool ObserveFromIntNominal()
{
	return FString::FromInt(7) == "7" && FString::FromInt(0) == "0";
}
/** @end */

/**
 * @begin format-as-number
 * @summary unchanged.
 */
bool ObserveFormatAsNumberNominal()
{
	FString Number = FString::FormatAsNumber(1000);
	FString Zero = FString::FormatAsNumber(0);
	return Number.Len() > 0 && Number.Contains("1") && Zero.Contains("0");
}
/** @end */

/**
 * @begin format
 * @summary unchanged.
 */
bool ObserveFormatNominal()
{
	FString One = FString::Format("{0}", 7);
	FString Two = FString::Format("{0}-{1}", "a", 2);
	return One.Contains("7") && Two.Contains("a") && Two.Contains("2");
}
/** @end */

/**
 * @begin FString-ConversionAndFormatting_02-format
 * @summary copied and not retained.
 */
bool ObserveFormatNominal()
{
	FString Three = FString::Format("{0},{1},{2}", 1, 2, 3);
	FString Four = FString::Format("{0},{1},{2},{3}", 1, 2, 3, 4);
	FString Five = FString::Format("{0},{1},{2},{3},{4}", 1, 2, 3, 4, 5);
	return Three.Contains("1") && Three.Contains("3") && Four.Contains("4") && Five.Contains("5");
}
/** @end */

/**
 * @begin apply-format
 * @summary copied and not retained.
 */
bool ObserveApplyFormatNominal()
{
	FString FromInt32 = FString::ApplyFormat(int32(255), "x");
	FString FromUint32 = FString::ApplyFormat(uint32(255), "x");
	FString FromInt64 = FString::ApplyFormat(int64(255), "x");
	FString FromUint64 = FString::ApplyFormat(uint64(255), "x");
	FString FromInt16 = FString::ApplyFormat(int16(255), "x");
	FString FromUint16 = FString::ApplyFormat(uint16(255), "x");
	FString FromInt8 = FString::ApplyFormat(int8(7), "x");
	FString FromZero = FString::ApplyFormat(int32(0), "x");
	return FromInt32.Len() > 0 && FromUint32.Len() > 0 && FromInt64.Len() > 0 && FromUint64.Len() > 0 && FromInt16.Len() > 0 && FromUint16.Len() > 0 && FromInt8.Len() > 0 && FromZero.Len() > 0;
}
/** @end */

/**
 * @begin FString-ConversionAndFormatting_03-apply-format
 * @summary be replaced depending on implementation, so this source starts from empty.
 */
bool ObserveApplyFormatNominal()
{
	FString FromUint8 = FString::ApplyFormat(uint8(7), "x");
	FString FromBool = FString::ApplyFormat(true, "x");
	FString FromFloat32 = FString::ApplyFormat(float32(1.5), "x");
	FString FromFloat64 = FString::ApplyFormat(float64(1.5), "x");
	FString FromString = FString::ApplyFormat(FString("ab"), "x");
	int32 Erased = 9;
	FString FromErased = FString::ApplyFormat(Erased, "x");
	return FromUint8.Len() > 0 && FromBool.Len() > 0 && FromFloat32.Len() > 0 && FromFloat64.Len() > 0 && FromString.Len() > 0 && FromErased.Len() > 0;
}
/** @end */

/**
 * @begin parse-into-array
 * @summary be replaced depending on implementation, so this source starts from empty.
 */
bool ObserveParseIntoArrayNominal()
{
	FString Text = "a,b,,c";
	TArray<FString> Culled;
	int CulledCount = Text.ParseIntoArray(Culled, ",");
	TArray<FString> Kept;
	int KeptCount = Text.ParseIntoArray(Kept, ",", false);
	TArray<FString> Delimiters;
	Delimiters.Add(",");
	Delimiters.Add(";");
	FString Multi = "a;b,c";
	TArray<FString> MultiOut;
	int MultiCount = Multi.ParseIntoArray(MultiOut, Delimiters);
	return CulledCount == 3 && Culled.Num() == 3 && Culled[0] == "a" && Culled[2] == "c" && KeptCount >= CulledCount && MultiCount == 3 && MultiOut[1] == "b";
}
/** @end */

/**
 * @begin parse-into-array-lines
 * @summary be replaced depending on implementation, so this source starts from empty.
 */
bool ObserveParseIntoArrayLinesNominal()
{
	FString Text = "a\nb\n\nc";
	TArray<FString> Lines;
	int Count = Text.ParseIntoArrayLines(Lines);
	TArray<FString> Kept;
	int KeptCount = Text.ParseIntoArrayLines(Kept, false);
	return Count >= 2 && Lines[0] == "a" && KeptCount >= Count;
}
/** @end */

/**
 * @begin parse-into-array-ws
 * @summary be replaced depending on implementation, so this source starts from empty.
 */
bool ObserveParseIntoArrayWSNominal()
{
	FString Text = "a b  c";
	TArray<FString> Tokens;
	int Count = Text.ParseIntoArrayWS(Tokens);
	TArray<FString> EmptySource;
	int EmptyCount = FString("").ParseIntoArrayWS(EmptySource);
	return Count == 3 && Tokens[2] == "c" && EmptyCount == 0;
}
/** @end */

/**
 * @begin is-valid-index
 * @summary Verify Strings is valid index behavior.
 */
// on "ab". -1
// and Len() are false.
// Boundary/ownership: Index addresses a UTF-16 code unit, not a glyph. The
// query does not mutate the string.
bool ObserveIsValidIndexNominal()
{
	FString Empty;
	FString Text = "ab";
	return !Empty.IsValidIndex(0) && Text.IsValidIndex(0) && Text.IsValidIndex(1) && !Text.IsValidIndex(2) && !Text.IsValidIndex(-1);
}
/** @end */

/**
 * @begin append
 * @summary Observe Strings append behavior.
 */
// Inputs: Seeded "ab", Other "c",
// char 100 ('d'), int 7, insert at 1, Empty
// then restore via Append, Reserve(16), Shrink.
// Expected observations: Append returns this and the later read sees the
// suffix. InsertAt shifts characters. Empty yields length 0. Reset also
// yields length 0 while remaining usable.
// Boundary/ownership: Append returns an alias to this string. Empty releases
// storage; Reset may retain capacity.
bool ObserveAppendNominal()
{
	FString Text = "ab";
	FString& Alias = Text.Append("c");
	Alias.Append("d");
	return Text == "abcd";
}
/** @end */

/**
 * @begin append-char
 * @summary storage.
 */
// Inputs: Seeded "ab", Other "c",

bool ObserveAppendCharNominal()
{
	FString Text = "ab";
	Text.AppendChar(99);
	return Text == "abc";
}
/** @end */

/**
 * @begin append-int
 * @summary storage.
 */
// Inputs: Seeded "ab", Other "c",

bool ObserveAppendIntNominal()
{
	FString Text = "n";
	Text.AppendInt(7);
	Text.AppendInt(0);
	return Text.Contains("7") && Text.Contains("0");
}
/** @end */

/**
 * @begin insert-at
 * @summary storage.
 */
// Inputs: Seeded "ab", Other "c",

bool ObserveInsertAtNominal()
{
	FString Text = "ac";
	Text.InsertAt(1, 98);
	Text.InsertAt(1, "XY");
	return Text == "aXYbc";
}
/** @end */

/**
 * @begin empty
 * @summary storage.
 */
// Inputs: Seeded "ab", Other "c",

bool ObserveEmptyNominal()
{
	FString Text = "abc";
	Text.Empty();
	bool bEmptyNoSlack = Text.IsEmpty();
	Text = "abc";
	Text.Empty(8);
	return bEmptyNoSlack && Text.IsEmpty();
}
/** @end */

/**
 * @begin reset
 * @summary storage.
 */
// Inputs: Seeded "ab", Other "c",

bool ObserveResetNominal()
{
	FString Text = "abc";
	Text.Reset();
	bool bDefaultResetEmpty = Text.IsEmpty();
	Text = "abc";
	Text.Reset(4);
	return bDefaultResetEmpty && Text.IsEmpty();
}
/** @end */

/**
 * @begin reserve
 * @summary storage.
 */
// Inputs: Seeded "ab", Other "c",

bool ObserveReserveNominal()
{
	FString Text = "ab";
	int Before = Text.Len();
	Text.Reserve(16);
	return Before == 2 && Text.Len() == 2 && Text == "ab";
}
/** @end */

/**
 * @begin shrink
 * @summary storage.
 */
// Inputs: Seeded "ab", Other "c",

bool ObserveShrinkNominal()
{
	FString Text = "ab";
	Text.Reserve(32);
	Text.Shrink();
	return Text == "ab";
}
/** @end */

/**
 * @begin remove-at
 * @summary Observe Strings remove at behavior.
 */
// Expected
// observations: RemoveAt(2,1) drops one code unit. RemoveSpacesInline
// yields "abc". Matching RemoveFromStart/End return true and mutate; missing
// prefixes return false.
// Boundary/ownership: RemoveAt past Len is the diagnostic path. Append of a
// type-erased value copies formatted text.
bool ObserveRemoveAtNominal()
{
	FString Text = "abcd";
	Text.RemoveAt(1, 2);
	Text.RemoveAt(0, 0);
	return Text == "ad";
}
/** @end */

/**
 * @begin remove-spaces-inline
 * @summary type-erased value copies formatted text.
 */
// Expected

bool ObserveRemoveSpacesInlineNominal()
{
	FString Text = "a b c";
	Text.RemoveSpacesInline();
	Text.RemoveSpacesInline();
	return Text == "abc";
}
/** @end */

/**
 * @begin remove-from-start
 * @summary type-erased value copies formatted text.
 */
// Expected

bool ObserveRemoveFromStartNominal()
{
	FString Text = "AlphaBeta";
	bool bRemoved = Text.RemoveFromStart("alpha");
	bool bMissing = Text.RemoveFromStart("zzz");
	return bRemoved && Text.StartsWith("Beta") && !bMissing;
}
/** @end */

/**
 * @begin remove-from-end
 * @summary type-erased value copies formatted text.
 */
// Expected

bool ObserveRemoveFromEndNominal()
{
	FString Text = "AlphaBeta";
	bool bRemoved = Text.RemoveFromEnd("beta");
	bool bMissing = Text.RemoveFromEnd("zzz");
	return bRemoved && Text.EndsWith("Alpha") && !bMissing;
}
/** @end */

/**
 * @begin FString-MutationAndLifecycle_02-append
 * @summary type-erased value copies formatted text.
 */
// Expected

bool ObserveAppendNominal()
{
	FString Text = "n";
	int32 Value = 7;
	Text.Append(Value);
	FString& Alias = Text.Append(8);
	Alias.Append("x");
	return Text.Contains("7") && Text.Contains("8") && Text.EndsWith("x");
}
/** @end */

/**
 * @begin split
 * @summary Verify Strings split behavior.
 */
bool ObserveSplitNominal()
{
	FString Text = "left-mid-right";
	FString OutLeft;
	FString OutRight;
	bool bSplit = Text.Split("-", OutLeft, OutRight);
	FString MissingLeft;
	FString MissingRight;
	bool bMissing = Text.Split("zzz", MissingLeft, MissingRight);
	return bSplit && OutLeft == "left" && OutRight == "mid-right" && !bMissing;
}
/** @end */

/**
 * @begin replace
 * @summary Verify Strings replace behavior.
 */
bool ObserveReplaceNominal()
{
	FString Text = "mid-mid";
	FString Replaced = Text.Replace("mid", "MID");
	FString EmptyReplaced = Text.Replace("zzz", "Q");
	return Replaced == "MID-MID" && Text == "mid-mid" && EmptyReplaced == "mid-mid";
}
/** @end */

/**
 * @begin replace-inline
 * @summary Verify Strings replace inline behavior.
 */
bool ObserveReplaceInlineNominal()
{
	FString Text = "mid-mid";
	int Count = Text.ReplaceInline("mid", "MID");
	int Missing = Text.ReplaceInline("zzz", "Q");
	return Count == 2 && Text == "MID-MID" && Missing == 0;
}
/** @end */

/**
 * @begin join
 * @summary Verify Strings join behavior.
 */
bool ObserveJoinNominal()
{
	TArray<FString> Parts;
	Parts.Add("a");
	Parts.Add("b");
	FString Joined = FString::Join(Parts, ",");
	TArray<FString> Empty;
	FString EmptyJoined = FString::Join(Empty, ",");
	return Joined == "a,b" && EmptyJoined.IsEmpty();
}
/** @end */

/**
 * @begin sanitize-float
 * @summary Verify Strings sanitize float behavior.
 */
bool ObserveSanitizeFloatNominal()
{
	FString DefaultDigits = FString::SanitizeFloat(2.5);
	FString TwoDigits = FString::SanitizeFloat(2.5, 2);
	FString Zero = FString::SanitizeFloat(0.0);
	return DefaultDigits.Contains("2") && TwoDigits.Len() > 0 && Zero.Contains("0");
}
/** @end */

/**
 * @begin chr
 * @summary Verify Strings chr behavior.
 */
bool ObserveChrNominal()
{
	FString A = FString::Chr(65);
	return A == "A" && A.Len() == 1;
}
/** @end */

/**
 * @begin chr-n
 * @summary Verify Strings chr n behavior.
 */
bool ObserveChrNNominal()
{
	FString Dots = FString::ChrN(3, 46);
	FString Empty = FString::ChrN(0, 46);
	return Dots == "..." && Empty.IsEmpty();
}
/** @end */

/**
 * @begin equality-host
 * @summary access is the expected failure.
 * @topic Deferred
 */
bool ObserveEqualityNominal()
{
	FString Text = "alpha";
	FString Other = "alpha";
	FString Mixed = "Alpha";
	FString Empty = "";
	return (Text == Other) && !(Text == Mixed) && !(Text == Empty);
}
/** @end */

/**
 * @begin addition
 * @summary access is the expected failure.
 * @topic Deferred
 */
bool ObserveAdditionNominal()
{
	FString Left = "alpha";
	FString Right = "beta";
	FString Combined = Left + Right;
	FString WithInt = Left + 7;
	int32 Value = 8;
	FString WithValue = Left + Value;
	return Combined == "alphabeta" && Left == "alpha" && WithInt.Contains("alpha") && WithInt.Contains("7") && WithValue.Contains("8");
}
/** @end */

/**
 * @begin index
 * @summary access is the expected failure.
 */
bool ObserveIndexNominal()
{
	FString Text = "ab";
	int16 First = Text[0];
	int16 Last = Text[1];
	Text[0] = 99;
	const FString ConstText = "ab";
	int16 ConstFirst = ConstText[0];
	return First == 97 && Last == 98 && Text[0] == 99 && Text.StartsWith("c") && ConstFirst == 97;
}
/** @end */

/**
 * @begin is-empty
 * @summary Observe Strings is empty behavior.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",
// char 65 ('A'), wildcard
// "A*a", and INDEX_NONE as the missing-match sentinel.
// Expected observations: Empty is empty and length 0. "7" is numeric. Find
// returns 0 then a later index from the end. Missing needles return
// INDEX_NONE. FindChar writes Index on success.
// Boundary/ownership: Find does not mutate. Out Index is written only on
// successful FindChar/FindLastChar.
bool ObserveIsEmptyNominal()
{
	FString Empty;
	FString Text = "x";
	return Empty.IsEmpty() && !Text.IsEmpty();
}
/** @end */

/**
 * @begin len
 * @summary successful FindChar/FindLastChar.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveLenNominal()
{
	FString Empty;
	FString Text = "ab";
	return Empty.Len() == 0 && Text.Len() == 2;
}
/** @end */

/**
 * @begin is-numeric
 * @summary successful FindChar/FindLastChar.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveIsNumericNominal()
{
	return FString("7").IsNumeric() && !FString("a7").IsNumeric() && !FString("").IsNumeric();
}
/** @end */

/**
 * @begin find
 * @summary successful FindChar/FindLastChar.
 * @topic Deferred
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveFindNominal()
{
	FString Text = "AlphaBetaAlpha";
	int First = Text.Find("Alpha");
	int FromEnd = Text.Find("Alpha", ESearchCase::IgnoreCase, ESearchDir::FromEnd);
	int Missing = Text.Find("zzz");
	return First == 0 && FromEnd > First && Missing == INDEX_NONE;
}
/** @end */

/**
 * @begin contains
 * @summary successful FindChar/FindLastChar.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveContainsNominal()
{
	FString Text = "AlphaBeta";
	return Text.Contains("beta") && !Text.Contains("zzz");
}
/** @end */

/**
 * @begin find-char
 * @summary successful FindChar/FindLastChar.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveFindCharNominal()
{
	FString Text = "ABA";
	int Index = -2;
	bool bFound = Text.FindChar(65, Index);
	int MissingIndex = -2;
	bool bMissing = Text.FindChar(90, MissingIndex);
	return bFound && Index == 0 && !bMissing;
}
/** @end */

/**
 * @begin find-last-char
 * @summary successful FindChar/FindLastChar.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveFindLastCharNominal()
{
	FString Text = "ABA";
	int Index = -2;
	bool bFound = Text.FindLastChar(65, Index);
	return bFound && Index == 2;
}
/** @end */

/**
 * @begin starts-with
 * @summary successful FindChar/FindLastChar.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveStartsWithNominal()
{
	FString Text = "AlphaBeta";
	return Text.StartsWith("alpha") && !Text.StartsWith("Beta");
}
/** @end */

/**
 * @begin ends-with
 * @summary successful FindChar/FindLastChar.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveEndsWithNominal()
{
	FString Text = "AlphaBeta";
	return Text.EndsWith("beta") && !Text.EndsWith("Alpha");
}
/** @end */
