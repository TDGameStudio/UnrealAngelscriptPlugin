#include "RuntimePreprocessorTestUtils.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	using namespace AngelscriptPreprocessorTestUtils;

	static FString BuildOrderedExpected()
	{
		const FText Pattern = FText::FromString(TEXT("{0}|{1}|{2}|{3}|{4}|{5}|{6}"));
		FFormatOrderedArguments Args;
		Args.Add(FFormatArgumentValue(int32(-7)));
		Args.Add(FFormatArgumentValue(uint32(42)));
		Args.Add(FFormatArgumentValue(int64(9000000000ll)));
		Args.Add(FFormatArgumentValue(uint64(15)));
		Args.Add(FFormatArgumentValue(float(3.25f)));
		Args.Add(FFormatArgumentValue(double(6.5)));
		Args.Add(FFormatArgumentValue(FText::FromString(TEXT("Alpha"))));
		return FText::Format(Pattern, Args).ToString().ReplaceCharWithEscapedChar();
	}

	static FString BuildNamedExpected()
	{
		const FText Pattern = FText::FromString(TEXT("{Int32}|{UInt32}|{Int64}|{UInt64}|{Float32}|{Float64}|{Text}"));
		FFormatNamedArguments Args;
		Args.Add(TEXT("Int32"), FFormatArgumentValue(int32(-7)));
		Args.Add(TEXT("UInt32"), FFormatArgumentValue(uint32(42)));
		Args.Add(TEXT("Int64"), FFormatArgumentValue(int64(9000000000ll)));
		Args.Add(TEXT("UInt64"), FFormatArgumentValue(uint64(15)));
		Args.Add(TEXT("Float32"), FFormatArgumentValue(float(3.25f)));
		Args.Add(TEXT("Float64"), FFormatArgumentValue(double(6.5)));
		Args.Add(TEXT("Text"), FFormatArgumentValue(FText::FromString(TEXT("Alpha"))));
		return FText::Format(Pattern, Args).ToString().ReplaceCharWithEscapedChar();
	}

	static FString BuildGenericExpected()
	{
		const FText Pattern = FText::FromString(TEXT("{0}|{1}"));
		FFormatOrderedArguments Args;
		Args.Add(FFormatArgumentValue(int32(-7)));
		Args.Add(FFormatArgumentValue(FText::FromString(TEXT("Alpha"))));
		return FText::Format(Pattern, Args).ToString().ReplaceCharWithEscapedChar();
	}

	inline static const FString GreetingKeyString = FString(TEXT("Greeting"));
	inline static const FTextKey GreetingKey = FTextKey(TEXT("Greeting"));
	inline static const FName CommentMetaDataId = FName(TEXT("Comment"));
	inline static const FString ExpectedNamespace = FString(TEXT("AS.Test.Namespace"));
	inline static const FString ExpectedGreeting = FString(TEXT("Hello"));
	inline static const FString ExpectedComment = FString(TEXT("Doc"));

	static FName MakeUniqueStringTableId()
	{
		return FName(*FString::Printf(
			TEXT("Angelscript.Test.StringTable.%s"),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits)));
	}

	static void UnregisterStringTableIfPresent(const FName TableId)
	{
		FStringTableRegistry::Get().UnregisterStringTable(TableId);
	}

	static FString BuildLocTableScript(const FName TableId)
	{
		FString LocTableSource = TEXT(R"AS(
			int LocTable_ReadBack()
			{
				const FName TableId = n"__TABLE_ID__";
				LOCTABLE_NEW(TableId, "__TABLE_NAMESPACE__");
				LOCTABLE_SETSTRING(TableId, "__GREETING_KEY__", "__GREETING_VALUE__");
				LOCTABLE_SETMETA(TableId, "__GREETING_KEY__", n"__COMMENT_META_ID__", "__COMMENT_VALUE__");

				FText Greeting = LOCTABLE(TableId, "__GREETING_KEY__");
				if (Greeting.IsEmpty())
				{
					return 0;
				}
				if (Greeting.ToString() != "__GREETING_VALUE__")
				{
					return 0;
				}
				return 1;
			}
			)AS");
		LocTableSource.ReplaceInline(TEXT("__TABLE_ID__"), *TableId.ToString(), ESearchCase::CaseSensitive);
		LocTableSource.ReplaceInline(TEXT("__TABLE_NAMESPACE__"), *ExpectedNamespace, ESearchCase::CaseSensitive);
		LocTableSource.ReplaceInline(TEXT("__GREETING_KEY__"), *GreetingKeyString, ESearchCase::CaseSensitive);
		LocTableSource.ReplaceInline(TEXT("__GREETING_VALUE__"), *ExpectedGreeting, ESearchCase::CaseSensitive);
		LocTableSource.ReplaceInline(TEXT("__COMMENT_META_ID__"), *CommentMetaDataId.ToString(), ESearchCase::CaseSensitive);
		LocTableSource.ReplaceInline(TEXT("__COMMENT_VALUE__"), *ExpectedComment, ESearchCase::CaseSensitive);
		return LocTableSource;
	}

	int32 CountFormatRewriteOccurrences(const FString& Haystack, const FString& Needle)
	{
		if (Needle.IsEmpty())
		{
			return 0;
		}

		int32 Count = 0;
		int32 SearchFrom = 0;
		while (true)
		{
			const int32 FoundAt = Haystack.Find(Needle, ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchFrom);
			if (FoundAt == INDEX_NONE)
			{
				break;
			}

			++Count;
			SearchFrom = FoundAt + Needle.Len();
		}

		return Count;
	}

	class FNativeStringProbe
	{
	public:
		FNativeStringProbe(FAutomationTestBase& InTest, const TCHAR* ModuleName, const FString& Source)
			: Test(InTest), Runtime(InTest)
		{
			FCompileObservation Observation;
			if (!Runtime.Compile(FName(ModuleName), FString(ModuleName) + TEXT(".as"), Source, Observation)) return;
			SDK = Runtime.CompiledOwner->GetScriptEngine();
			Engine = FAngelscriptEngine::TryGetByScriptEngine(SDK);
			Module = SDK->GetModule(TCHAR_TO_UTF8(ModuleName));
		}

		bool IsReady() const { return Module && Engine; }
		asIScriptEngine* GetScriptEngine() const { return SDK; }

		bool ExpectInt(const char* Entry, const TCHAR* Label, int32 Expected)
		{
			return Invoke(Entry, asEXECUTION_FINISHED, nullptr, [&](asIScriptContext& Context, int32 ReturnType)
			{
				if (!Test.TestEqual(TEXT("String probe return type"), ReturnType, int32(asTYPEID_INT32))) return false;
				const int32 Actual = int32(Context.GetReturnDWord());
				Test.AddInfo(FString::Printf(TEXT("NativeStringProbe %s Actual=%d Expected=%d"), UTF8_TO_TCHAR(Entry), Actual, Expected));
				return Test.TestEqual(Label, Actual, Expected);
			});
		}

		bool ExpectIndexException(const char* Entry, const TCHAR* Message)
		{
			return Invoke(Entry, asEXECUTION_EXCEPTION, nullptr, [&](asIScriptContext& Context, int32 ReturnType)
			{
				if (!Test.TestEqual(TEXT("Index exception probe returns void"), ReturnType, int32(asTYPEID_VOID))) return false;
				const char* Exception = Context.GetExceptionString();
				return Test.TestTrue(TEXT("FString opIndex out-of-bounds should keep the binding guard"),
					Exception && FString(UTF8_TO_TCHAR(Exception)).Contains(Message, ESearchCase::CaseSensitive));
			});
		}

		bool ExpectString(const char* Entry, const TCHAR* Label, const TCHAR* Expected, FString* Input = nullptr)
		{
			return Invoke(Entry, asEXECUTION_FINISHED, Input, [&](asIScriptContext& Context, int32 ReturnType)
			{
				const auto* Type = SDK->GetTypeInfoById(ReturnType);
				if (!Test.TestTrue(TEXT("FString return values should cross the AS/C++ boundary"),
					Type && FCStringAnsi::Strcmp(Type->GetName(), "FString") == 0)) return false;
				const auto* Result = static_cast<const FString*>(Context.GetReturnObject());
				return Test.TestNotNull(TEXT("FString return should be readable"), Result)
					&& Test.TestEqual(Label, *Result, FString(Expected));
			});
		}

	private:
		bool Invoke(const char* Entry, int32 ExpectedState, FString* Input,
			TFunctionRef<bool(asIScriptContext&, int32)> Check)
		{
			if (!IsReady()) return false;
			auto* Function = Module->GetFunctionByName(Entry);
			if (!Test.TestNotNull(TEXT("Original string probe is published"), Function)
				|| !Test.TestEqual(TEXT("String probe parameter count"), Function->GetParamCount(), Input ? asUINT(1) : asUINT(0)))
			{
				return false;
			}

			FAngelscriptEngineScope Scope(*Engine);
			asIScriptContext* Context = SDK->CreateContext();
			if (!Test.TestNotNull(TEXT("String probe VM context"), Context)) return false;
			ON_SCOPE_EXIT { Context->Release(); };
			if (!Test.TestEqual(TEXT("Prepare original string probe"), Context->Prepare(Function), int32(asSUCCESS))) return false;
			if (Input && !Test.TestEqual(TEXT("Set FString const-ref argument"),
				Context->SetArgAddress(0, Input), int32(asSUCCESS))) return false;
			return Test.TestEqual(TEXT("FString call should execute"), Context->Execute(), ExpectedState)
				&& Check(*Context, Function->GetReturnTypeId());
		}

		FAutomationTestBase& Test;
		FRuntimeLiteralFixture Runtime;
		asIScriptEngine* SDK = nullptr;
		FAngelscriptEngine* Engine = nullptr;
		asIScriptModule* Module = nullptr;
	};
}

