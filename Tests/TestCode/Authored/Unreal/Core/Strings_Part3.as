/**
 * @summary Strings fixture suite part 3 split from Strings.as.
 * @topic Unreal, CoreStructs, StringsAndFormatting, GameTest, JIT
 */

/**
 * @begin matches-wildcard
 * @summary successful FindChar/FindLastChar.
 */
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha",

bool ObserveMatchesWildcardNominal()
{
	FString Text = "AlphaBeta";
	return Text.MatchesWildcard("A*a") && !Text.MatchesWildcard("Z*");
}
/** @end */

/**
 * @begin equals
 * @summary Boundary/ownership: These queries do not intern or mutate either operand.
 */
bool ObserveEqualsNominal()
{
	FString Alpha = "Alpha";
	FString Lower = "alpha";
	FString Same = "Alpha";
	return !Alpha.Equals(Lower) && Alpha.Equals(Lower, ESearchCase::IgnoreCase) && Alpha.Equals(Same);
}
/** @end */

/**
 * @begin compare-host
 * @summary Boundary/ownership: These queries do not intern or mutate either operand.
 */
bool ObserveCompareNominal()
{
	FString Alpha = "Alpha";
	FString Beta = "Beta";
	FString Same = "Alpha";
	return Alpha.Compare(Same) == 0 && Alpha.Compare(Beta) != 0 && Alpha.Compare("alpha", ESearchCase::IgnoreCase) == 0;
}
/** @end */

/**
 * @begin get-hash-host
 * @summary Boundary/ownership: These queries do not intern or mutate either operand.
 */
bool ObserveGetHashNominal()
{
	FString Alpha = "Alpha";
	FString Same = "Alpha";
	FString Empty = "";
	uint AlphaHash = Alpha.GetHash();
	uint SameHash = Same.GetHash();
	uint EmptyHash = Empty.GetHash();
	return AlphaHash == SameHash && EmptyHash != AlphaHash;
}
/** @end */

/**
 * @begin loctable-fromfile-engine
 * @summary Verify Strings loctable fromfile engine behavior.
 * @topic Deferred
 */
//

bool ObserveLOCTABLEFROMFILEENGINENominal()
{
	LOCTABLE_FROMFILE_ENGINE(FName("TestSource.EngineLocTable"), "TestSource", "Missing/EngineTable.csv");
	FText Missing = LOCTABLE(FName("TestSource.EngineLocTable"), "MissingKey");
	return Missing.IsEmpty() || !Missing.IsFromStringTable();
}
/** @end */

/**
 * @begin loctable-fromfile-game
 * @summary Verify Strings loctable fromfile game behavior.
 * @topic Deferred
 */
//

bool ObserveLOCTABLEFROMFILEGAMENominal()
{
	LOCTABLE_FROMFILE_GAME(FName("TestSource.GameLocTable"), "TestSource", "Missing/GameTable.csv");
	FText Missing = LOCTABLE(FName("TestSource.GameLocTable"), "MissingKey");
	return Missing.IsEmpty() || !Missing.IsFromStringTable();
}
/** @end */

/**
 * @begin loctable-setstring
 * @summary Verify Strings loctable setstring behavior.
 */
//

bool ObserveLOCTABLESETSTRINGNominal()
{
	FName TableId = FName("TestSource.LocTable.SetString." + FGuid::NewGuid().ToString());
	LOCTABLE_NEW(TableId, "TestSource");
	LOCTABLE_SETSTRING(TableId, "Greeting", "Hello");
	LOCTABLE_SETSTRING(TableId, "Greeting", "Hello");
	FText Found = LOCTABLE(TableId, "Greeting");
	return Found.ToString().Contains("Hello");
}
/** @end */

/**
 * @begin loctable-setmeta
 * @summary Verify Strings loctable setmeta behavior.
 */
//

bool ObserveLOCTABLESETMETANominal()
{
	FName TableId = FName("TestSource.LocTable.SetMeta." + FGuid::NewGuid().ToString());
	LOCTABLE_NEW(TableId, "TestSource");
	LOCTABLE_SETSTRING(TableId, "Greeting", "Hello");
	LOCTABLE_SETMETA(TableId, "Greeting", FName("Comment"), "nominal");
	FText Found = LOCTABLE(TableId, "Greeting");
	return Found.ToString().Contains("Hello");
}
/** @end */

/**
 * @begin loctable
 * @summary Verify Strings loctable behavior.
 */
//

