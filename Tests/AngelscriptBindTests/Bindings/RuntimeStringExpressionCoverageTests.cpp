#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;

struct FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	template<typename T>
	void ExpectGlobalReturn(asIScriptModule& Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		FBoundValueVmInvoker Invoker(*TestRunner, Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid()));
		if (!Invoker.IsValid()) return;
		T Actual{};
		if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, int32>)
			Actual = Invoker.CallAndReturn(T{});
		else
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Actual)));
		ASSERT_THAT(AreEqual(Expected, Actual, Message));
	}

	void ExpectCompileRejection(const TCHAR* Name, const FString& Source, const TCHAR* ExpectedDiagnostic)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Path = FString(Name) + TEXT(".as");
		const bool bCompiled = Runtime.Compile(FName(Name), Path, Source, Observation);
		TestRunner->AddInfo(FString::Printf(TEXT("OriginalExpressionBoundary %s Compiled=%d"), Name, bCompiled));
		ASSERT_THAT(IsFalse(bCompiled, TEXT("Observe the original rejection contract")));
		const FString LocatedDiagnostic = FString(Name) + ExpectedDiagnostic;
		ASSERT_THAT(IsTrue(Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
		{
			return Diagnostic.bIsError && Diagnostic.Message.Contains(LocatedDiagnostic, ESearchCase::CaseSensitive);
		}), *LocatedDiagnostic));
	}

	void ExpectClassMemberException(asIScriptModule& Module, const TCHAR* Declaration)
	{
		auto* Function = FindOriginalGlobal(Module, Declaration);
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Module.GetEngine());
		if (!TestRunner->TestNotNull(Declaration, Function) || !TestRunner->TestNotNull(TEXT("Resolve the Runtime"), Owner)) return;
		FAngelscriptEngineScope Scope(*Owner);
		asIScriptContext* Context = Module.GetEngine()->CreateContext();
		if (!TestRunner->TestNotNull(TEXT("Create a context for the original execution"), Context)) return;
		ON_SCOPE_EXIT { Context->Release(); };
		if (!TestRunner->TestEqual(TEXT("Prepare the original class member call"), Context->Prepare(Function), int32(asSUCCESS))) return;
		const int32 Result = Context->Execute();
		const char* Exception = Context->GetExceptionString();
		const int32 Line = Context->GetExceptionLineNumber();
		TestRunner->AddInfo(FString::Printf(TEXT("OriginalClassExpression %s Result=%d Line=%d Exception=%s"),
			Declaration, Result, Line, UTF8_TO_TCHAR(Exception ? Exception : "")));
		TestRunner->TestEqual(Declaration, Result, int32(asEXECUTION_EXCEPTION));
		TestRunner->TestTrue(TEXT("Original exception reports a positive source line"), Line > 0);
		TestRunner->TestTrue(TEXT("Original null access reason"), Exception && FString(UTF8_TO_TCHAR(Exception)).Contains(TEXT("Null pointer access")));
	}

	void LocalDeclarations()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
		FString LocalDefaultInit()
		{
			FString Value = "Hello";
			return Value;
		}

		FString LocalDeferredInit()
		{
			FString Value;
			Value = "World";
			return Value;
		}

		FString LocalConst()
		{
			const FString Value = "Const";
			return Value;
		}

		FString LocalEmpty()
		{
			FString Value = "";
			return Value;
		}

		FString LocalDefaultString()
		{
			FString Value;
			return Value;
		}

		FName LocalName()
		{
			FName Value = FName("MyName");
			return Value;
		}

		FName LocalNameDefault()
		{
			FName Value;
			return Value;
		}

		FName LocalNameConst()
		{
			const FName Value = FName("ConstName");
			return Value;
		}

		FString LocalNameToString()
		{
			FName Value = FName("Convert");
			return Value.ToString();
		}

		FString LocalTextToString()
		{
			FText Value = FText::FromString("Visible Text");
			return Value.ToString();
		}

		FString LocalTextDefaultToString()
		{
			FText Value;
			return Value.ToString();
		}

		FString LocalTextConstToString()
		{
			const FText Value = FText::FromString("Const Text");
			return Value.ToString();
		}

		FString AutoStringLiteral()
		{
			auto Value = "AutoText";
			return Value;
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringExpr_LocalDecl"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_LocalDecl") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("Original string expression source reaches SDK publication")));
		if (!Module) return;

		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalDefaultInit()"), FString(TEXT("Hello")), TEXT("local FString with default initializer"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalDeferredInit()"), FString(TEXT("World")), TEXT("local FString declared then assigned"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalConst()"), FString(TEXT("Const")), TEXT("local const FString"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalEmpty()"), FString(TEXT("")), TEXT("local FString empty"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalDefaultString()"), FString(TEXT("")), TEXT("local default FString should be empty"));
		ExpectGlobalReturn<FName>(*Module, TEXT("FName LocalName()"), FName(TEXT("MyName")), TEXT("local FName"));
		ExpectGlobalReturn<FName>(*Module, TEXT("FName LocalNameDefault()"), NAME_None, TEXT("local default FName should be NAME_None"));
		ExpectGlobalReturn<FName>(*Module, TEXT("FName LocalNameConst()"), FName(TEXT("ConstName")), TEXT("local const FName"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalNameToString()"), FString(TEXT("Convert")), TEXT("FName.ToString()"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalTextToString()"), FString(TEXT("Visible Text")), TEXT("local FText converted to FString"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalTextDefaultToString()"), FString(TEXT("")), TEXT("local default FText converted to empty FString"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LocalTextConstToString()"), FString(TEXT("Const Text")), TEXT("local const FText converted to FString"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString AutoStringLiteral()"), FString(TEXT("AutoText")), TEXT("auto should infer FString from a string literal"));
	}

	void GlobalConstDeclarations()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
		const FString GConstString = "Global";
		const FName GConstName = FName("GlobalName");
		const FText GConstText;

		FString GetGlobalString()
		{
			return GConstString;
		}

		FName GetGlobalName()
		{
			return GConstName;
		}

		FString GetGlobalText()
		{
			return GConstText.ToString();
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringExpr_GlobalConst"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_GlobalConst") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("Original string expression source reaches SDK publication")));
		if (!Module) return;

		ExpectGlobalReturn<FString>(*Module, TEXT("FString GetGlobalString()"), FString(TEXT("Global")), TEXT("global const FString"));
		ExpectGlobalReturn<FName>(*Module, TEXT("FName GetGlobalName()"), FName(TEXT("GlobalName")), TEXT("global const FName"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString GetGlobalText()"), FString(TEXT("")), TEXT("global const FText default construction"));
	}

	void StringOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
		FString OpAssignment()
		{
			FString a = "First";
			FString b = a;
			return b;
		}

		FString OpConcatenation()
		{
			return "Hello" + " " + "World";
		}

		FString OpConcatAssignment()
		{
			FString s = "Hello";
			s += " World";
			return s;
		}

		bool OpEquals()
		{
			return "Test" == "Test";
		}

		bool OpNotEquals()
		{
			return "ABC" != "XYZ";
		}

		bool OpLessThan()
		{
			return "AAA" < "BBB";
		}

		bool OpGreaterThan()
		{
			return "ZZZ" > "AAA";
		}

		bool OpLessEqual()
		{
			return "AAA" <= "AAA";
		}

		bool OpGreaterEqual()
		{
			return "BBB" >= "AAA";
		}

		int OpIndex()
		{
			FString s = "AZ";
			return s[1];
		}

		bool OpNameEquals()
		{
			FName a = FName("Test");
			FName b = FName("Test");
			return a == b;
		}

		bool OpNameNotEquals()
		{
			FName a = FName("Alpha");
			FName b = FName("Beta");
			return a != b;
		}

		bool OpNameEqualsString()
		{
			FName a = FName("StringMatch");
			return a.ToString() == "StringMatch";
		}

		bool OpNameReassignmentKeepsPreviousCopiesStable()
		{
			FName original = FName("Original");
			FName copy = original;
			original = FName("Updated");
			return copy == FName("Original") && original == FName("Updated");
		}

		bool OpTextIdentical()
		{
			FText a = FText::FromString("Display");
			FText b = FText::FromString("Display");
			return !a.IdenticalTo(b);
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringExpr_Operators"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_Operators") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("Original string expression source reaches SDK publication")));
		if (!Module) return;

		ExpectGlobalReturn<FString>(*Module, TEXT("FString OpAssignment()"), FString(TEXT("First")), TEXT("string assignment"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString OpConcatenation()"), FString(TEXT("Hello World")), TEXT("string concatenation (+)"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString OpConcatAssignment()"), FString(TEXT("Hello World")), TEXT("string concat assignment (+=)"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpEquals()"), true, TEXT("string =="));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpNotEquals()"), true, TEXT("string !="));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpLessThan()"), true, TEXT("string <"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpGreaterThan()"), true, TEXT("string >"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpLessEqual()"), true, TEXT("string <="));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpGreaterEqual()"), true, TEXT("string >="));
		ExpectGlobalReturn<int32>(*Module, TEXT("int OpIndex()"), static_cast<int32>(TCHAR('Z')), TEXT("string index operator"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpNameEquals()"), true, TEXT("FName =="));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpNameNotEquals()"), true, TEXT("FName !="));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpNameEqualsString()"), true, TEXT("FName.ToString() == FString-compatible literal"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpNameReassignmentKeepsPreviousCopiesStable()"), true, TEXT("FName value reassignment should not mutate previous copies"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool OpTextIdentical()"), true, TEXT("FText.IdenticalTo keeps UE identity semantics for separate FromString values"));
	}

	void StringLiterals()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
		FString LiteralBasic()
		{
			return "Hello World";
		}

		FString LiteralEmpty()
		{
			return "";
		}

		FString LiteralNewline()
		{
			return "Line1\nLine2";
		}

		FString LiteralTab()
		{
			return "A\tB";
		}

		FString LiteralQuote()
		{
			return "Say \"Hi\"";
		}

		FString LiteralBackslash()
		{
			return "C:\\Path\\File";
		}

		FString LiteralUnicode()
		{
			return "Hello 世界";
		}

		FName LiteralName()
		{
			return FName("TestName");
		}

		FString LiteralLong()
		{
			FString s = "";
			for (int i = 0; i < 1100; ++i)
			{
				s += "x";
			}
			return s;
		}

		int LiteralLongLength()
		{
			return LiteralLong().Len();
		}

		FString LiteralTextConstructor()
		{
			return FText::FromString("TextLiteral").ToString();
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringExpr_Literals"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_Literals") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("Original string expression source reaches SDK publication")));
		if (!Module) return;

		ExpectGlobalReturn<FString>(*Module, TEXT("FString LiteralBasic()"), FString(TEXT("Hello World")), TEXT("basic string literal"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LiteralEmpty()"), FString(TEXT("")), TEXT("empty string literal"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LiteralNewline()"), FString(TEXT("Line1\nLine2")), TEXT("newline escape sequence"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LiteralTab()"), FString(TEXT("A\tB")), TEXT("tab escape sequence"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LiteralQuote()"), FString(TEXT("Say \"Hi\"")), TEXT("quote escape sequence"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LiteralBackslash()"), FString(TEXT("C:\\Path\\File")), TEXT("backslash escape sequence"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LiteralUnicode()"), FString(TEXT("Hello 世界")), TEXT("Unicode literal"));
		ExpectGlobalReturn<FName>(*Module, TEXT("FName LiteralName()"), FName(TEXT("TestName")), TEXT("FName literal (FName(\"\"))"));
		ExpectGlobalReturn<int32>(*Module, TEXT("int LiteralLongLength()"), 1100, TEXT("long string literal-equivalent construction"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString LiteralTextConstructor()"), FString(TEXT("TextLiteral")), TEXT("FText literal via FromString"));
	}

	void StringConversions()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
		FName StringToName()
		{
			FString s = "Convert";
			return FName(s);
		}

		FString NameToString()
		{
			FName n = FName("MyName");
			return n.ToString();
		}

		FString TextToString()
		{
			FText t = FText::FromString("TextValue");
			return t.ToString();
		}

		FString StringToTextToString()
		{
			FString s = "FromString";
			FText t = FText::FromString(s);
			return t.ToString();
		}

		FString IntToString()
		{
			int x = 123;
			return FString::FromInt(x);
		}

		FString FloatToString()
		{
			return FString::SanitizeFloat(2.5);
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringExpr_Conversion"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_Conversion") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("Original string expression source reaches SDK publication")));
		if (!Module) return;

		ExpectGlobalReturn<FName>(*Module, TEXT("FName StringToName()"), FName(TEXT("Convert")), TEXT("FString -> FName"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString NameToString()"), FString(TEXT("MyName")), TEXT("FName -> FString"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString TextToString()"), FString(TEXT("TextValue")), TEXT("FText -> FString"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString StringToTextToString()"), FString(TEXT("FromString")), TEXT("FString -> FText -> FString"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString IntToString()"), FString(TEXT("123")), TEXT("int -> FString"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString FloatToString()"), FString(TEXT("2.5")), TEXT("float -> FString"));
	}

	void NameAndTextSpecificOperations()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
		bool DefaultNameIsNone()
		{
			FName Value;
			return Value.IsNone();
		}

		FString PlainNameString()
		{
			FName Value = FName("Plain_17");
			return Value.GetPlainNameString();
		}

		bool NameCaseInsensitiveEquality()
		{
			FName Lower = FName("display");
			FName Upper = FName("DISPLAY");
			return Lower.IsEqual(Upper);
		}

		bool NameCaseSensitiveInequality()
		{
			FName Lower = FName("display");
			FName Upper = FName("DISPLAY");
			return !Lower.IsEqual(Upper, false);
		}

		bool NameCompareOrdersValues()
		{
			FName Alpha = FName("Alpha");
			FName Beta = FName("Beta");
			return Alpha.Compare(Beta) < 0 && Beta.Compare(Alpha) > 0;
		}

		bool NameHashIsStable()
		{
			FName Value = FName("StableHash");
			return Value.GetHash() == Value.GetHash();
		}

		bool TextFromStringState()
		{
			FText Value = FText::FromString("State");
			return Value.IsInitializedFromString() && !Value.IsEmpty();
		}

		bool CultureInvariantTextState()
		{
			FText Value = FText::AsCultureInvariant("Invariant");
			return Value.IsCultureInvariant() && Value.ToString() == "Invariant";
		}

		FString TextFromName()
		{
			return FText::FromName(FName("NameText")).ToString();
		}

		FString TextFormatOrdered()
		{
			FText Pattern = FText::FromString("{0}:{1}");
			return FText::Format(Pattern, FText::FromString("A"), 7).ToString();
		}

		int TextFormatPatternParameterCount()
		{
			TArray<FString> Names;
			FText::GetFormatPatternParameters(FText::FromString("{First}-{Second}"), Names);
			return Names.Num();
		}

		FString TextJoin()
		{
			TArray<FText> Parts;
			Parts.Add(FText::FromString("A"));
			Parts.Add(FText::FromString("B"));
			return FText::Join(FText::FromString("|"), Parts).ToString();
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringExpr_NameTextSpecific"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_NameTextSpecific") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("Original string expression source reaches SDK publication")));
		if (!Module) return;

		ExpectGlobalReturn<bool>(*Module, TEXT("bool DefaultNameIsNone()"), true, TEXT("default FName should be NAME_None"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString PlainNameString()"), FString(TEXT("Plain")), TEXT("FName.GetPlainNameString() strips numbered suffixes"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool NameCaseInsensitiveEquality()"), true, TEXT("FName.IsEqual defaults to case-insensitive comparison"));
