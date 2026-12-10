/**
 * @summary FString, FName, and FText properties on UCLASS types.
 * @topic Unreal, CoreStructs, StringsAndFormatting, GameTest
 */

/**
 * @begin string-name-text-conversion-round-trips
 * @summary The same FString, FName, and FText round trips as ../Function/StringNameTextConversions, but carried on an actor so C++ can read the results off UPROPERTYs by path after BeginPlay runs. The name and text round trips each.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageStringNameTextActor : AActor
{
	UPROPERTY()
	FString StringFromName;

	UPROPERTY()
	FString StringFromText;

	UPROPERTY()
	FString StringFromInt;

	UPROPERTY()
	FName NameFromString;

	UPROPERTY()
	FText TextFromString;

	UPROPERTY()
	bool NameRoundTrip = false;

	UPROPERTY()
	bool TextRoundTrip = false;

	UPROPERTY()
	bool NumericStringRoundTrip = false;

	/**
	 * Runs the round trips once at play time, so the C++ fixture can read the
	 * resulting property values by path.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FString Source = "CoverageName";
		NameFromString = FName(Source);
		StringFromName = NameFromString.ToString();

		TextFromString = FText::FromString("CoverageText");
		StringFromText = TextFromString.ToString();

		StringFromInt = FString::FromInt(314);
		NumericStringRoundTrip = StringFromInt == "314" && FString::FromInt(-12) == "-12";
		NameRoundTrip = StringFromName == Source && NameFromString == FName("CoverageName");
		TextRoundTrip = StringFromText == "CoverageText";
	}
}

namespace CastingTest
{
	// Observe the empty default: an empty string produces the None name.
	UFUNCTION()
	bool EmptyStringGivesNoneName()
	{
		FString Empty;
		FName NoneName = FName(Empty);
		return NoneName.IsNone();
	}

	// Observe the zero boundary: FromInt(0) formats to "0".
	UFUNCTION()
	FString FromIntZeroFormatsToString()
	{
		return FString::FromInt(0);
	}
}
/** @end */

/**
 * @begin default-f-string-property-applied
 * @summary A UObject carrier declares a default FString UPROPERTY through the `default` initialiser. The member reads back the applied default, stays non-empty, and copies independently of the original. The UPROPERTY name MyString.
 */
UCLASS()
class UDefaultStringCarrier : UObject
{
	UPROPERTY()
	FString MyString;

	UDefaultStringCarrier()
	{
		MyString = "Hello World";
	}

	/*
	 * Report the verification result: 42 when MyString holds the applied
	 * default, otherwise 1.
	 */
	UFUNCTION()
	int VerifyString()
	{
		if (MyString != "Hello World")
		{
			return 1;
		}
		return 42;
	}

	// Confirm the applied default reads back through VerifyString.
	UFUNCTION()
	bool VerifyStringReturnsSuccess()
	{
		return VerifyString() == 42;
	}

	// Confirm MyString is non-empty at the empty boundary.
	UFUNCTION()
	bool VerifyMyStringNotEmptyAtBoundary()
	{
		return MyString != "";
	}

	/*
	 * Confirm copying MyString and mutating the copy leaves the member
	 * unchanged.
	 */
	UFUNCTION()
	bool VerifyMyStringCopyIsIndependent()
	{
		FString Copy = MyString;
		Copy = "Other";
		if (MyString != "Hello World")
		{
			return false;
		}
		return Copy == "Other";
	}
}
/** @end */

/**
 * @begin f-string-interpolation-and-f-name-literal-runtime-values
 * @summary An actor builds strings through f-string interpolation and compares n"" FName literals against constructor-built names. The observers confirm the interpolated greeting and composite, the empty-name interpolation, and the.
 * @topic BeginPlay
 */
UCLASS()
class AFunctionalStringInterpolationActor : AActor
{
	UPROPERTY()
	FString Greeting;

	UPROPERTY()
	FString Composite;