bool ObserveLOCTABLENominal()
{
	FName TableId = FName("TestSource.LocTable.Lookup." + FGuid::NewGuid().ToString());
	LOCTABLE_NEW(TableId, "TestSource");
	LOCTABLE_SETSTRING(TableId, "Greeting", "Hello");
	FText Found = LOCTABLE(TableId, "Greeting");
	FText Missing = LOCTABLE(TableId, "");
	return Found.ToString().Contains("Hello") && Missing.ToString() != Found.ToString();
}
/** @end */

/**
 * @begin findorload-fully-distinct
 * @summary is FindOrLoad; Fully is distinct.
 */
bool ObserveSurface001Nominal()
{
	EStringTableLoadingPolicy Policy = EStringTableLoadingPolicy::Find;
	EStringTableLoadingPolicy Copied = Policy;
	Copied = EStringTableLoadingPolicy::FindOrLoad;
	EStringTableLoadingPolicy Fully = EStringTableLoadingPolicy::FindOrFullyLoad;
	return Policy == EStringTableLoadingPolicy::Find && Copied == EStringTableLoadingPolicy::FindOrLoad && Fully != Policy && Fully != Copied;
}
/** @end */

/**
 * @begin find-never-loads
 * @summary Find never loads.
 * @topic Deferred
 */
bool ObserveSurface002Nominal()
{
	EStringTableLoadingPolicy Policy = EStringTableLoadingPolicy::Find;
	FText Missing = FText::FromStringTable(FName("TestSource.MissingTable"), "MissingKey", Policy);
	return Missing.IsEmpty() || !Missing.IsFromStringTable();
}
/** @end */

/**
 * @begin or-not-string-table
 * @summary Verify Strings or not string table behavior.
 * @topic Deferred
 */
bool ObserveSurface003Nominal()
{
	EStringTableLoadingPolicy Policy = EStringTableLoadingPolicy::FindOrLoad;
	FText Lookup = FText::FromStringTable(FName("TestSource.MissingTable"), "MissingKey", Policy);
	return Policy != EStringTableLoadingPolicy::Find && (Lookup.IsEmpty() || !Lookup.IsFromStringTable());
}
/** @end */

/**
 * @begin lookup-empty-or-not
 * @summary lookup is empty or not from a string table.
 * @topic Deferred
 */
bool ObserveSurface004Nominal()
{
	EStringTableLoadingPolicy Policy = EStringTableLoadingPolicy::FindOrFullyLoad;
	FText Lookup = FText::FromStringTable(FName("TestSource.MissingTable"), "MissingKey", Policy);
	return Policy != EStringTableLoadingPolicy::Find && Policy != EStringTableLoadingPolicy::FindOrLoad && (Lookup.IsEmpty() || !Lookup.IsFromStringTable());
}
/** @end */

/**
 * @begin text-host
 * @summary Observe the container API.
 */
// FText NSLOCTEXT(const FString& Namespace, const FString& Key, const FString& Text);
// Inputs: Empty construction, copy of FromString("Hello"), and NSLOCTEXT
// literals "TestSource", "Greeting", "Hello".
// Expected observations: Default FText is empty. Copy is independent after
// later assignment of the source. NSLOCTEXT display string contains Hello.
// Boundary/ownership: NSLOCTEXT requires string literals for all three
// arguments so the gatherer can collect them.
bool ObserveTextNominal()
{
	FText Empty;
	FText Source = FText::FromString("Hello");
	FText Copied(Source);
	Source = FText::FromString("Other");
	return Empty.IsEmpty() && Copied.ToString().Contains("Hello") && Source.ToString().Contains("Other");
}
/** @end */

/**
 * @begin nsloctext
 * @summary arguments so the gatherer can collect them.
 * @topic Deferred
 */
//

bool ObserveNSLOCTEXTNominal()
{
	FText Localized = NSLOCTEXT("TestSource", "Greeting", "Hello");
	FText EmptyKey = NSLOCTEXT("TestSource", "Empty", "");
	return Localized.ToString().Contains("Hello") && EmptyKey.IsEmpty();
}
/** @end */

/**
 * @begin assigned-copy-deep
 * @summary assigned copy is Deep.
 */
bool ObserveSurface001Nominal()
{
	ETextIdenticalModeFlags NoneFlags = ETextIdenticalModeFlags::None;
	ETextIdenticalModeFlags Deep = ETextIdenticalModeFlags::DeepCompare;
	ETextIdenticalModeFlags Lexical = ETextIdenticalModeFlags::LexicalCompareInvariants;
	ETextIdenticalModeFlags Copied = NoneFlags;
	Copied = Deep;
	return NoneFlags != Deep && Deep != Lexical && Copied == Deep;
}
/** @end */

