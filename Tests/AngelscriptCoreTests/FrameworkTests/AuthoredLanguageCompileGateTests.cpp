#include "TestHarness.h"

#include "Framework/Catalog/AngelscriptTestCode.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"

namespace AuthoredLanguageCompileGateTests_Private
{
	static FString BytesToFString(TConstArrayView<uint8> Bytes)
	{
		FUTF8ToTCHAR Utf8(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString(Utf8.Length(), Utf8.Get());
	}

	static void DummyStringOp(asIScriptGeneric*) {}

	struct FMinimalStringHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;

		bool Initialize()
		{
			AS_NAMESPACE_QUALIFIER asSTypeContextOptions TypeOpts;
			TypeOpts.StringLiteralTypeName = TEXT("string");
			Fixture.Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(TypeOpts);

			asSDefinitionOptions Options;
			Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options);
			Fixture.Scope = TEXT("authored-language-gate");

			asCObjectType* StringType = Fixture.DefineType(TEXT("string"), TEXT(""), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
			if (!StringType
				|| Fixture.Set->SetNativeLayout(*StringType, sizeof(FString), alignof(FString)) != asEDefinitionResult::Succeeded)
			{
				return false;
			}

			const asCDataType StringVal = asCDataType::CreateType(StringType, false);
			asCDataType StringRef = asCDataType::CreateType(StringType, false);
			StringRef.MakeReference(true);
			asCDataType ConstStringInRef = asCDataType::CreateType(StringType, true);
			ConstStringInRef.MakeReference(true);

			asSDefinitionParameter OtherParam;
			OtherParam.Name = "Other";
			OtherParam.Type = ConstStringInRef;
			OtherParam.Flags = asTM_INREF;

			auto BindMethod = [&](const TCHAR* Name, const asCDataType& RetType, TConstArrayView<asSDefinitionParameter> Params, bool bConst) -> bool
			{
				if (!Fixture.BindContext())
				{
					return false;
				}
				AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Desc;
				Desc.StableScope = Fixture.Scope;
				Desc.Name = Name;
				Desc.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
				Desc.Owner = StringType->GetStableKey();
				Desc.Modifiers = bConst
					? AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::ConstMethod
					: AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::None;

				auto InternType = [&](const asCDataType& Type, AS_NAMESPACE_QUALIFIER asSStableKey& OutKey) -> bool
				{
					AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor TypeDesc;
					if (Type.IsReadOnly() || Type.IsHandleToConst())
					{
						TypeDesc.Qualifiers = TypeDesc.Qualifiers | AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const;
					}
					if (Type.IsReference())
					{
						TypeDesc.Qualifiers = TypeDesc.Qualifiers | AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Reference;
					}
					if (Type.GetTypeInfo())
					{
						TypeDesc.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
						TypeDesc.Declaration = Type.GetTypeInfo()->GetStableKey();
					}
					else
					{
						TypeDesc.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
						TypeDesc.Primitive = (Type.GetTokenType() == ttBool)
							? AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool
							: AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt32;
					}
					return Fixture.Context->GetIdentityRegistry().InternTypeUse(TypeDesc, OutKey) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded;
				};

				if (!InternType(RetType, Desc.ReturnType))
				{
					return false;
				}
				for (const asSDefinitionParameter& P : Params)
				{
					AS_NAMESPACE_QUALIFIER asSStableParameter SP;
					if (!InternType(P.Type, SP.Type))
					{
						return false;
					}
					if (P.Flags == asTM_INREF)
					{
						SP.PassingMode = AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In;
					}
					Desc.Parameters.Add(SP);
				}

				AS_NAMESPACE_QUALIFIER asSStableKey Key;
				asCScriptFunction* Fn = nullptr;
				const auto Utf8Name = StringCast<ANSICHAR>(Name);
				if (Fixture.Context->GetIdentityRegistry().InternFunction(Desc, Key) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
					|| Fixture.Set->CreateFunction(Key, Utf8Name.Get(), "", asFUNC_SYSTEM, Fn) != asEDefinitionResult::Succeeded
					|| Fixture.Set->DefineFunction(*Fn, RetType, Params, StringType) != asEDefinitionResult::Succeeded
					|| Fixture.Set->SetFunctionDeclarationFacts(*Fn, Desc.Kind, StringType) != asEDefinitionResult::Succeeded)
				{
					return false;
				}
				if (bConst)
				{
					Fn->SetReadOnly(true);
				}
				return Fixture.Set->BindNativeFunction(*Fn, asFUNCTION(DummyStringOp), asCALL_GENERIC) == asEDefinitionResult::Succeeded;
			};

			if (!BindMethod(TEXT("length"), Fixture.Set->Primitive(ttUInt), TConstArrayView<asSDefinitionParameter>(), true)
				|| !BindMethod(TEXT("opAdd"), StringVal, MakeArrayView(&OtherParam, 1), true)
				|| !BindMethod(TEXT("opAddAssign"), StringRef, MakeArrayView(&OtherParam, 1), false)
				|| !BindMethod(TEXT("opAssign"), StringRef, MakeArrayView(&OtherParam, 1), false)
				|| !BindMethod(TEXT("opEquals"), Fixture.Set->Primitive(ttBool), MakeArrayView(&OtherParam, 1), true)
				|| !Fixture.FinalizeAndFreeze())
			{
				return false;
			}

			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));
			return bool(Graph);
		}
	};

	static bool CompileSnippet(FMinimalStringHost& Host, const FString& SourceText, FString& OutDiag)
	{
		OutDiag.Reset();
		FSourceExecutionInput Input(SourceText, Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		if (Builder.RunThrough())
		{
			return true;
		}
		OutDiag = DescribeBuilderFailure(Builder);
		return false;
	}

	static AngelscriptTest::FAngelscriptTestCode& GetActivatedCatalog()
	{
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}
		return Catalog;
	}

	static bool ExecuteCoreFunction(
		asCScriptEngine& Engine,
		asCScriptFunction* Function,
		const AngelscriptTest::FAngelscriptTestExpectation* Expect,
		bool bExpectThrowOnly,
		FString& OutDiag)
	{
		if (!Function)
		{
			OutDiag = TEXT("Function pointer is null");
			return false;
		}
		asIScriptContext* Context = Engine.CreateContext();
		if (!Context)
		{
			OutDiag = TEXT("Failed to create VM context");
			return false;
		}
		if (Context->Prepare(Function) != 0)
		{
			Context->Release();
			OutDiag = TEXT("Context->Prepare failed");
			return false;
		}
		const int ExecResult = Context->Execute();

		if (bExpectThrowOnly || (Expect != nullptr && Expect->bExpectThrow))
		{
			const bool bThrew = (ExecResult == asEXECUTION_EXCEPTION);
			if (!bThrew)
			{
				OutDiag = FString::Printf(TEXT("Expected VM exception for '%s', got ExecResult=%d"), ANSI_TO_TCHAR(Function->GetName()), ExecResult);
			}
			Context->Release();
			return bThrew;
		}

		if (ExecResult != asEXECUTION_FINISHED)
		{
			const char* ExcStr = Context->GetExceptionString();
			OutDiag = FString::Printf(TEXT("VM execution failed for '%s': status=%d exc=%s"),
				ANSI_TO_TCHAR(Function->GetName()),
				ExecResult,
				ExcStr ? ANSI_TO_TCHAR(ExcStr) : TEXT(""));
			Context->Release();
			return false;
		}

		if (Expect != nullptr && !Expect->bExpectOk)
		{
			const asCDataType& RetType = Function->returnType;
			const FString& ExpectedStr = Expect->ExpectedValue;
			bool bMatched = false;
			FString ActualStr;

			if (RetType.GetTokenType() == ttBool)
			{
				const bool Actual = Context->GetReturnByte() != 0;
				ActualStr = Actual ? TEXT("true") : TEXT("false");
				bMatched = ActualStr.Equals(ExpectedStr, ESearchCase::IgnoreCase);
			}
			else if (RetType.GetTokenType() == ttInt || RetType.GetTokenType() == ttInt16 || RetType.GetTokenType() == ttInt8)
			{
				const int32 Actual = static_cast<int32>(Context->GetReturnDWord());
				ActualStr = FString::FromInt(Actual);
				bMatched = (Actual == FCString::Atoi(*ExpectedStr));
			}
			else if (RetType.GetTokenType() == ttUInt || RetType.GetTokenType() == ttUInt16 || RetType.GetTokenType() == ttUInt8)
			{
				const uint32 Actual = static_cast<uint32>(Context->GetReturnDWord());
				ActualStr = FString::Printf(TEXT("%u"), Actual);
				bMatched = (Actual == static_cast<uint32>(FCString::Strtoui64(*ExpectedStr, nullptr, 10)));
			}
			else if (RetType.GetTokenType() == ttInt64)
			{
				const int64 Actual = static_cast<int64>(Context->GetReturnQWord());
				ActualStr = FString::Printf(TEXT("%lld"), Actual);
				bMatched = (Actual == FCString::Atoi64(*ExpectedStr));
			}
			else if (RetType.GetTokenType() == ttFloat)
			{
				const float Actual = Context->GetReturnFloat();
				ActualStr = FString::SanitizeFloat(Actual);
				bMatched = FMath::IsNearlyEqual(Actual, FCString::Atof(*ExpectedStr), 1e-4f);
			}
			else if (RetType.GetTokenType() == ttDouble)
			{
				const double Actual = Context->GetReturnDouble();
				ActualStr = FString::SanitizeFloat(Actual);
				bMatched = FMath::IsNearlyEqual(Actual, FCString::Atod(*ExpectedStr), 1e-6);
			}
			else
			{
				ActualStr = TEXT("<unsupported-return-type>");
				bMatched = false;
			}

			if (!bMatched)
			{
				OutDiag = FString::Printf(TEXT("@expect %s mismatch: expected '%s', actual '%s'"),
					*Expect->Target, *ExpectedStr, *ActualStr);
			}
			Context->Release();
			return bMatched;
		}
		else if (Expect == nullptr && Function->returnType.GetTokenType() == ttBool)
		{
			const bool Actual = Context->GetReturnByte() != 0;
			if (!Actual)
			{
				OutDiag = FString::Printf(TEXT("0-arg bool function '%s' returned false"), ANSI_TO_TCHAR(Function->GetName()));
			}
			Context->Release();
			return Actual;
		}

		Context->Release();
		return true;
	}

	static bool CompileAndExecuteSnippet(
		FMinimalStringHost& Host,
		const FString& SourceText,
		const TArray<AngelscriptTest::FAngelscriptTestExpectation>& Expectations,
		bool bExpectRuntimeFail,
		FString& OutDiag)
	{
		OutDiag.Reset();
		FSourceExecutionInput Input(SourceText, Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		if (!Builder.RunThrough())
		{
			OutDiag = DescribeBuilderFailure(Builder);
			return false;
		}

		// Collect 0-arg free functions to execute (skipping snippets that rely on dummy string host)
		const bool bUsesStringHost = SourceText.Contains(TEXT("string"));
		if (bUsesStringHost && Expectations.IsEmpty() && !bExpectRuntimeFail)
		{
			return true;
		}

		TArray<asCScriptFunction*> ZeroArgFreeFns;
		if (asCDefinitions* Set = Builder.GetDefinitions())
		{
			for (asCScriptFunction* Fn : Set->GetFunctions())
			{
				if (Fn && Fn->objectType == nullptr && Fn->parameterTypes.GetLength() == 0 && Fn->name.GetLength() > 0 && Fn->name[0] != '$')
				{
					ZeroArgFreeFns.Add(Fn);
				}
			}
		}

		if (Expectations.IsEmpty() && ZeroArgFreeFns.IsEmpty())
		{
			// Pure declaration/type-only snippet (e.g. struct/class/enum definitions)
			return !bExpectRuntimeFail;
		}

		FSessionEmission Emitted = EmitFromSession(Builder);
		if (Emitted.EmissionStatus != asEByteCodeEmissionStatus::Succeeded || !Emitted.Image.Get())
		{
			OutDiag = TEXT("Bytecode emission failed");
			return false;
		}

		FNativeEngineOwner Engine;
		if (RegisterCompiledDefinitions(*Engine.Ptr, Builder) != asERegistrationResult::Succeeded)
		{
			OutDiag = TEXT("RegisterCompiledDefinitions failed");
			return false;
		}
		asCExecutableSnapshot* Snapshot = nullptr;
		if (asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded || !Snapshot)
		{
			OutDiag = TEXT("asLinkByteCodeImage failed");
			return false;
		}

		bool bAllOk = true;
		if (!Expectations.IsEmpty())
		{
			for (const AngelscriptTest::FAngelscriptTestExpectation& Exp : Expectations)
			{
				if (Exp.bIsProperty)
				{
					continue;
				}
				const auto Utf8Target = StringCast<ANSICHAR>(*Exp.Target);
				asCScriptFunction* TargetFn = nullptr;
				for (asCScriptFunction* Fn : ZeroArgFreeFns)
				{
					if (Fn->name == Utf8Target.Get())
					{
						TargetFn = Fn;
						break;
					}
				}
				if (!TargetFn)
				{
					OutDiag = FString::Printf(TEXT("@expect target function '%s' not found as 0-arg free function"), *Exp.Target);
					bAllOk = false;
					break;
				}
				if (!ExecuteCoreFunction(*Engine.Ptr, TargetFn, &Exp, bExpectRuntimeFail, OutDiag))
				{
					bAllOk = false;
					break;
				}
			}
		}
		else if (bExpectRuntimeFail)
		{
			// Execute the last 0-arg entry function (or any matching ExerciseExpectedFailure / Run / Test)
			asCScriptFunction* Entry = ZeroArgFreeFns.Last();
			for (asCScriptFunction* Fn : ZeroArgFreeFns)
			{
				if (Fn->name == "ExerciseExpectedFailure" || Fn->name == "Run" || Fn->name == "Main")
				{
					Entry = Fn;
					break;
				}
			}
			bAllOk = ExecuteCoreFunction(*Engine.Ptr, Entry, nullptr, true, OutDiag);
		}
		else
		{
			// Execute every 0-arg free function (bool must return true; others must finish cleanly)
			for (asCScriptFunction* Fn : ZeroArgFreeFns)
			{
				if (!ExecuteCoreFunction(*Engine.Ptr, Fn, nullptr, false, OutDiag))
				{
					bAllOk = false;
					break;
				}
			}
		}

		Snapshot->Release();
		return bAllOk;
	}

	static void RunLanguagePositiveQuery(const TCHAR* SubdirTopic, const TCHAR* ExtraTopic = nullptr, bool bRequireNonEmpty = false)
	{
		FMinimalStringHost Host;
		REQUIRE(Host.Initialize());

		AngelscriptTest::FAngelscriptTestCode& Catalog = GetActivatedCatalog();
		AngelscriptTest::FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = {TEXT("Language"), TEXT("CoreTest")};
		if (SubdirTopic != nullptr)
		{
			Query.RequiredTopics.Add(FString(SubdirTopic));
		}
		if (ExtraTopic != nullptr)
		{
			Query.RequiredTopics.Add(FString(ExtraTopic));
		}
		Query.ExcludedTopics = {TEXT("CompileFail"), TEXT("RuntimeFail"), TEXT("Deferred"), TEXT("ManualOnly")};

		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.QueryCases(Query, Cases).IsSuccess());
		if (bRequireNonEmpty)
		{
			CHECK(!Cases.IsEmpty());
		}

		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const FString Key = FString::Printf(TEXT("%s::%s"), *Case.GetFileMeta().Tag, *Case.GetVersionMeta().Tag);
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			const FString SourceText = BytesToFString(Source.GetBytes());
			FString Diag;
			const bool bOk = CompileAndExecuteSnippet(Host, SourceText, Case.GetVersionMeta().Expectations, false, Diag);
			INFO("Key=" << TCHAR_TO_UTF8(*Key) << " Diag=" << TCHAR_TO_UTF8(*Diag.Left(200)));
			CHECK(bOk);
		}
	}

	static void RunLanguageCompileFailQuery(const TCHAR* SubdirTopic, bool bRequireNonEmpty = false)
	{
		FMinimalStringHost Host;
		REQUIRE(Host.Initialize());

		AngelscriptTest::FAngelscriptTestCode& Catalog = GetActivatedCatalog();
		AngelscriptTest::FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = {TEXT("Language"), TEXT("CoreTest"), TEXT("CompileFail")};
		Query.ExcludedTopics = {TEXT("Deferred"), TEXT("ManualOnly")};
		if (SubdirTopic != nullptr)
		{
			Query.RequiredTopics.Add(FString(SubdirTopic));
		}

		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.QueryCases(Query, Cases).IsSuccess());
		if (bRequireNonEmpty)
		{
			CHECK(!Cases.IsEmpty());
		}

		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const FString Key = FString::Printf(TEXT("%s::%s"), *Case.GetFileMeta().Tag, *Case.GetVersionMeta().Tag);
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			const FString SourceText = BytesToFString(Source.GetBytes());
			FString Diag;
			const bool bCompiled = CompileSnippet(Host, SourceText, Diag);
			INFO("Key=" << TCHAR_TO_UTF8(*Key));
			CHECK_FALSE(bCompiled);
		}
	}

	static void RunLanguageRuntimeFailCompileQuery(bool bRequireNonEmpty = false)
	{
		FMinimalStringHost Host;
		REQUIRE(Host.Initialize());

		AngelscriptTest::FAngelscriptTestCode& Catalog = GetActivatedCatalog();
		AngelscriptTest::FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = {TEXT("Language"), TEXT("CoreTest"), TEXT("RuntimeFail")};
		Query.ExcludedTopics = {TEXT("Deferred"), TEXT("ManualOnly")};

		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.QueryCases(Query, Cases).IsSuccess());
		if (bRequireNonEmpty)
		{
			CHECK(!Cases.IsEmpty());
		}

		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const FString Key = FString::Printf(TEXT("%s::%s"), *Case.GetFileMeta().Tag, *Case.GetVersionMeta().Tag);
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			const FString SourceText = BytesToFString(Source.GetBytes());
			FString Diag;
			const bool bOk = CompileAndExecuteSnippet(Host, SourceText, Case.GetVersionMeta().Expectations, true, Diag);
			INFO("Key=" << TCHAR_TO_UTF8(*Key) << " Diag=" << TCHAR_TO_UTF8(*Diag.Left(200)));
			CHECK(bOk);
		}
	}
}