	UPROPERTY()
	bool bFNameLiteralEqualsConstructor = false;

	UPROPERTY()
	bool bFNameLiteralIsCaseInsensitive = false;

	// Build the interpolated strings and evaluate the FName literal comparisons.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FString WhoName = "World";
		Greeting = FString::Format("Hello {}!", WhoName);

		int32 A = 1;
		int32 B = 2;
		int32 C = 3;
		Composite = FString::Format("{} {} in {}s", A, B, C);

		bFNameLiteralEqualsConstructor = (FName("Tag") == FName("Tag"));
		bFNameLiteralIsCaseInsensitive = (FName("tag") == FName("TAG"));
	}

	// Confirm the interpolated values and the FName literal comparisons hold.
	UFUNCTION()
	bool VerifyInterpolation()
	{
		if (Greeting != "Hello World!")
		{
			return false;
		}
		if (Composite != "1 2 in 3s")
		{
			return false;
		}
		if (!bFNameLiteralEqualsConstructor)
		{
			return false;
		}
		return bFNameLiteralIsCaseInsensitive;
	}

	// Interpolate an empty name and return the result.
	UFUNCTION()
	FString InterpolateEmptyWhoName()
	{
		FString WhoName = "";
		return FString::Format("Hello {}!", WhoName);
	}

	// Confirm an n"" tag literal is not NAME_None.
	UFUNCTION()
	bool VerifyFNameNoneNotTag()
	{
		return FName("Tag") != NAME_None;
	}
}
/** @end */

/**
 * @begin string-container-properties
 * @summary String-family members inside UE containers on an actor: TArray of FString, FName, and FText; TMap with string-family keys and values; and TSet of FString and FName. The observers confirm array order, empty text elements.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageFStringContainerActor : AActor
{
	UPROPERTY()
	TArray<FString> StringArray;

	UPROPERTY()
	TArray<FName> NameArray;

	UPROPERTY()
	TArray<FText> TextArray;

	UPROPERTY()
	TMap<FString, int> StringToIntMap;

	UPROPERTY()
	TMap<int, FString> IntToStringMap;

	UPROPERTY()
	TMap<int, FName> IntToNameMap;

	UPROPERTY()
	TMap<int, FText> IntToTextMap;

	UPROPERTY()
	TMap<FName, int> NameToIntMap;

	UPROPERTY()
	TSet<FString> StringSet;

	UPROPERTY()
	TSet<FName> NameSet;

	// Populate the string-family containers during actor begin.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StringArray.Add("First");
		StringArray.Add("Second");
		StringArray.Add("Third");

		NameArray.Add(FName("Alpha"));
		NameArray.Add(FName("Beta"));
		NameArray.Add(NAME_None);

		TextArray.Add(FText::FromString("Text1"));
		TextArray.Add(FText::FromString("Text2"));
		TextArray.Add(FText::FromString(""));

		StringToIntMap.Add("One", 1);
		StringToIntMap.Add("Two", 2);

		IntToStringMap.Add(10, "Ten");
		IntToStringMap.Add(20, "Twenty");

		IntToNameMap.Add(10, FName("TenName"));
		IntToNameMap.Add(20, FName("TwentyName"));

		IntToTextMap.Add(10, FText::FromString("TenText"));
		IntToTextMap.Add(20, FText::FromString("TwentyText"));

		NameToIntMap.Add(FName("First"), 100);
		NameToIntMap.Add(FName("Second"), 200);
		NameToIntMap.Add(NAME_None, 300);

		StringSet.Add("Apple");
		StringSet.Add("Banana");
		StringSet.Add("Apple");  // Duplicate

		NameSet.Add(FName("Tag1"));
		NameSet.Add(FName("Tag2"));
	}

	// Confirm the populated containers read back their expected contents.
	UFUNCTION()
	bool VerifyStringContainers()
	{
		if (StringArray.Num() != 3)
		{
			return false;
		}
		if (StringArray[0] != "First")
		{
			return false;
		}
		if (NameArray.Num() != 3)
		{
			return false;
		}
		if (NameArray[2] != NAME_None)
		{
			return false;
		}
		if (TextArray.Num() != 3)
		{
			return false;
		}
		if (!TextArray[2].IsEmpty())
		{
			return false;
		}
		if (StringToIntMap.Num() != 2)
		{
			return false;
		}
		if (IntToStringMap.Num() != 2)
		{
			return false;
		}
		if (NameToIntMap.Num() != 3)
		{
			return false;
		}
		if (StringSet.Num() != 2)
		{
			return false;
		}
		return NameSet.Num() == 2;
	}
}

UCLASS()
class ACoverageFStringContainerActorEmpty : AActor
{
	UPROPERTY()
	TArray<FString> StringArray;

	UPROPERTY()
	TSet<FString> StringSet;

	UPROPERTY()
	TMap<FString, int> StringToIntMap;

	// Confirm the sibling actor's string-family containers default to empty.
	UFUNCTION()
	bool VerifyEmptyContainersDefault()
	{
		if (StringArray.Num() != 0)
		{
			return false;
		}
		if (StringSet.Num() != 0)
		{
			return false;
		}
		return StringToIntMap.Num() == 0;
	}
}
/** @end */

