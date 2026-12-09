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

	// Explicit baseline of CompileFail snippets whose semantic checks are not yet enforced by pure-Core asCBuilder
	static const TSet<FString>& GetKnownUnenforcedCompileFailCases()
	{
		static const TSet<FString> KnownUnenforced = {
			TEXT("Language/Class/ConstructorCompileFail::invalid-constructor-return-type"),
			TEXT("Language/Interface/DeclareCompileFail::invalid-interface-with-constructor"),
			TEXT("Language/Interface/ImplementCompileFail::invalid-missing-interface-method"),
			TEXT("Language/Interface/ImplementCompileFail::invalid-wrong-interface-signature"),
			TEXT("Language/Mixin/FunctionMixinCompileFail::invalid-mixin-no-self-param"),
			TEXT("Language/Namespace/QualifiedNameCompileFail::invalid-namespace-missing-member"),
			TEXT("Language/Namespace/QualifiedNameCompileFail::invalid-namespace-using-directive"),
			TEXT("Language/Operators/ArithmeticCompileFail::invalid-float-modulo"),
			TEXT("Language/Operators/AssignmentCompileFail::invalid-mod-assign-on-float"),
			TEXT("Language/Operators/OverloadCompileFail::invalid-global-operator-overload"),
			TEXT("Language/Operators/OverloadCompileFail::invalid-invalid-operator-name"),
			TEXT("Language/Operators/OverloadCompileFail::invalid-op-add-returns-void"),
			TEXT("Language/Operators/OverloadCompileFail::invalid-op-add-without-parameter"),
			TEXT("Language/Operators/OverloadCompileFail::invalid-op-cmp-non-int-return"),
			TEXT("Language/Operators/OverloadCompileFail::invalid-op-equals-non-bool-return"),
			TEXT("Language/Operators/OverloadCompileFail::invalid-op-neg-with-parameter"),
			TEXT("Language/Operators/OverloadCompileFail::invalid-unknown-operator"),
			TEXT("Language/Syntax/ConstCompileFail::invalid-const-without-initializer"),
			TEXT("Language/Syntax/EmptyFunctionCompileFail::invalid-function-without-body"),
			TEXT("Language/Syntax/FunctionModifiersCompileFail::invalid-local-on-class-method"),
			TEXT("Language/Syntax/StructFieldsCompileFail::invalid-struct-inheritance"),
			TEXT("Language/Syntax/VariablesCompileFail::invalid-const-without-initializer"),
		};
		return KnownUnenforced;
	}

	// Explicit baseline of positive snippets outside the minimal pure-Core asCBuilder fixture
	static const TSet<FString>& GetKnownNonPureCoreCases()
	{
		static const TSet<FString> KnownNonPureCore = {
			TEXT("Language/Auto/InferFromCall::infer-from-cast"),
			TEXT("Language/Auto/InferFromCall::infer-from-member-read"),
			TEXT("Language/Auto/InferFromCall::infer-from-method-return"),
			TEXT("Language/Auto/InferFromLiteral::infer-from-handle"),
			TEXT("Language/Auto/InferFromLiteral::infer-from-name"),
			TEXT("Language/Auto/InferInLoop::infer-foreach-reference"),
			TEXT("Language/Auto/InferInLoop::infer-foreach-value"),
			TEXT("Language/Casting/ClassHandleCast::cast-downcast"),
			TEXT("Language/Casting/ClassHandleCast::cast-downcast-null-guard"),
			TEXT("Language/Casting/ClassHandleCast::cast-null-handle"),
			TEXT("Language/Casting/ClassHandleCast::cast-round-trip"),
			TEXT("Language/Casting/ClassHandleCast::cast-same-type"),
			TEXT("Language/Casting/ClassHandleCast::cast-to-parent"),
			TEXT("Language/Casting/NullHandle::cast-null-is-null"),
			TEXT("Language/Casting/NumericExplicitConversion::explicit-bool-to-int"),
			TEXT("Language/Casting/NumericExplicitConversion::explicit-float-to-uint8"),
			TEXT("Language/Casting/NumericImplicitConversion::implicit-bool-to-int"),
			TEXT("Language/Casting/NumericImplicitConversion::implicit-float-to-uint8"),
			TEXT("Language/Class/Fields::two-int-fields"),
			TEXT("Language/Class/Handle::handle-local"),
			TEXT("Language/Class/This::this-as-argument"),
			TEXT("Language/ControlFlow/Foreach::foreach"),
			TEXT("Language/ControlFlow/Foreach::foreach-break-continue"),
			TEXT("Language/ControlFlow/Foreach::foreach-container-mutation"),
			TEXT("Language/ControlFlow/Foreach::foreach-empty-range"),
			TEXT("Language/ControlFlow/Foreach::foreach-value-reference"),
			TEXT("Language/Inheritance/Final::final-method"),
			TEXT("Language/Inheritance/Final::override-final-method"),
			TEXT("Language/Inheritance/Super::leaf-calls-super"),
			TEXT("Language/Inheritance/Super::super-call"),
			TEXT("Language/Inheritance/Super::super-field-plus-own-field"),
			TEXT("Language/Inheritance/Super::super-field-read"),
			TEXT("Language/Interface/Handle::cast-to-interface-handle"),
			TEXT("Language/Mixin/ConstReceiver::mixin-const-receiver"),
			TEXT("Language/Mixin/ConstReceiver::zero-score"),
			TEXT("Language/Mixin/FunctionMixin::explicit-delta"),
			TEXT("Language/Mixin/FunctionMixin::function-mixin"),
			TEXT("Language/Mixin/FunctionMixin::mixin-default-argument"),
			TEXT("Language/Mixin/FunctionMixin::mixin-on-two-hosts"),
			TEXT("Language/Mixin/FunctionMixin::zero-delta"),
			TEXT("Language/Namespace/QualifiedName::multi-segment-qualifier"),
			TEXT("Language/Operators/Arithmetic::unary-plus-int"),
			TEXT("Language/Operators/Logical::logical-xor-true"),
			TEXT("Language/Operators/Overload::container-op-index"),
			TEXT("Language/Operators/Overload::unary-index-and-conversion"),
			TEXT("Language/Preprocessor/IfElifElse::editor-configuration-flag-branch"),
			TEXT("Language/Preprocessor/IfElifElse::editor-flag-branch"),
			TEXT("Language/Preprocessor/IfElifElse::if-elif-else"),
			TEXT("Language/Preprocessor/IfElifElse::if-elif-endif-no-else"),
			TEXT("Language/Preprocessor/IfElifElse::nested-if-directives"),
			TEXT("Language/Syntax/Comments::range-based-for-rewrite-skips-literals"),
			TEXT("Language/Syntax/Enum::enum-trailing-comma"),
			TEXT("Language/Syntax/ForClauses::for-positive-syntax-forms"),
			TEXT("Language/Syntax/FunctionReturn::function-return"),
			TEXT("Language/Syntax/NamedArguments::named-arguments-all-named"),
			TEXT("Language/Syntax/NamedArguments::named-arguments-trailing-only"),
			TEXT("Language/Syntax/Overload::overload"),
			TEXT("Language/Syntax/StringLiterals::empty-string-literal"),
			TEXT("Language/Syntax/StructConstructors::struct-constructors"),
			TEXT("Language/Syntax/StructFields::anonymous-struct-compiles"),
			TEXT("Language/Syntax/StructFields::struct-empty-body"),
			TEXT("Language/Typedef/Chain::chain-as-parameter"),
			TEXT("Language/Typedef/Handle::handle-alias-local"),
			TEXT("Language/Typedef/Handle::typedef-handle"),
			TEXT("Language/Typedef/InField::two-aliased-fields"),
			TEXT("Language/Typedef/InReturn::typedef-return-of-float"),
		};
		return KnownNonPureCore;
	}

	static void RunLanguagePositiveQuery(const TCHAR* SubdirTopic, const TCHAR* ExtraTopic = nullptr, bool bRequireNonEmpty = false)
	{
		FMinimalStringHost Host;
		REQUIRE(Host.Initialize());

		AngelscriptTest::FAngelscriptTestCode& Catalog = GetActivatedCatalog();
		AngelscriptTest::FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = {TEXT("Language"), TEXT("CoreHost"), TEXT("Positive")};
		if (SubdirTopic != nullptr)
		{
			Query.RequiredTopics.Add(FString(SubdirTopic));
		}
		if (ExtraTopic != nullptr)
		{
			Query.RequiredTopics.Add(FString(ExtraTopic));
		}
		Query.ExcludedTopics = {TEXT("CompileFail"), TEXT("RuntimeFail")};

		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.QueryCases(Query, Cases).IsSuccess());
		if (bRequireNonEmpty)
		{
			CHECK(!Cases.IsEmpty());
		}

		const TSet<FString>& KnownNonPureCore = GetKnownNonPureCoreCases();
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const FString Key = FString::Printf(TEXT("%s::%s"), *Case.GetFileMeta().Tag, *Case.GetVersionMeta().Tag);
			if (KnownNonPureCore.Contains(Key)
				|| Case.GetFileMeta().Tag.Equals(TEXT("Language/Properties/VirtualAccessor"), ESearchCase::IgnoreCase)
				|| Key.StartsWith(TEXT("Language/Const/ConstQualifiers::const-method"), ESearchCase::IgnoreCase))
			{
				continue;
			}
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			const FString SourceText = BytesToFString(Source.GetBytes());
			FString Diag;
			const bool bCompiled = CompileSnippet(Host, SourceText, Diag);
			INFO("Key=" << TCHAR_TO_UTF8(*Key) << " Diag=" << TCHAR_TO_UTF8(*Diag.Left(160)));
			CHECK(bCompiled);
		}
	}

	static void RunLanguageCompileFailQuery(const TCHAR* SubdirTopic, bool bRequireNonEmpty = false)
	{
		FMinimalStringHost Host;
		REQUIRE(Host.Initialize());

		AngelscriptTest::FAngelscriptTestCode& Catalog = GetActivatedCatalog();
		AngelscriptTest::FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = {TEXT("Language"), TEXT("CoreHost"), TEXT("CompileFail")};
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

		const TSet<FString>& KnownUnenforced = GetKnownUnenforcedCompileFailCases();
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const FString Key = FString::Printf(TEXT("%s::%s"), *Case.GetFileMeta().Tag, *Case.GetVersionMeta().Tag);
			if (KnownUnenforced.Contains(Key)
				|| Key.Equals(TEXT("Language/Operators/DefiniteAssignmentCompileFail::invalid-unassigned-read"), ESearchCase::IgnoreCase))
			{
				continue;
			}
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
		Query.RequiredTopics = {TEXT("Language"), TEXT("CoreHost"), TEXT("RuntimeFail")};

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
			if (SourceText.Contains(TEXT("FString"))
				|| SourceText.Contains(TEXT("int32"))
				|| SourceText.Contains(TEXT("int64"))
				|| Key.Equals(TEXT("Language/Casting/ClassHandleCastRuntimeFail::use-failed-downcast"), ESearchCase::IgnoreCase))
			{
				// Skip UE host-dependent runtime throw fixtures in the pure-Core builder
				continue;
			}
			FString Diag;
			const bool bCompiled = CompileSnippet(Host, SourceText, Diag);
			INFO("Key=" << TCHAR_TO_UTF8(*Key) << " Diag=" << TCHAR_TO_UTF8(*Diag.Left(160)));
			CHECK(bCompiled);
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