/**
 * @begin surface-002
 * @summary ownership.
 * @topic Deferred
 */
bool ObserveSurface002Nominal()
{
	EDateTimeStyle DefaultStyle = EDateTimeStyle::Default;
	EDateTimeStyle ShortStyle = EDateTimeStyle::Short;
	EDateTimeStyle MediumStyle = EDateTimeStyle::Medium;
	EDateTimeStyle LongStyle = EDateTimeStyle::Long;
	EDateTimeStyle FullStyle = EDateTimeStyle::Full;
	return DefaultStyle != ShortStyle && MediumStyle != LongStyle && FullStyle != ShortStyle;
}
/** @end */

/**
 * @begin assignment-host-x
 * @summary FText assignment and f"{Text}".
 */
// and FromString("Hello"),
// then reassign Right to "Other". Formatted text contains Hello; Left is
// not empty. Assignment copies history; Right mutation does not clear Left.
bool ObserveAssignmentNominal()
{
	FText Left;
	FText Right = FText::FromString("Hello");
	Left = Right;
	FString Formatted = FString::Format("{}", Left);
	FText Other = FText::FromString("Other");
	Right = Other;
	return Formatted.Contains("Hello") && !Left.IsEmpty();
}
/** @end */

/**
 * @begin from-string-table
 * @summary Observe Strings from string table behavior.
 * @topic Deferred
 */
// Expected
// observations: FromString("Hello") is not empty. FromName text
// contains Alpha. Date/time/timespan formatters return non-empty display
// strings. AsNumber of 0 still produces text.
// Boundary/ownership: FromStringTable with Find does not create a table.
// Formatters return new FText values.
bool ObserveFromStringTableNominal()
{
	FText Missing = FText::FromStringTable(FName("TestSource.MissingTable"), "MissingKey");
	FText WithPolicy = FText::FromStringTable(FName("TestSource.MissingTable"), "MissingKey", EStringTableLoadingPolicy::Find);
	return (Missing.IsEmpty() || !Missing.IsFromStringTable()) && (WithPolicy.IsEmpty() || !WithPolicy.IsFromStringTable());
}
/** @end */

/**
 * @begin from-name
 * @summary Formatters return new FText values.
 */
// Expected

bool ObserveFromNameNominal()
{
	FText Text = FText::FromName(FName("Alpha"));
	FText NoneText = FText::FromName(NAME_None);
	return Text.ToString().Contains("Alpha") && NoneText.ToString() != Text.ToString();
}
/** @end */

/**
 * @begin from-string
 * @summary Formatters return new FText values.
 */
// Expected

bool ObserveFromStringNominal()
{
	FText Text = FText::FromString("Hello");
	FText Empty = FText::FromString("");
	return !Text.IsEmpty() && Empty.IsEmpty();
}
/** @end */

/**
 * @begin as-culture-invariant
 * @summary Formatters return new FText values.
 */
// Expected

bool ObserveAsCultureInvariantNominal()
{
	FText Text = FText::AsCultureInvariant("Hello");
	return Text.IsCultureInvariant() && Text.ToString().Contains("Hello");
}
/** @end */

/**
 * @begin as-date
 * @summary Formatters return new FText values.
 * @topic Deferred
 */
// Expected

bool ObserveAsDateNominal()
{
	FDateTime DateTime(2020, 1, 2);
	FText DefaultText = FText::AsDate(DateTime);
	FText ShortText = FText::AsDate(DateTime, EDateTimeStyle::Short);
	return DefaultText.ToString().Len() > 0 && ShortText.ToString().Len() > 0;
}
/** @end */

/**
 * @begin as-date-time
 * @summary Formatters return new FText values.
 * @topic Deferred
 */
// Expected

bool ObserveAsDateTimeNominal()
{
	FDateTime DateTime(2020, 1, 2, 3, 4, 5);
	FText Text = FText::AsDateTime(DateTime);
	FText Styled = FText::AsDateTime(DateTime, EDateTimeStyle::Short, EDateTimeStyle::Short);
	return Text.ToString().Len() > 0 && Styled.ToString().Len() > 0;
}
/** @end */

/**
 * @begin as-time
 * @summary Formatters return new FText values.
 * @topic Deferred
 */
// Expected

bool ObserveAsTimeNominal()
{
	FDateTime DateTime(2020, 1, 2, 3, 4, 5);
	FText Text = FText::AsTime(DateTime);
	return Text.ToString().Len() > 0;
}
/** @end */