/**
 * @begin string-family-declaration-defaults
 * @summary String-family members on a script actor keep the defaults declared in the UPROPERTY initialisers. The actor exposes FString, FName, and FText members with and without explicit defaults, and the observers confirm the.
 */
UCLASS()
class ACoverageFStringDefaultsActor : AActor
{
	UPROPERTY()
	FString StringValue = "Hello";

	UPROPERTY()
	FString EmptyString = "";

	UPROPERTY()
	FString NoDefaultString;

	UPROPERTY()
	FName NameValue = FName("MyName");

	UPROPERTY()
	FName EmptyName = FName("");

	UPROPERTY()
	FText TextValue;

	// Confirm every declared string-family default matches its initialiser.
	UFUNCTION()
	bool VerifyDefaultsMatchDeclaration()
	{
		if (StringValue != "Hello")
		{
			return false;
		}
		if (EmptyString != "")
		{
			return false;
		}
		if (NoDefaultString != "")
		{
			return false;
		}
		if (NameValue != FName("MyName"))
		{
			return false;
		}
		if (EmptyName != FName(""))
		{
			return false;
		}
		return TextValue.IsEmpty();
	}

	// Confirm the empty-boundary members stay empty at declaration time.
	UFUNCTION()
	bool VerifyEmptyFieldsStayEmpty()
	{
		if (EmptyString.Len() != 0)
		{
			return false;
		}
		if (NoDefaultString != "")
		{
			return false;
		}
		return EmptyName == FName("");
	}

	/*
	 * Confirm copying StringValue and mutating the copy leaves the member
	 * unchanged.
	 */
	UFUNCTION()
	bool VerifyStringValueCopyIsIndependent()
	{
		FString Copy = StringValue;
		Copy = "Other";
		if (StringValue != "Hello")
		{
			return false;
		}
		return Copy == "Other";
	}
}
/** @end */

/**
 * @begin string-family-replicated-properties
 * @summary String-family members on a replicating actor carry the net-property flags declared on their UPROPERTY. The replicated FString and FName hold non-empty initials, the FText is replicated with a RepNotify callback, and the.
 */
UCLASS()
class ACoverageFStringReplicationActor : AActor
{
	ACoverageFStringReplicationActor()
	{
		SetReplicates(true);
	}

	UPROPERTY(Replicated)
	FString ReplicatedString = "Initial";

	UPROPERTY(Replicated)
	FName ReplicatedName = FName("InitialName");

	UPROPERTY(ReplicatedUsing=OnRep_DisplayText)
	FText DisplayText;