#if WITH_CASE_PRESERVING_NAME
		ExpectGlobalReturn<bool>(*Module, TEXT("bool NameCaseSensitiveInequality()"), true, TEXT("FName.IsEqual can compare case-sensitively"));
#endif
		ExpectGlobalReturn<bool>(*Module, TEXT("bool NameCompareOrdersValues()"), true, TEXT("FName.Compare() should expose ordering semantics"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool NameHashIsStable()"), true, TEXT("FName.GetHash() should be stable for the same value"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool TextFromStringState()"), true, TEXT("FText.FromString state predicates"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool CultureInvariantTextState()"), true, TEXT("FText.AsCultureInvariant state predicates"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString TextFromName()"), FString(TEXT("NameText")), TEXT("FText.FromName()"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString TextFormatOrdered()"), FString(TEXT("A:7")), TEXT("FText.Format ordered arguments"));
		ExpectGlobalReturn<int32>(*Module, TEXT("int TextFormatPatternParameterCount()"), 2, TEXT("FText.GetFormatPatternParameters()"));
		ExpectGlobalReturn<FString>(*Module, TEXT("FString TextJoin()"), FString(TEXT("A|B")), TEXT("FText.Join(TArray<FText>)"));
	}

	void MutableStringGlobalIsReadableInCurrentRuntime()
	{
		const FString Source = TEXT(R"AS(
				FString GMutable = "Mutable";

				FString ReadMutable()
				{
					return GMutable;
				}
				)AS");
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FName ModuleName(TEXT("ASCovFStringExpr_GlobalMutableUnsupported"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_GlobalMutableUnsupported") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("The current Runtime publishes the original mutable global")));
		if (!Module) return;
		FBoundValueVmInvoker Read(*TestRunner, *Module, TEXT("FString ReadMutable()"));
		FString Actual;
		ASSERT_THAT(IsTrue(Read.ExecuteAndExtractStruct(Actual)));
		ASSERT_THAT(AreEqual(FString(TEXT("Mutable")), Actual));
	}

	void ToIntMethodUnsupported()
	{
		const FString Source = TEXT(R"AS(
				int TryStringToIntMethod()
				{
					FString Value = "42";
					return Value.ToInt();
				}
				)AS");
		ExpectCompileRejection(TEXT("ASCovFStringExpr_ToIntMethodUnsupported"), Source, TEXT(":4:13: unresolved-member-call:ToInt"));
	}

	void ToFloatMethodUnsupported()
	{
		const FString Source = TEXT(R"AS(
				float TryStringToFloatMethod()
				{
					FString Value = "3.14";
					return Value.ToFloat();
				}
				)AS");
		ExpectCompileRejection(TEXT("ASCovFStringExpr_ToFloatMethodUnsupported"), Source, TEXT(":4:13: unresolved-member-call:ToFloat"));
	}

	void FCStringAtoiUnsupported()
	{
		const FString Source = TEXT(R"AS(
				int TryFCStringAtoi()
				{
					FString Value = "42";
					return FCString::Atoi(Value);
				}
				)AS");
		ExpectCompileRejection(TEXT("ASCovFStringExpr_FCStringAtoiUnsupported"), Source, TEXT(":4:13: unresolved call 'FCString::Atoi'"));
	}

	void FCStringAtofUnsupported()
	{
		const FString Source = TEXT(R"AS(
				float TryFCStringAtof()
				{
					FString Value = "3.14";
					return FCString::Atof(Value);
				}
				)AS");
		ExpectCompileRejection(TEXT("ASCovFStringExpr_FCStringAtofUnsupported"), Source, TEXT(":4:13: unresolved call 'FCString::Atof'"));
	}

	void FNameOrderingOperatorUnsupported()
	{
		const FString Source = TEXT(R"AS(
				bool TryNameOrdering()
				{
					FName Left = FName("Alpha");
					FName Right = FName("Beta");
					return Left < Right;
				}
				)AS");
		ExpectCompileRejection(TEXT("ASCovFStringExpr_FNameOrderingOperatorUnsupported"), Source, TEXT(":5:13: invalid-binary-operand-types"));
	}

	void FTextEqualsOperatorUnsupported()
	{
		const FString Source = TEXT(R"AS(
				bool TryTextEqualsOperator()
				{
					FText Left = FText::FromString("A");
					FText Right = FText::FromString("A");
					return Left == Right;
				}
				)AS");
		ExpectCompileRejection(TEXT("ASCovFStringExpr_FTextEqualsOperatorUnsupported"), Source, TEXT(":5:13: invalid-binary-operand-types"));
	}

	void FTextOrderingUnsupported()
	{
		const FString Source = TEXT(R"AS(
				bool TryTextOrdering()
				{
					FText Left = FText::FromString("A");
					FText Right = FText::FromString("B");
					return Left < Right;
				}
				)AS");
		ExpectCompileRejection(TEXT("ASCovFStringExpr_FTextOrderingUnsupported"), Source, TEXT(":5:13: invalid-binary-operand-types"));
	}

	void NameAndTextComparisonOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
		bool NameCompareOrdersValues()
		{
			FName Left = FName("Alpha");
			FName Right = FName("Beta");
			return Left.Compare(Right) < 0 && Right.Compare(Left) > 0;
		}

		bool TextIdentical()
		{
			FText Left = FText::FromString("A");
			FText Right = FText::FromString("A");
			return !Left.IdenticalTo(Right);
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringExpr_NameTextComparisons"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_NameTextComparisons") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("Original string expression source reaches SDK publication")));
		if (!Module) return;

		ExpectGlobalReturn<bool>(*Module, TEXT("bool NameCompareOrdersValues()"), true, TEXT("FName.Compare() should expose ordering semantics"));
		ExpectGlobalReturn<bool>(*Module, TEXT("bool TextIdentical()"), true, TEXT("FText.IdenticalTo keeps UE identity semantics for separate FromString values"));
	}

	void ClassMembersNonProperty()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
		class StringHolder
		{
			FString Value;
			FName NameValue;
			FText TextValue;

			StringHolder()
			{
				Value = "Initial";
				NameValue = FName("Tag");
				TextValue = FText::FromString("TextMember");
			}

			FString GetValue() const
			{
				return Value;
			}

			void SetValue(FString v)
			{
				Value = v;
			}

			FName GetNameValue() const
			{
				return NameValue;
			}

			FString GetTextValue() const
			{
				return TextValue.ToString();
			}
		}

		FString TestClassMemberAccess()
		{
			StringHolder holder;
			return holder.Value;
		}

		FString TestClassMemberModify()
		{
			StringHolder holder;
			holder.Value = "Modified";
			return holder.GetValue();
		}

		FName TestClassMemberName()
		{
			StringHolder holder;
			return holder.NameValue;
		}

		FString TestClassMemberText()
		{
			StringHolder holder;
			return holder.GetTextValue();
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringExpr_ClassMember"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ? Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringExpr_ClassMember") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("Original string expression source reaches SDK publication")));
		if (!Module) return;

		ExpectClassMemberException(*Module, TEXT("FString TestClassMemberAccess()"));
		ExpectClassMemberException(*Module, TEXT("FString TestClassMemberModify()"));
		ExpectClassMemberException(*Module, TEXT("FName TestClassMemberName()"));
		ExpectClassMemberException(*Module, TEXT("FString TestClassMemberText()"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.LocalDeclarations", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.LocalDeclarations();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.GlobalConstDeclarations", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.GlobalConstDeclarations();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.StringOperators", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.StringOperators();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.StringLiterals", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.StringLiterals();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.StringConversions", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.StringConversions();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.NameAndTextSpecificOperations", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.NameAndTextSpecificOperations();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.MutableStringGlobalIsReadableInCurrentRuntime", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.MutableStringGlobalIsReadableInCurrentRuntime();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.ToIntMethodUnsupported", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.ToIntMethodUnsupported();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.ToFloatMethodUnsupported", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.ToFloatMethodUnsupported();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.FCStringAtoiUnsupported", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FCStringAtoiUnsupported();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.FCStringAtofUnsupported", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FCStringAtofUnsupported();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.FNameOrderingOperatorUnsupported", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FNameOrderingOperatorUnsupported();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.FTextEqualsOperatorUnsupported", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FTextEqualsOperatorUnsupported();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.FTextOrderingUnsupported", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FTextOrderingUnsupported();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.NameAndTextComparisonOperators", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.NameAndTextComparisonOperators();
}
TEST_CASE("AngelscriptBind.Bindings.StringExpressionCoverage.ClassMembersNonProperty", "[Bindings][StringExpressionCoverage]")
{
	FBindFixture_RuntimeStringExpressionCoverageTests_StringExpressionCoverage_0 FixtureInstance;
	FixtureInstance.ClassMembersNonProperty();
}


#endif