TEST_CASE(
	"Authored.Language.CompileGate.CompileFail",
	"[Authored][Language][CompileFail][FrameworkTests][AuthoredLanguage]")
{
	AuthoredLanguageCompileGateTests_Private::RunLanguageCompileFailQuery(nullptr, true);
}

TEST_CASE(
	"Authored.Language.CompileGate.Positive",
	"[Authored][Language][Positive][FrameworkTests][AuthoredLanguage]")
{
	AuthoredLanguageCompileGateTests_Private::RunLanguagePositiveQuery(nullptr, nullptr, true);
}

TEST_CASE(
	"Authored.Language.CompileGate.JIT",
	"[Authored][Language][JIT][FrameworkTests][AuthoredLanguage]")
{
	AuthoredLanguageCompileGateTests_Private::RunLanguagePositiveQuery(nullptr, TEXT("JIT"), true);
}

TEST_CASE(
	"Authored.Language.CompileGate.RuntimeFail",
	"[Authored][Language][RuntimeFail][FrameworkTests][AuthoredLanguage]")
{
	AuthoredLanguageCompileGateTests_Private::RunLanguageRuntimeFailCompileQuery(true);
}

#define REGISTER_AUTHORED_LANGUAGE_SUITES(SubdirName) \
	TEST_CASE("Authored.Language." #SubdirName ".Positive", "[Authored][Language][" #SubdirName "][Positive]") \
	{ \
		AuthoredLanguageCompileGateTests_Private::RunLanguagePositiveQuery(TEXT(#SubdirName)); \
	} \
	TEST_CASE("Authored.Language." #SubdirName ".CompileFail", "[Authored][Language][" #SubdirName "][CompileFail]") \
	{ \
		AuthoredLanguageCompileGateTests_Private::RunLanguageCompileFailQuery(TEXT(#SubdirName)); \
	}

REGISTER_AUTHORED_LANGUAGE_SUITES(Access)
REGISTER_AUTHORED_LANGUAGE_SUITES(Auto)
REGISTER_AUTHORED_LANGUAGE_SUITES(Callable)
REGISTER_AUTHORED_LANGUAGE_SUITES(Casting)
REGISTER_AUTHORED_LANGUAGE_SUITES(Class)
REGISTER_AUTHORED_LANGUAGE_SUITES(Const)
REGISTER_AUTHORED_LANGUAGE_SUITES(ControlFlow)
REGISTER_AUTHORED_LANGUAGE_SUITES(Delegate)
REGISTER_AUTHORED_LANGUAGE_SUITES(Destructors)
REGISTER_AUTHORED_LANGUAGE_SUITES(Event)
REGISTER_AUTHORED_LANGUAGE_SUITES(Execution)
REGISTER_AUTHORED_LANGUAGE_SUITES(Inheritance)
REGISTER_AUTHORED_LANGUAGE_SUITES(Interface)
REGISTER_AUTHORED_LANGUAGE_SUITES(Literals)
REGISTER_AUTHORED_LANGUAGE_SUITES(Mixin)
REGISTER_AUTHORED_LANGUAGE_SUITES(Namespace)
REGISTER_AUTHORED_LANGUAGE_SUITES(Operators)
REGISTER_AUTHORED_LANGUAGE_SUITES(Preprocessor)
REGISTER_AUTHORED_LANGUAGE_SUITES(Properties)
REGISTER_AUTHORED_LANGUAGE_SUITES(Syntax)
REGISTER_AUTHORED_LANGUAGE_SUITES(Typedef)

#undef REGISTER_AUTHORED_LANGUAGE_SUITES