/**
 * @begin as-timespan
 * @summary Formatters return new FText values.
 * @topic Deferred
 */
// Expected

bool ObserveAsTimespanNominal()
{
	FTimespan Span = FTimespan::FromHours(1.0);
	FText Text = FText::AsTimespan(Span);
	FText Zero = FText::AsTimespan(FTimespan::Zero());
	return Text.ToString().Len() > 0 && Zero.ToString().Len() > 0;
}
/** @end */

/**
 * @begin as-number
 * @summary Formatters return new FText values.
 * @topic Deferred
 */
// Expected

bool ObserveAsNumberNominal()
{
	FNumberFormattingOptions Options;
	FText FromFloat32 = FText::AsNumber(float32(1.5), Options);
	FText FromFloat64 = FText::AsNumber(float64(0.0), Options);
	return FromFloat32.ToString().Len() > 0 && FromFloat64.ToString().Len() > 0;
}
/** @end */

/**
 * @begin FText-ConversionAndFormatting_02-as-number
 * @summary new FText and does not mutate the pattern.
 * @topic Deferred
 */
bool ObserveAsNumberNominal()
{
	FNumberFormattingOptions Options;
	FText FromInt8 = FText::AsNumber(int8(7), Options);
	FText FromInt16 = FText::AsNumber(int16(7), Options);
	FText FromInt32 = FText::AsNumber(int32(7), Options);
	FText FromInt64 = FText::AsNumber(int64(7), Options);
	FText FromUint8 = FText::AsNumber(uint8(7), Options);
	FText FromUint16 = FText::AsNumber(uint16(7), Options);
	FText FromUint32 = FText::AsNumber(uint32(7), Options);
	FText FromUint64 = FText::AsNumber(uint64(0), Options);
	return FromInt8.ToString().Len() > 0 && FromInt16.ToString().Len() > 0 && FromInt32.ToString().Contains("7") && FromInt64.ToString().Len() > 0 && FromUint8.ToString().Len() > 0 && FromUint16.ToString().Len() > 0 && FromUint32.ToString().Len() > 0 && FromUint64.ToString().Len() > 0;
}
/** @end */

/**
 * @begin as-memory
 * @summary new FText and does not mutate the pattern.
 * @topic Deferred
 */
bool ObserveAsMemoryNominal()
{
	FText Zero = FText::AsMemory(0);
	FText Kilo = FText::AsMemory(1024);
	return Zero.ToString().Len() > 0 && Kilo.ToString().Len() > 0;
}
/** @end */

/**
 * @begin format-host
 * @summary new FText and does not mutate the pattern.
 * @topic Deferred
 */
bool ObserveFormatNominal()
{
	FText Pattern = FText::FromString("{0}");
	FText Formatted = FText::Format(Pattern, 7);
	FText EmptyArg = FText::Format(Pattern, "");
	return Formatted.ToString().Contains("7") && !EmptyArg.ToString().Contains("7");
}
/** @end */

/**
 * @begin FText-ConversionAndFormatting_03-format
 * @summary argument collections leave placeholders unresolved or empty.
 * @topic Deferred
 */
bool ObserveFormatNominal()
{
	FText Two = FText::Format(FText::FromString("{0}-{1}"), "a", 2);
	FText Three = FText::Format(FText::FromString("{0},{1},{2}"), 1, 2, 3);
	FText Four = FText::Format(FText::FromString("{0},{1},{2},{3}"), 1, 2, 3, 4);
	FText Five = FText::Format(FText::FromString("{0},{1},{2},{3},{4}"), 1, 2, 3, 4, 5);

	TMap<FString, FFormatArgumentValue> Named;
	Named.Add("Name", FFormatArgumentValue(FText::FromString("Ada")));
	FText NamedText = FText::Format(FText::FromString("{Name}"), Named);
	TMap<FString, FFormatArgumentValue> EmptyMap;
	FText EmptyNamed = FText::Format(FText::FromString("{Name}"), EmptyMap);

	TArray<FFormatArgumentValue> Ordered;
	Ordered.Add(FFormatArgumentValue(7));
	Ordered.Add(FFormatArgumentValue(8));
	FText OrderedText = FText::Format(FText::FromString("{0}-{1}"), Ordered);

	return Two.ToString().Contains("a") && Three.ToString().Contains("3") && Four.ToString().Contains("4") && Five.ToString().Contains("5") && NamedText.ToString().Contains("Ada") && OrderedText.ToString().Contains("7") && !EmptyNamed.ToString().Contains("Ada");
}
/** @end */

/**
 * @begin identical-to
 * @summary Observe Strings identical to behavior.
 */