	// RepNotify callback wired to DisplayText by ReplicatedUsing.
	UFUNCTION()
	void OnRep_DisplayText()
	{
	}

	// Confirm the replicated initials and the empty RepNotify text read back.
	UFUNCTION()
	bool VerifyReplicatedInitials()
	{
		if (ReplicatedString != "Initial")
		{
			return false;
		}
		if (ReplicatedName != FName("InitialName"))
		{
			return false;
		}
		return DisplayText.IsEmpty();
	}
}

UCLASS()
class ACoverageFStringReplicationActorUnreplicated : AActor
{
	ACoverageFStringReplicationActorUnreplicated()
	{
		SetReplicates(false);
	}

	UPROPERTY()
	FString ReplicatedString = "";

	UPROPERTY()
	FName ReplicatedName = NAME_None;

	UPROPERTY()
	FText DisplayText;
}
/** @end */

/**
 * @begin string-family-script-special-text-values
 * @summary A text member stores an escaped string built from newlines, tabs, quotes, and backslashes; a source member is grown to 1050 characters and converted to text. Both read back losslessly. The UPROPERTY names EscapedText.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageFStringSpecialTextActor : AActor
{
	UPROPERTY()
	FText EscapedText;

	UPROPERTY()
	FText LongText;

	UPROPERTY()
	FString LongTextSource;

	// Build the escaped text and the 1050-character source during actor begin.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EscapedText = FText::FromString("LineOne\nLineTwo\t\"Quote\"\\Slash");

		for (int i = 0; i < 1050; ++i)
		{
			LongTextSource += "t";
		}

		LongText = FText::FromString(LongTextSource);
	}

	// Confirm the 1050-character source and its text conversion both hold.
	UFUNCTION()
	bool VerifyLongTextLengthBoundary()
	{
		if (LongTextSource.Len() != 1050)
		{
			return false;
		}
		return LongText.ToString().Len() == 1050;
	}

	// Confirm the escaped text reads back with all escape sequences preserved.
	UFUNCTION()
	bool VerifyEscapedTextRoundTrip()
	{
		return EscapedText.ToString() == "LineOne\nLineTwo\t\"Quote\"\\Slash";
	}
}
/** @end */

/**
 * @begin string-family-write-round-trip
 * @summary String-family members on an actor round-trip writes through the reflected UPROPERTY: a script write is read back, then overwritten to empty. The name member starts as NAME_None and copies independently, and the text.
 */
UCLASS()
class ACoverageFStringWriteActor : AActor
{
	UPROPERTY()
	FString StringValue;

	UPROPERTY()
	FName NameValue;

	UPROPERTY()
	FText TextValue;

	// Write StringValue, read it back, then clear it to confirm both states.
	UFUNCTION()
	bool VerifyStringValueWriteRoundTrip()
	{
		StringValue = "Hello World";
		bool bHello = StringValue == "Hello World";
		StringValue = "";
		if (!bHello)
		{
			return false;
		}
		return StringValue.Len() == 0;
	}

	// Confirm NameValue defaults to NAME_None and copies independently.
	UFUNCTION()
	bool VerifyNameValueDefaultAndBoundary()
	{
		bool bDefaultNone = NameValue == NAME_None;
		NameValue = FName("TestName");
		FName Copy = NameValue;
		Copy = NAME_None;
		if (!bDefaultNone)
		{
			return false;
		}
		if (NameValue != FName("TestName"))
		{
			return false;
		}
		return Copy == NAME_None;
	}

	// Confirm TextValue defaults to empty.
	UFUNCTION()
	bool VerifyTextValueEmptyDefault()
	{
		return TextValue.IsEmpty();
	}
}
/** @end */

/**
 * @begin string-property-script-read-write-api-surface
 * @summary A script reads the initial string-family UPROPERTY values, then rewrites them in place and reads the rewritten values back. Each read reports a mask whose bits track the string, name, and text members, so the observers.
 */