TEST_CLASS_WITH_FLAGS(NativeStringBindings, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(FStringConstruction)
	{
		const FString Source = TEXT(R"AS(
			int VerifyConstructionContract()
			{
				FString Empty;
				FString Literal = "Hello";
				FString Copy = Literal;
				Copy.Append("!");
				return Empty.IsEmpty() && Literal == "Hello" && Copy == "Hello!" ? 1 : 0;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFString_ConstructionContract"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("VerifyConstructionContract",
			TEXT("FString should construct from default, literal, and copy paths"), 1)));
	}

	TEST_METHOD(FStringOperators)
	{
		const FString Source = TEXT(R"AS(
			int VerifyOperatorContract()
			{
				FString Value = "AB";
				Value += "C";
				return Value == "ABC" && Value.opCmp("ABD") < 0 && Value[1] == 0x42 ? 1 : 0;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFString_OperatorContract"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("VerifyOperatorContract",
			TEXT("FString equality, compare, concat-assign, and index operators should dispatch"), 1)));
	}

	TEST_METHOD(FStringOperatorIndexError)
	{
		const FString Source = TEXT(R"AS(
			void TriggerIndexOutOfBounds()
			{
				FString Value = "AB";
				int16 Character = Value[10];
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFString_IndexContract"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectIndexException("TriggerIndexOutOfBounds",
			TEXT("String index out of bounds"))));
	}

	TEST_METHOD(FStringTypeConcat)
	{
		const FString Source = TEXT(R"AS(
			int VerifyTypeConcatContract()
			{
				FString Value = "Count=" + 42 + " Name=" + FName("BoundName") + " Flag=" + true;
				FString Mutable = "Index=";
				Mutable += 7;
				Mutable
					.Append(" Flag=")
					.Append(true);

				FString ConvertedName(FName("ConvertedName"));
				FString DirectName = FName("DirectName").ToString();
				return Value.Contains("Count=42")
					&& Value.Contains("BoundName")
					&& Value.Contains("True")
					&& Mutable == "Index=7 Flag=True"
					&& ConvertedName == "ConvertedName"
					&& DirectName == "DirectName" ? 1 : 0;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFString_TypeConcatContract"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("VerifyTypeConcatContract",
			TEXT("FString mixed-type operators, append, implicit construction, and ToString should dispatch through FToStringHelper paths"), 1)));
	}

	TEST_METHOD(FStringStaticConstruction)
	{
		const FString Source = TEXT(R"AS(
			int VerifyStaticFunctionContract()
			{
				TArray<FString> Parts;
				Parts.Add("A");
				Parts.Add("B");
				FString Joined = FString::Join(Parts, ",");
				FString Formatted = FString::Format("{0}:{1}", "Value", 7);
				FString Applied = FString::ApplyFormat(255, "x");
				FString FromInt = FString::FromInt(42);
				return Joined == "A,B"
					&& Formatted == "Value:7"
					&& Applied.ToLower().Contains("ff")
					&& FromInt == "42" ? 1 : 0;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFString_StaticContract"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("VerifyStaticFunctionContract",
			TEXT("FString namespace/static helpers should resolve and dispatch"), 1)));
	}

	TEST_METHOD(FStringManipulationAndParsing)
	{
		const FString Source = TEXT(R"AS(
			int VerifyManipulationAndParsingContract()
			{
				FString Clean = "\t  Alpha-Beta  "
					.ConvertTabsToSpaces(2)
					.TrimStartAndEnd()
					.Replace("Beta", "Gamma", ESearchCase::CaseSensitive);

				TArray<FString> Parts;
				const int Count = Clean.ParseIntoArray(Parts, "-", true);

				bool bQuotesRemoved = false;
				const FString Unquoted = "\"Quoted\"".TrimQuotes(bQuotesRemoved);

				return Clean == "Alpha-Gamma"
					&& Count == 2
					&& Parts[0] == "Alpha"
					&& Parts[1] == "Gamma"
					&& bQuotesRemoved
					&& Unquoted == "Quoted" ? 1 : 0;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFString_ManipulationAndParsingContract"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("VerifyManipulationAndParsingContract",
			TEXT("FString manipulation and parsing callables should dispatch"), 1)));
	}

	TEST_METHOD(ReturnFString)
	{
		const FString Source = TEXT(R"AS(
			FString MakeReturnedString()
			{
				return FString::Format("{0}-{1}", "Return", 7);
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFString_ReturnContract"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectString("MakeReturnedString",
			TEXT("Returned FString content"), TEXT("Return-7"))));
	}

	TEST_METHOD(PassFString)
	{
		const FString Source = TEXT(R"AS(
			FString EchoWithSuffix(const FString& in Value)
			{
				return Value + "_AS";
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFString_PassContract"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		FString Input = TEXT("Native");
		ASSERT_THAT(IsTrue(Probe.ExpectString("EchoWithSuffix",
			TEXT("FString const-ref input should reach script and return"), TEXT("Native_AS"), &Input)));
	}

	TEST_METHOD(FNameConstruction)
	{
		const FString Source = TEXT(R"AS(
			int FName_ConstructAndIsNone()
			{
				FName N = n"TestName";
				return N.IsNone() ? 0 : 1;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFName_Ctor"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("FName_ConstructAndIsNone",
			TEXT("Constructed FName is not None"), 1)));
	}

	TEST_METHOD(FNameNone)
	{
		const FString Source = TEXT(R"AS(
			int FName_NoneIsNone()
			{
				FName N;
				return N.IsNone() ? 1 : 0;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFName_None"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("FName_NoneIsNone",
			TEXT("Default FName is None"), 1)));
	}

	TEST_METHOD(FNameEquality)
	{
		const FString Source = TEXT(R"AS(
			int FName_EqualityCheck()
			{
				FName A = n"Hello";
				FName B = n"Hello";
				return (A == B) ? 1 : 0;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFName_Equal"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("FName_EqualityCheck",
			TEXT("Same FName values are equal"), 1)));
	}

	TEST_METHOD(FNameToString)
	{
		const FString Source = TEXT(R"AS(
			int FName_ToStringLen()
			{
				FName N = n"TestName";
				FString S = N.ToString();
				return S.Len();
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASFName_ToString"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("FName_ToStringLen",
			TEXT("FName ToString length is 8"), 8)));
	}


	TEST_METHOD(FormatString_AfterPreviousEngineDestroyed_StillWorks)
	{
		{
			const FString Source = TEXT(R"AS(
				int Test()
				{
					FString R = FString::Format("{0}", "Hello");
					return (R == "Hello") ? 1 : 0;
				}
				)AS");
			FNativeStringProbe EngineA(*TestRunner, TEXT("ASFStringFormatMultiEngine_A"), Source);
			ASSERT_THAT(IsTrue(EngineA.IsReady(), TEXT("FormatMultiEngine: engine A should compile the original script")));
			ASSERT_THAT(IsTrue(EngineA.ExpectInt("Test", TEXT("FormatMultiEngine: FString::Format in engine A should return 1 ('Hello' matched)"), 1)));
		}

		const FString Source = TEXT(R"AS(
				int Test()
				{
					FString R = FString::Format("{0}", "Hello");
					return (R == "Hello") ? 1 : 0;
				}
				)AS");
		FNativeStringProbe EngineB(*TestRunner, TEXT("ASFStringFormatMultiEngine_B"), Source);
		ASSERT_THAT(IsTrue(EngineB.IsReady(), TEXT("FormatMultiEngine: engine B should compile after A's teardown")));
		ASSERT_THAT(IsTrue(EngineB.ExpectInt("Test", TEXT("FormatMultiEngine: FString::Format in engine B (post engine-A teardown) should return 1"), 1)));
	}

	TEST_METHOD(FormatString_TwoEnginesConcurrent_NoCrossContamination)
	{
		const FString SourceA = TEXT(R"AS(
			int Test()
			{
				FString R = FString::Format("{0}", "AAA");
				return (R == "AAA") ? 1 : 0;
			}
			)AS");
		const FString SourceB = TEXT(R"AS(
			int Test()
			{
				FString R = FString::Format("{0}", "BBB");
				return (R == "BBB") ? 1 : 0;
			}
			)AS");
		FNativeStringProbe EngineA(*TestRunner, TEXT("ASFStringFormatMultiEngine_ConcA"), SourceA);
		FNativeStringProbe EngineB(*TestRunner, TEXT("ASFStringFormatMultiEngine_ConcB"), SourceB);
		ASSERT_THAT(IsTrue(EngineA.IsReady(), TEXT("FormatMultiEngine: engine A can coexist with B")));
		ASSERT_THAT(IsTrue(EngineB.IsReady(), TEXT("FormatMultiEngine: engine B can coexist with A")));
		ASSERT_THAT(IsTrue(EngineA.GetScriptEngine() != EngineB.GetScriptEngine(),
			TEXT("Concurrent format probes should own different SDK engines")));
		ASSERT_THAT(IsTrue(EngineA.ExpectInt("Test", TEXT("FormatMultiEngine concurrent: engine A's Format returns 1 even with engine B alive"), 1)));
		ASSERT_THAT(IsTrue(EngineB.ExpectInt("Test", TEXT("FormatMultiEngine concurrent: engine B's Format returns 1 even with engine A alive"), 1)));
	}

	TEST_METHOD(FTextOrderedFormat)
	{
		FString Source = TEXT(R"AS(
			int OrderedFormat_Match()
			{
				TArray<FFormatArgumentValue> OrderedArgs;
				OrderedArgs.Add(FFormatArgumentValue(int32(-7)));
				OrderedArgs.Add(FFormatArgumentValue(uint32(42)));
				OrderedArgs.Add(FFormatArgumentValue(int64(9000000000)));
				OrderedArgs.Add(FFormatArgumentValue(uint64(15)));
				OrderedArgs.Add(FFormatArgumentValue(float32(3.25)));
				OrderedArgs.Add(FFormatArgumentValue(float64(6.5)));
				OrderedArgs.Add(FFormatArgumentValue(FText::FromString("Alpha")));

				FText Result = FText::Format(FText::FromString("{0}|{1}|{2}|{3}|{4}|{5}|{6}"), OrderedArgs);
				if (Result.ToString() == "__ORDERED_EXPECTED__")
				{
					return 1;
				}
				return 0;
			}
			)AS");
		const FString Expected = BuildOrderedExpected();
		Source.ReplaceInline(TEXT("__ORDERED_EXPECTED__"), *Expected, ESearchCase::CaseSensitive);
		FNativeStringProbe Probe(*TestRunner, TEXT("ASTextFormatting_OrderedFormat"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original FText format script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("OrderedFormat_Match",
			TEXT("Ordered FFormatArgumentValue args should produce expected FText::Format output"), 1)));
	}

	TEST_METHOD(FTextNamedFormat)
	{
		FString Source = TEXT(R"AS(
			int NamedFormat_Match()
			{
				TMap<FString, FFormatArgumentValue> NamedArgs;
				NamedArgs.Add("Int32", FFormatArgumentValue(int32(-7)));
				NamedArgs.Add("UInt32", FFormatArgumentValue(uint32(42)));
				NamedArgs.Add("Int64", FFormatArgumentValue(int64(9000000000)));
				NamedArgs.Add("UInt64", FFormatArgumentValue(uint64(15)));
				NamedArgs.Add("Float32", FFormatArgumentValue(float32(3.25)));
				NamedArgs.Add("Float64", FFormatArgumentValue(float64(6.5)));
				NamedArgs.Add("Text", FFormatArgumentValue(FText::FromString("Alpha")));

				FText Result = FText::Format(FText::FromString("{Int32}|{UInt32}|{Int64}|{UInt64}|{Float32}|{Float64}|{Text}"), NamedArgs);
				if (Result.ToString() == "__NAMED_EXPECTED__")
				{
					return 1;
				}
				return 0;
			}
			)AS");
		const FString Expected = BuildNamedExpected();
		Source.ReplaceInline(TEXT("__NAMED_EXPECTED__"), *Expected, ESearchCase::CaseSensitive);
		FNativeStringProbe Probe(*TestRunner, TEXT("ASTextFormatting_NamedFormat"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original FText format script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("NamedFormat_Match",
			TEXT("Named FFormatArgumentValue args should produce expected FText::Format output"), 1)));
	}

	TEST_METHOD(FTextGenericFormat)
	{
		FString Source = TEXT(R"AS(
			int GenericFormat_Match()
			{
				FText Result = FText::Format(FText::FromString("{0}|{1}"), int32(-7), FText::FromString("Alpha"));
				return Result.ToString() == "__GENERIC_EXPECTED__" ? 1 : 0;
			}
			)AS");
		const FString Expected = BuildGenericExpected();
		Source.ReplaceInline(TEXT("__GENERIC_EXPECTED__"), *Expected, ESearchCase::CaseSensitive);
		FNativeStringProbe Probe(*TestRunner, TEXT("ASTextFormatting_GenericFormat"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original FText format script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("GenericFormat_Match",
			TEXT("Generic FText::Format should marshal primitive and FText wildcard arguments"), 1)));
	}

	TEST_METHOD(LocTableLookup)
	{
		const FName TableId = MakeUniqueStringTableId();
		ON_SCOPE_EXIT { UnregisterStringTableIfPresent(TableId); };
		UnregisterStringTableIfPresent(TableId);

		const FString LocTableSource = BuildLocTableScript(TableId);

		FNativeStringProbe Probe(*TestRunner, TEXT("ASStringTable_LocTableCompat"), LocTableSource);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Original string-table script should compile and publish")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("LocTable_ReadBack", TEXT("LOCTABLE reads back expected localized text"), 1)));

		// Verify C++ registry state after script execution
		FStringTableConstPtr StringTable = FStringTableRegistry::Get().FindStringTable(TableId);
		ASSERT_THAT(IsNotNull(
			StringTable.Get(),
			TEXT("[StringTable] registered string table exists in FStringTableRegistry")));

		if (StringTable.Get() != nullptr)
		{
			FString SourceString;
			const bool bHasSourceString = StringTable->GetSourceString(GreetingKey, SourceString);
			ASSERT_THAT(IsTrue(
				bHasSourceString,
				TEXT("[StringTable] Greeting source string is addressable in registry")));
			ASSERT_THAT(AreEqual(
				ExpectedGreeting,
				SourceString,
				TEXT("[StringTable] Greeting source string contents match")));

			const FString MetaData = StringTable->GetMetaData(GreetingKey, CommentMetaDataId);
			ASSERT_THAT(AreEqual(
				ExpectedComment,
				MetaData,
				TEXT("[StringTable] Greeting metadata payload matches")));
		}

		ASSERT_THAT(IsNotNull(
			FStringTableRegistry::Get().FindStringTable(TableId).Get(),
			TEXT("[StringTable] registered table alive before explicit registry cleanup")));
	}

	TEST_METHOD(FormatStringRewriteProducesExpectedOutput)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		using namespace PreprocessorTestHelpers;
		const FName ModuleName(TEXT("Tests.Compiler.FormatStringRewriteProducesExpectedOutput"));
		const FString RelativePath(TEXT("Tests/Compiler/FormatStringRewriteProducesExpectedOutput.as"));
		const FString Source = TEXT(R"AS(
	int Entry()
	{
		float Value = 12.34f;
		int Score = 0;

		if (f"{{Alpha}}" == "{Alpha}")
		{
			Score += 1000;
		}

		if (f"{20 + 1}" == "21")
		{
			Score += 100;
		}

		if (f"{21 =}" == "21 = 21")
		{
			Score += 10;
		}

		if (f"{255 :#06x}" == "0x00ff")
		{
			Score += 4;
		}

		if (f"{Value :.1f}" == "12.3")
		{
			Score += 2;
		}

		if (f"{Value =:.1f}" == "Value = 12.3")
		{
			Score += 1;
		}

		return Score;
	}
	)AS");
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FFixtureFile File(RelativePath, Source);
		const FResult Preprocessed = RunPreprocess(Runtime, File);
		ASSERT_THAT(IsTrue(Preprocessed.bSuccess, TEXT("Format rewrite should preprocess successfully")));
		ASSERT_THAT(AreEqual(0, Preprocessed.ErrorCount, TEXT("Format rewrite should emit no preprocessing errors")));
		ASSERT_THAT(AreEqual(0, Preprocessed.AllDiagnostics.Num(), TEXT("Format rewrite should emit no preprocessing diagnostics")));
		ASSERT_THAT(AreEqual(1, Preprocessed.Modules.Num(), TEXT("Format rewrite should produce one module")));
		const auto* Module = Preprocessed.FindModule(ModuleName.ToString());
		ASSERT_THAT(IsNotNull(Module, TEXT("Format rewrite should preserve the expected module name")));
		const FString ProcessedCode = Preprocessed.JoinedCode(*Module);
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT(".AppendChar('{')")),
			TEXT("Format string rewrite test case should materialize escaped opening braces in processed code")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT(".AppendChar('}')")),
			TEXT("Format string rewrite test case should materialize escaped closing braces in processed code")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("\"21 = \"+(21)")),
			TEXT("Format string rewrite test case should rewrite equals expansion into an explicit label prefix")));
		ASSERT_THAT(AreEqual(
			3,
			CountFormatRewriteOccurrences(ProcessedCode, TEXT("FString::ApplyFormat((")),
			TEXT("Format string rewrite test case should produce three ApplyFormat calls for both specifier paths")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("\"#06x\"")),
			TEXT("Format string rewrite test case should preserve the hex format specifier in processed code")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("\".1f\"")),
			TEXT("Format string rewrite test case should preserve the decimal precision format specifier in processed code")));


		FCompileObservation Observation;
		ASSERT_THAT(IsTrue(Runtime.Compile(ModuleName, RelativePath, Source, Observation),
			TEXT("Format string rewrite test case should compile through the normal preprocessor pipeline")));
		ASSERT_THAT(IsTrue(Observation.bUsedPreprocessor, TEXT("Format rewrite compile should use preprocessing")));
		ASSERT_THAT(AreEqual(0, Observation.Diagnostics.Num(), TEXT("Format rewrite compile should emit no diagnostics")));
		int32 EntryResult = 0;
		ASSERT_THAT(IsTrue(ExecuteIntFunction(&Runtime, RelativePath, ModuleName, TEXT("int Entry()"), EntryResult),
			TEXT("Format string rewrite test case should execute the compiled Entry function")));
		ASSERT_THAT(AreEqual(1117, EntryResult, TEXT("Escaped braces, interpolation, labels and specifiers should execute")));
	}

	TEST_METHOD(CharacterLiteralOptionUsesDecodedCodePoints)
	{
		const FString Source = TEXT(R"AS(
			int VerifyDecodedCharacterLiterals()
			{
				return 'A' == 65 && '\n' == 10 && '\u263A' == 9786
					&& '\U0001F642' == 128578 && 'Az' == 65 ? 1 : 0;
			}
			)AS");
		FNativeStringProbe Probe(*TestRunner, TEXT("ASDecodedCharacterLiterals"), Source);
		ASSERT_THAT(IsTrue(Probe.IsReady(), TEXT("Character literal probe should compile")));
		ASSERT_THAT(IsTrue(Probe.ExpectInt("VerifyDecodedCharacterLiterals", TEXT("Decode character literals as code points"), 1)));
	}
};
#endif