// Inputs:
// Two FromString("Hello") values, a different "Other", default flags
// and DeepCompare, delimiter ",", argument arrays with two entries and empty.
// Expected observations: Identical copies compare true. Different strings
// compare false. Join of two texts contains both and the delimiter. Empty
// join is empty.
// Boundary/ownership: IdenticalTo compares histories, not just display
// strings, when DeepCompare is requested.
bool ObserveIdenticalToNominal()
{
	FText Left = FText::FromString("Hello");
	FText Right = FText::FromString("Hello");
	FText Copied = Left;
	FText Other = FText::FromString("Other");
	return Copied.IdenticalTo(Left) && Left.ToString() == Right.ToString() && !Left.IdenticalTo(Other) && Copied.IdenticalTo(Left, ETextIdenticalModeFlags::DeepCompare) && !Left.IdenticalTo(Other, ETextIdenticalModeFlags::DeepCompare);
}
/** @end */

/**
 * @begin join-host
 * @summary strings, when DeepCompare is requested.
 * @topic Deferred
 */
// Inputs:

bool ObserveJoinNominal()
{
	FText Delimiter = FText::FromString(",");
	TArray<FText> Texts;
	Texts.Add(FText::FromString("a"));
	Texts.Add(FText::FromString("b"));
	FText JoinedTexts = FText::Join(Delimiter, Texts);
	TArray<FText> EmptyTexts;
	FText EmptyJoined = FText::Join(Delimiter, EmptyTexts);

	TArray<FFormatArgumentValue> Args;
	Args.Add(FFormatArgumentValue(FText::FromString("x")));
	Args.Add(FFormatArgumentValue(7));
	FText JoinedArgs = FText::Join(Delimiter, Args);

	return JoinedTexts.ToString().Contains("a") && JoinedTexts.ToString().Contains(",") && EmptyJoined.IsEmpty() && JoinedArgs.ToString().Len() > 0;
}
/** @end */

/**
 * @begin is-empty-host
 * @summary not mutate the FText.
 */
bool ObserveIsEmptyNominal()
{
	FText Empty;
	FText Hello = FText::FromString("Hello");
	return Empty.IsEmpty() && !Hello.IsEmpty();
}
/** @end */

/**
 * @begin is-empty-or-whitespace
 * @summary not mutate the FText.
 * @topic Deferred
 */
bool ObserveIsEmptyOrWhitespaceNominal()
{
	FText Empty;
	FText Whitespace = FText::FromString("  ");
	FText Hello = FText::FromString("Hello");
	return Empty.IsEmptyOrWhitespace() && Whitespace.IsEmptyOrWhitespace() && !Hello.IsEmptyOrWhitespace();
}
/** @end */

/**
 * @begin is-transient
 * @summary not mutate the FText.
 * @topic Deferred
 */
bool ObserveIsTransientNominal()
{
	FText FromString = FText::FromString("Hello");
	return !FromString.IsTransient();
}
/** @end */

/**
 * @begin is-culture-invariant
 * @summary not mutate the FText.
 * @topic Deferred
 */
bool ObserveIsCultureInvariantNominal()
{
	FText Invariant = FText::AsCultureInvariant("x");
	FText Localized = NSLOCTEXT("TestSource", "Greeting", "Hello");
	return Invariant.IsCultureInvariant() && !Localized.IsCultureInvariant();
}
/** @end */

/**
 * @begin is-initialized-from-string
 * @summary not mutate the FText.
 */
bool ObserveIsInitializedFromStringNominal()
{
	FText FromString = FText::FromString("Hello");
	FText Empty;
	return FromString.IsInitializedFromString() && !Empty.IsInitializedFromString();
}
/** @end */

/**
 * @begin is-from-string-table
 * @summary not mutate the FText.
 * @topic Deferred
 */
bool ObserveIsFromStringTableNominal()
{
	FText FromString = FText::FromString("Hello");
	return !FromString.IsFromStringTable();
}
/** @end */

/**
 * @begin get-format-pattern-parameters
 * @summary not mutate the FText.
 */
bool ObserveGetFormatPatternParametersNominal()
{
	FText Pattern = FText::FromString("{Name}");
	TArray<FString> ParameterNames;
	FText::GetFormatPatternParameters(Pattern, ParameterNames);
	TArray<FString> EmptyNames;
	FText::GetFormatPatternParameters(FText::FromString("plain"), EmptyNames);
	return ParameterNames.Num() > 0 && ParameterNames[0] == "Name" && EmptyNames.Num() == 0;
}
/** @end */