UCLASS()
class ACoverageFStringScriptApiSurfaceActor : AActor
{
	UPROPERTY()
	FString StoredString = "InitialString";

	UPROPERTY()
	FName StoredName = FName("InitialName");

	UPROPERTY()
	FText StoredText;

	// Read the initial string, name, and text members into a bitmask.
	UFUNCTION()
	int ReadInitialState()
	{
		int Mask = 0;
		if (StoredString == "InitialString")
		{
			Mask |= 1;
		}
		if (StoredName == FName("InitialName"))
		{
			Mask |= 2;
		}
		if (StoredText.IsEmpty())
		{
			Mask |= 4;
		}
		return Mask;
	}

	/*
	 * Rewrite the string, name, and text members in place, then read them back
	 * into a bitmask.
	 */
	UFUNCTION()
	int RewriteAndReadState()
	{
		StoredString = "ScriptString";
		StoredName = FName("ScriptName");
		StoredText = FText::FromString("Script Text");

		int Mask = 0;
		if (StoredString == "ScriptString")
		{
			Mask |= 1;
		}
		if (StoredName == FName("ScriptName"))
		{
			Mask |= 2;
		}
		if (StoredText.ToString() == "Script Text")
		{
			Mask |= 4;
		}
		return Mask;
	}

	// Confirm the initial state reads back as 7.
	UFUNCTION()
	bool VerifyReadInitialState()
	{
		return ReadInitialState() == 7;
	}

	// Confirm the rewritten state reads back as 7.
	UFUNCTION()
	bool VerifyRewriteAndReadState()
	{
		return RewriteAndReadState() == 7;
	}

	// Confirm a local empty FText reports empty.
	UFUNCTION()
	bool VerifyLocalTextEmptyDefault()
	{
		FText Empty;
		return Empty.IsEmpty();
	}
}
/** @end */

/**
 * @begin string-special-values
 * @summary A script actor seeds string-family members with special values: an empty string, a 1024-character long string, escaped characters, unicode text, an empty name, a dotted name, and unicode text. The observer confirms the.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageFStringSpecialActor : AActor
{
	UPROPERTY()
	FString EmptyString;

	UPROPERTY()
	FString LongString;

	UPROPERTY()
	FString SpecialChars;

	UPROPERTY()
	FString UnicodeString;

	UPROPERTY()
	FName EmptyName;

	UPROPERTY()
	FName SpecialName;

	UPROPERTY()
	FText EmptyText;

	UPROPERTY()
	FText UnicodeText;

	// Seed the special string-family members during actor begin.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EmptyString = "";

		for (int i = 0; i < 1024; ++i)
		{
			LongString += "x";
		}

		SpecialChars = "Hello\nWorld\tTab\"Quote\"\\Backslash";

		UnicodeString = "Hello 世界 🌍";
		EmptyName = NAME_None;
		SpecialName = FName("Name.With.Dots-123");
		EmptyText = FText::FromString("");
		UnicodeText = FText::FromString("Text 世界");
	}

	/*
	 * Confirm the empty string, the 1024-character string, the empty name, and
	 * the empty text boundaries hold.
	 */
	UFUNCTION()
	bool VerifyEmptyAndLongBoundary()
	{
		if (EmptyString.Len() != 0)
		{
			return false;
		}
		if (LongString.Len() != 1024)
		{
			return false;
		}
		if (EmptyName != NAME_None)
		{
			return false;
		}
		return EmptyText.IsEmpty();
	}
}
/** @end */

/**
 * @begin string-default-preserves-comment-markers
 * @summary Comment markers appearing inside default string literals. The lexer must treat them as data rather than as the start of a comment, so both properties keep their full literal text.
 */
UCLASS()
class UCompilerStringDefaultCarrier : UObject
{
	UPROPERTY()
	FString Message;

	UPROPERTY()
	FString BlockText;

	UCompilerStringDefaultCarrier()
	{
		Message = "He said \"//not a comment\"";
		BlockText = "/*literal*/";
	}

	// Verifies that both defaults survived the lexer intact.
	UFUNCTION()
	int VerifyDefaults()
	{
		if (!(Message == "He said \"//not a comment\""))
		{
			return 10;
		}

		if (!(BlockText == "/*literal*/"))
		{
			return 20;
		}

		return 42;
	}

	// Observe that both defaults read back unchanged.
	UFUNCTION()
	bool CommentMarkersSurviveInsideLiterals()
	{
		if (VerifyDefaults() != 42)
		{
			return false;
		}

		if (Message != "He said \"//not a comment\"")
		{
			return false;
		}

		return BlockText == "/*literal*/";
	}

	// Observe that an empty string differs from both literals.
	UFUNCTION()
	bool EmptyStringDiffersFromCommentLiterals()
	{
		FString Empty;

		if (Empty.Len() != 0)
		{
			return false;
		}

		if (Empty == "He said \"//not a comment\"")
		{
			return false;
		}

		return Empty != "/*literal*/";
	}
}
/** @end */

/**
 * @begin name
 * @summary Observe the container API.
 * @topic JIT, Deferred
 */
// FName Name(const FString& Other); const FName NAME_None;
// const FName& Name = __STATIC_NAME(int Id);
// Inputs: Default construction, copy of n"Alpha", string "Alpha_1", and
// NAME_None as the empty interned name.
// Expected observations: Default Name() is NAME_None. Copy preserves
// identity. String constructor interns the text. NAME_None.IsNone is true.
// Boundary/ownership: FName construction interns text in the name table.
// __STATIC_NAME returns a reference to a compiler-assigned interned name.
// FName(); FName(const FName&); FName(const FString&); default is NAME_None,
// copy keeps identity, "Alpha_1" interns with plain Alpha and number 1.
bool ObserveNameNominal()
{
	FName DefaultName;
	FName Source = FName("Alpha");
	FName Copied(Source);
	FName FromString("Alpha_1");
	return DefaultName.IsNone() && Copied == Source && FromString.GetPlainNameString() == "Alpha" && FromString.GetNumber() == 1;
}
/** @end */

/**
 * @begin const-fname-name-none
 * @summary const FName NAME_None is the canonical empty interned name.
 * @topic JIT
 */
//

bool ObserveSurface016Nominal()
{
	FName None = NAME_None;
	return None.IsNone() && None == NAME_None;
}
/** @end */

/**
 * @begin static-name
 * @summary are interned identities the runner can compare.
 * @topic JIT
 */
//

bool ObserveSTATICNAMENominal()
{
	FName Literal = FName("Alpha");
	const FName NoneRef = NAME_None;
	return NoneRef.IsNone() && Literal != NAME_None && Literal == FName("Alpha");
}
/** @end */

/**
 * @begin assignment
 * @summary string buffer.
 * @topic JIT
 */
bool ObserveAssignmentNominal()
{
	FName Left = NAME_None;
	FName Right = FName("Alpha");
	Left = Right;
	FString Formatted = FString::Format("{}", Left);
	return Left == Right && Left != NAME_None && Formatted.Len() > 0;
}
/** @end */

/**
 * @begin add-assign
 * @summary string buffer.
 * @topic JIT, Deferred
 */
bool ObserveAddAssignNominal()
{
	FName Name = FName("Alpha");
	FString Combined = Name + "_Tail";
	FString Operand = "_Tail";
	Name += Operand;
	FString Empty = "";
	FString EmptyCombined = Name + Empty;
	return Combined == "Alpha_Tail" && Operand == "Alpha_Tail" && EmptyCombined == "Alpha";
}
/** @end */

/**
 * @begin set-number
 * @summary FName value.
 * @topic JIT
 */
bool ObserveSetNumberNominal()
{
	FName Name = FName("Alpha");
	int32 Before = Name.GetNumber();
	Name.SetNumber(1);
	int32 AfterFirst = Name.GetNumber();
	FString PlainAfter = Name.GetPlainNameString();
	Name.SetNumber(1);
	int32 AfterRepeat = Name.GetNumber();
	Name.SetNumber(0);
	int32 Restored = Name.GetNumber();
	return AfterFirst == 1 && AfterRepeat == 1 && Restored == 0 && PlainAfter == "Alpha" && Before == 0;
}
/** @end */

/**
 * @begin equality
 * @summary Verify Strings equality behavior.
 * @topic JIT
 */
bool ObserveEqualityNominal()
{
	FName Left = FName("Alpha");
	FName Right = FName("Alpha");
	FName Other = FName("Beta");
	bool bSame = Left == Right;
	bool bDifferent = Left == Other;
	bool bVsNone = Left == NAME_None;
	bool bNameEqualsString = Left == "Alpha";
	bool bNameNotEqualsOtherString = Left == "Beta";
	return bSame && !bDifferent && !bVsNone && bNameEqualsString && !bNameNotEqualsOtherString;
}
/** @end */

/**
 * @begin compare
 * @summary numeric suffix.
 * @topic JIT
 */
bool ObserveCompareNominal()
{
	FName Alpha = FName("Alpha");
	FName Beta = FName("Beta");
	int32 Self = Alpha.Compare(Alpha);
	int32 Ordered = Alpha.Compare(Beta);
	return Self == 0 && Ordered != 0;
}
/** @end */

/**
 * @begin is-none
 * @summary numeric suffix.
 * @topic JIT
 */
bool ObserveIsNoneNominal()
{
	bool bNoneIsNone = NAME_None.IsNone();
	bool bAlphaIsNone = FName("Alpha").IsNone();
	return bNoneIsNone && !bAlphaIsNone;
}
/** @end */

/**
 * @begin get-number
 * @summary numeric suffix.
 * @topic JIT, Deferred
 */
bool ObserveGetNumberNominal()
{
	FName Plain = FName("Alpha");
	int32 PlainNumber = Plain.GetNumber();
	FName Numbered = FName("Alpha_1");
	int32 NumberedValue = Numbered.GetNumber();
	return PlainNumber == 0 && NumberedValue == 1 && Numbered.GetPlainNameString() == "Alpha";
}
/** @end */

/**
 * @begin get-plain-name-string
 * @summary numeric suffix.
 * @topic JIT
 */
bool ObserveGetPlainNameStringNominal()
{
	FName Numbered = FName("Alpha_1");
	FString Plain = Numbered.GetPlainNameString();
	FString NonePlain = NAME_None.GetPlainNameString();
	return Plain == "Alpha" && NonePlain == "None";
}
/** @end */

/**
 * @begin is-equal
 * @summary numeric suffix.
 * @topic JIT
 */
bool ObserveIsEqualNominal()
{
	FName Alpha = FName("Alpha");
	FName Lower = FName("alpha");
	bool bIgnoreCase = Alpha.IsEqual(Lower);
	bool bDefaultEqualsSelf = Alpha.IsEqual(Alpha);
	bool bHonorSelf = Alpha.IsEqual(Alpha, false, true);
	bool bHonorBeta = Alpha.IsEqual(FName("Beta"), false, true);
	return bIgnoreCase && bDefaultEqualsSelf && bHonorSelf && !bHonorBeta;
}
/** @end */

/**
 * @begin get-hash
 * @summary numeric suffix.
 * @topic JIT
 */
bool ObserveGetHashNominal()
{
	FName Alpha = FName("Alpha");
	FName Same = FName("Alpha");
	FName Other = FName("Beta");
	uint AlphaHash = Alpha.GetHash();
	uint SameHash = Same.GetHash();
	uint OtherHash = Other.GetHash();
	return AlphaHash == SameHash && OtherHash != AlphaHash;
}
/** @end */
