#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "as_builder.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_cast.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/ScopeExit.h"

namespace AngelscriptBuilderStageTests
{
			struct FInput
		{
			TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
			AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
			explicit FInput(const FString& Source, int32 Workers = 1)
			{
				Sources = AngelscriptNativeEngineTest::MakeSourceList(TEXT("Main.as"), Source);
				Options.StableScope = TEXT("builder.tests");
				Options.WorkerCount = Workers;
			}
			FString DescribeFailure(const asCBuilder& Builder) const
			{
				for (uint8 Stage = 0; Stage < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Stage)
					if (const auto* Result = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage)); Result && !Result->Succeeded)
						return FString::Printf(TEXT("Stage %d: %s\n%s"), int32(Stage), *Result->Error,
							*AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer::SerializeStable(Result->Diagnostics));
				return TEXT("No failed stage observation");
			}
		};

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.DirectSessionRecoveryCannotPublishAfterDeclarationFailure", "[Compile][BuilderStages]")
{
		AngelscriptNativeEngineTest::FFrontendSessionRun Run({{TEXT("Bad.as"), TEXT("auto First = Second; auto Second = First; int OtherwiseValid() { return 1; }")}});
		CHECK_FALSE(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(8));
		REQUIRE((Run.Function(TEXT("OtherwiseValid"))->GetBody()) != nullptr);
		CHECK_FALSE(Run.Session->AreBodiesAnalyzed());
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.ExplicitGlobalBaseNameDoesNotBindANamespacedShadow", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("class Base {} namespace N { class Base {} class Derived : ::Base {} }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		const asCObjectType* Derived = nullptr;
		for (const auto* Type : Builder.GetDefinitions()->GetTypes()) if (Type->name == "Derived") Derived = static_cast<const asCObjectType*>(Type);
		REQUIRE((Derived) != nullptr); REQUIRE((Derived->derivedFrom) != nullptr);
		CHECK((FString(UTF8_TO_TCHAR(Derived->derivedFrom->GetNamespace()))) == (FString{}));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.ClassDefaultStatementsShareOneActualLexicalBodyScope", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("class Item { int Value; default int Initial = 7; default Value = Initial; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool Built = Builder.RunThrough();
		{
			INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
			CHECK(Built);
		}
		REQUIRE((Builder.GetCompilationSession()->GetBodyFragments().Num()) == (2));
		const AS_NAMESPACE_QUALIFIER asCBodyFragment* Defaults = nullptr;
		for (const auto& Fragment : Builder.GetCompilationSession()->GetBodyFragments())
			if (Fragment.GetWorkItem().Function->GetFunctionKind() == AS_NAMESPACE_QUALIFIER asEFunctionKind::ClassDefault) Defaults = &Fragment;
		REQUIRE((Defaults) != nullptr);
		REQUIRE((Defaults->GetBody()->GetStatements().Num()) == (2));
		REQUIRE((Builder.GetDefinitions()->GetFunctions().Num()) == (2));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.MaintainedSuffixFactsSurviveActualFunctionMaterialization", "[Compile][BuilderStages]")
{
		struct FCase { const TCHAR* Spelling; asEFuncTrait Trait; };
		const FCase Cases[] = {
			{TEXT("accept_temporary_this"), asTRAIT_ACCEPT_TEMPORARY_OBJECT}, {TEXT("external_implicit_this"), asTRAIT_EXTERNAL_IMPLICIT_THIS},
			{TEXT("no_discard"), asTRAIT_NODISCARD}, {TEXT("allow_discard"), asTRAIT_ALLOWDISCARD},
			{TEXT("__generated"), asTRAIT_GENERATED_FUNCTION}, {TEXT("deprecated"), asTRAIT_DEPRECATED},
			{TEXT("defaults"), asTRAIT_DEFAULTS_ONLY}, {TEXT("unsafe_during_construction"), asTRAIT_UNSAFE_DURING_CONSTRUCTION},
		};
		for (const auto& Case : Cases)
		{
			FInput Input(FString::Printf(TEXT("class C { int F() %s { return 42; } }"), Case.Spelling));
			asCBuilder Builder(Input.Sources, Input.Options);
			CHECK(Builder.RunThrough()); REQUIRE((Builder.GetDefinitions()->GetFunctions().Num()) == (2));
			asCScriptFunction* Function = nullptr;
			for (auto* Candidate : Builder.GetDefinitions()->GetFunctions()) if (Candidate->name == "F") Function = Candidate;
			REQUIRE((Function) != nullptr); CHECK(Function->traits.GetTrait(Case.Trait));
			CHECK(Builder.GetDefinitions()->ValidateFrozenDefinitions());
			Function->traits.SetTrait(Case.Trait, false);
			CHECK_FALSE(Builder.GetDefinitions()->ValidateFrozenDefinitions());
		}
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.RecordInheritanceAndOverrideRulesFailAtDeclarationResolution", "[Compile][BuilderStages]")
{
		for (const TCHAR* Source : {
			TEXT("class A : B {} class B : A {}"), TEXT("class A : int {}"), TEXT("class A {} class B : A, A {}"),
			TEXT("class A {} class B {} class C : A, B {}"), TEXT("class A { int F() override { return 0; } }"),
			TEXT("class A { int F() final { return 1; } } class B : A { int F() { return 2; } }"),
			TEXT("class A { int F() { return 1; } } class B : A { float64 F() { return 2.0; } }")})
		{
			FInput Input(Source); asCBuilder Builder(Input.Sources, Input.Options);
			CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected));
			CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
			CHECK((Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed)) == nullptr);
		}
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.ExactBaseOverrideAndDistinctOverloadsProduceRealDefinitions", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("class A { int F(int Value) { return Value; } } class B : A { int F(int Value) override { return Value + 1; } int F() { return 0; } }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough()); REQUIRE((Builder.GetDefinitions()->GetFunctions().Num()) == (5));
		bool FoundOverride = false;
		for (const auto* Function : Builder.GetDefinitions()->GetFunctions()) FoundOverride |= Function->IsOverride();
		CHECK(FoundOverride); CHECK(Builder.GetDefinitions()->ValidateFrozenDefinitions());
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.NamedFunctionRetainsItsImageAndNamespaceAfterBuilderRelease", "[Compile][BuilderStages]")
{
		asCScriptFunction* Retained = nullptr;
		{
			FInput Input(TEXT("namespace N { int AddOne(int Value) { return Value + 1; } int Read() { return AddOne(41); } }"));
			asCBuilder Builder(Input.Sources, Input.Options);
			CHECK(Builder.RunThrough());
			REQUIRE((Builder.GetDefinitions()->GetFunctions().Num()) == (2));
			for (auto* Function : Builder.GetDefinitions()->GetFunctions())
				if (Function->name == "AddOne") Retained = Function;
			REQUIRE((Retained) != nullptr);
			CHECK((FString(UTF8_TO_TCHAR(Retained->GetNamespace()))) == (FString(TEXT("N"))));
			CHECK(Retained->name == "AddOne");
			CHECK(Builder.GetDefinitions()->ValidateFrozenDefinitions());
			auto GraphLease = asCDefinitions::AdoptGraph(Builder.TakeDefinitions());
			REQUIRE(bool(GraphLease));
			Retained->AddRef();
		}
		CHECK(Retained->name == "AddOne");
		CHECK((Retained->GetEngine()) == nullptr);
		Retained->Release();
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.ParallelNamedBodiesKeepTheSameActualFunctionKeysAndObservations", "[Compile][BuilderStages]")
{
		FString Source = TEXT("int AddOne(int Value) { return Value + 1; }\n");
		for (int32 Index = 0; Index < 16; ++Index)
			Source += FString::Printf(TEXT("int Read%d() { return AddOne(%d); }\n"), Index, Index);
		FInput SerialInput(Source, 1), ParallelInput(Source, 8);
		asCBuilder Serial(SerialInput.Sources, SerialInput.Options), Parallel(ParallelInput.Sources, ParallelInput.Options);
		CHECK(Serial.RunThrough()); CHECK(Parallel.RunThrough());
		REQUIRE((Parallel.GetDefinitions()->GetFunctions().Num()) == (17));
		CHECK((Parallel.GetCompilationSession()->GetBodyAnalysisStatistics().StartedWorkers) == (8));
		CHECK((Parallel.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified)->Json) == (Serial.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified)->Json));
		CHECK((Parallel.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text) == (Serial.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.AutoGlobalsInferOnceThroughForwardInitializerDependencies", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("const auto Answer = Base + 2; const auto Base = 40; enum E { Value = Answer } int Read() { return Answer; }"), 4);
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
		const auto* Variable = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCVarDecl>(Builder.GetCompilationSession()->Lookup(TEXT("Answer"))[0]);
		CHECK(Variable->GetResolvedQualType().IsConst());
		const auto* Initializer = Variable->GetInitializer(); REQUIRE((Initializer) != nullptr);
		const bool Built = Builder.RunThrough();
		{
			INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
			CHECK(Built);
		}
		CHECK(Variable->GetInitializer() == Initializer);
		const auto* Global = Builder.GetDefinitions()->FindGlobalProperty(Variable->GetStableIdentity());
		REQUIRE((Global) != nullptr); CHECK((Global->type.GetTokenType() == ttInt && Global->type.IsReadOnly()));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.AutoInferenceCyclesAndMissingInitializersFailWithoutDefinitions", "[Compile][BuilderStages]")
{
		for (const TCHAR* Source : {TEXT("auto First = Second; auto Second = First;"), TEXT("auto Missing;"), TEXT("auto Invalid = null;"), TEXT("auto Invalid = {1, 2};")})
		{
			FInput Input(Source); asCBuilder Builder(Input.Sources, Input.Options);
			CHECK_FALSE(Builder.RunThrough()); CHECK_FALSE(bool(Builder.GetDefinitions()));
			CHECK_FALSE(Builder.GetCompilationSession()->IsPublishable());
		}
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.FunctionDefinitionModifiersReachActualTraitsAndFrozenAuthentication", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("local int Hidden() { return 1; } mixin int Twice(int Value) { return Value * 2; } class C { int Read() final { return 1; } C(int Value) {} }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		asCScriptFunction* Hidden = nullptr; asCScriptFunction* Twice = nullptr; asCScriptFunction* Read = nullptr; asCScriptFunction* Constructor = nullptr;
		for (auto* Function : Builder.GetDefinitions()->GetFunctions())
		{
			if (Function->name == "Hidden") Hidden = Function;
			if (Function->name == "Twice") Twice = Function;
			if (Function->name == "Read") Read = Function;
			if (Function->name == "C") Constructor = Function;
		}
		REQUIRE((Hidden) != nullptr); REQUIRE((Twice) != nullptr); REQUIRE((Read) != nullptr); REQUIRE((Constructor) != nullptr);
		CHECK((Hidden->IsMetadataLocal() && Twice->IsMixin() && Read->IsFinal()));
		CHECK(Builder.GetDefinitions()->ValidateFrozenDefinitions());
		Twice->SetMixin(false);
		CHECK_FALSE(Builder.GetDefinitions()->ValidateFrozenDefinitions());
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.EnumExplicitFloatConversionRetainsTypedConstantSemantics", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("const float64 Scale = 2.0; enum E { Answer = int(21.25 * Scale), Selected = 1.0 < 2.0 ? Answer : 0 }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool Built = Builder.RunThrough();
		{
			INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
			CHECK(Built);
		}
		const auto* Enum = static_cast<const asCEnumType*>(Builder.GetDefinitions()->GetTypes()[0]);
		int First = 0, Second = 0; Enum->GetEnumValueByIndex(0, &First); Enum->GetEnumValueByIndex(1, &Second);
		CHECK((First) == (42)); CHECK((Second) == (42));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.ParsedClassDefaultsProduceOneImplicitActualFunctionInSourceOrder", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("class Settings { int A; int B; default A = 20; default B = A + 22; }"), 4);
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool Built = Builder.RunThrough();
		{
			INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
			CHECK(Built);
		}
		const auto* Type = static_cast<const asCObjectType*>(Builder.GetDefinitions()->GetTypes()[0]);
		CHECK((Type->GetMethodCount()) == (asUINT(0)));
		REQUIRE((Builder.GetDefinitions()->GetFunctions().Num()) == (2));
		const asCScriptFunction* Function = nullptr;
		for (const auto* Candidate : Builder.GetDefinitions()->GetFunctions())
			if (Candidate->GetDeclarationKind() == AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::ClassDefault) Function = Candidate;
		REQUIRE((Function) != nullptr);
		CHECK(Function->GetDeclarationKind() == AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::ClassDefault);
		CHECK((Function->name.GetLength() == 0 && Function->objectType == Type));
		const AS_NAMESPACE_QUALIFIER asCFunctionDecl* ASTFunction = nullptr;
		for (const auto& Fragment : Builder.GetCompilationSession()->GetBodyFragments())
			if (Fragment.GetWorkItem().Function->GetFunctionKind() == AS_NAMESPACE_QUALIFIER asEFunctionKind::ClassDefault) ASTFunction = Fragment.GetWorkItem().Function;
		REQUIRE((ASTFunction) != nullptr);
		REQUIRE((ASTFunction->GetDeferredStatementRanges().Num()) == (2));
		CHECK(ASTFunction->GetDeferredStatementRanges()[0].Begin.ByteOffset < ASTFunction->GetDeferredStatementRanges()[1].Begin.ByteOffset);
		CHECK(Builder.GetDefinitions()->ValidateFrozenDefinitions());
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.GlobalInitializerAndDefaultArgumentsAreAnalyzedBeforeBodies", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("namespace N { const int Answer = 6 * 7; int Add(int Value = 42) { return Value; } int Use() { return Add(); } }"), 4);
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
		const auto* Session = Builder.GetCompilationSession();
		const auto* Global = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCVarDecl>(Session->Lookup(TEXT("Answer"))[0]);
		CHECK(Global->HasDeferredInitializer());
		CHECK((Global->GetInitializer()) == nullptr);
		CHECK(Builder.RunThrough());
		REQUIRE((Global->GetInitializer()) != nullptr);
		CHECK(Global->GetInitializer()->IsSealed());
		const auto* Definition = Builder.GetDefinitions()->FindGlobalProperty(Global->GetStableIdentity());
		REQUIRE((Definition) != nullptr);
		CHECK(Definition->type.IsReadOnly());
		const auto* Add = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Session->Lookup(TEXT("Add"))[0]);
		const auto* Function = Builder.GetDefinitions()->FindFunction(Add->GetStableIdentity());
		const char* Default = nullptr;
		CHECK((Function->GetParam(0, nullptr, nullptr, nullptr, &Default)) == (0));
		CHECK((FString(UTF8_TO_TCHAR(Default))) == (FString(TEXT("42"))));
		CHECK(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text.Contains(TEXT("global|")));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.InvalidDefaultInitializerCannotPublishDefinitions", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("int Add(int Value = Missing()) { return Value; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
		CHECK_FALSE(Builder.RunThrough());
		CHECK_FALSE(bool(Builder.GetDefinitions()));
		CHECK_FALSE(Builder.GetCompilationSession()->IsASTVerified());
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.TypedefKeepsItsEntityIdentityButCanonicalizesFunctionTypeUses", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("typedef int Count; Count Read(Count Value) { return Value; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		const auto* Session = Builder.GetCompilationSession();
		const auto* Alias = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCTypeAliasDecl>(Session->Lookup(TEXT("Count"))[0]);
		const auto* Read = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Session->Lookup(TEXT("Read"))[0]);
		CHECK(Alias->GetResolvedAliasedType() == Read->GetResolvedReturnType());
		const auto* Definition = Builder.GetDefinitions()->FindType(Alias->GetStableIdentity());
		REQUIRE((Definition) != nullptr);
		CHECK((Definition->GetFlags() & asOBJ_TYPEDEF) != 0);
		CHECK(static_cast<const asCTypedefType*>(Definition)->aliasForType.GetTokenType() == ttInt);
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.CyclicAliasesFailBeforeBodyAnalysis", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("typedef Other First; typedef First Other; First Read();"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected));
		CHECK_FALSE(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
		CHECK(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved)->Error.Contains(TEXT("cyclic-type-alias")));
		CHECK_FALSE(bool(Builder.GetDefinitions()));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.AuthoredAccessPoliciesReachFrozenDefinitionsAndOutliveTheBuilder", "[Compile][BuilderStages]")
{
		TUniquePtr<asCDefinitions> Definitions;
		asCObjectType* Type = nullptr;
		asCObjectProperty* Property = nullptr;
		asCScriptFunction* Method = nullptr;
		{
			FInput Input(TEXT("class Item { access Friends = private, Reader(readonly), *(editdefaults); access:Friends int Value; access:Friends int Read() const; }"));
			asCBuilder Builder(Input.Sources, Input.Options);
			const bool Built = Builder.RunThrough();
			{
				INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
				CHECK(Built);
			}
			Definitions = Builder.TakeDefinitions();
			CHECK(bool(Definitions));
			asCDefinitions* Set = Definitions.Get();
			for (auto* Candidate : Set->GetTypes())
				if (Candidate->name == "Item") Type = static_cast<asCObjectType*>(Candidate);
			REQUIRE((Type) != nullptr);
			asSAccessSpecifier* Policy = Type->GetAccessSpecifier("Friends");
			REQUIRE((Policy) != nullptr);
			CHECK(Policy->bIsPrivate);
			CHECK(Policy->bAnyEditDefaults);
			CHECK((Policy->permissions.GetLength()) == (asUINT(1)));
			CHECK(Policy->permissions[0].accessName == "Reader");
			CHECK(Policy->permissions[0].bReadOnly);
			for (asUINT Index = 0; Index < Type->GetPropertyCount(); ++Index)
				if (Type->properties[Index]->name == "Value") Property = Type->properties[Index];
			for (const auto* Function : Set->GetFunctions())
				if (Function->name == "Read") Method = const_cast<asCScriptFunction*>(Function);
			REQUIRE((Property) != nullptr);
			CHECK(Property->accessSpecifier == Policy);
			REQUIRE((Method) != nullptr);
			CHECK(Method->accessSpecifier == Policy);
			Type->AddRef();
		}
		CHECK(bool(Definitions));
		REQUIRE((Type->GetAccessSpecifier("Friends")) != nullptr);
		CHECK(Property->accessSpecifier == Type->GetAccessSpecifier("Friends"));
		Type->Release();
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.InvalidAccessPolicyDoesNotPublishDefinitions", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("class Item { access:Missing int Value; } int Later() { return 1; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK_FALSE(bool(Builder.GetDefinitions()));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.MemberAccessAndConstructionReachActualDefinitionObjects", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("class Value { int Number; Value(int Initial) { Number = Initial; } int Read() const { return Number; } }; int Use() { Value Local(7); return Local.Read(); }"), 4);
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool Built = Builder.RunThrough();
		{
			INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
			CHECK(Built);
		}
		const auto* Type = static_cast<const asCObjectType*>(Builder.GetDefinitions()->GetTypes()[0]);
		CHECK((Type->GetPropertyCount()) == (asUINT(1)));
		bool FoundConstructor = false;
		for (const auto* Function : Builder.GetDefinitions()->GetFunctions())
			if (Function->name == "Value") { FoundConstructor = true; CHECK((Function->objectType == Type && Function->traits.GetTrait(asTRAIT_CONSTRUCTOR))); }
		CHECK(FoundConstructor);
		CHECK((Builder.GetDefinitions()->GetBoundEngine()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.IndependentStagesPublishActualDefinitionsOnlyAfterExplicitFreeze", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("class Payload { int Value; int Read() { return 7; } };"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK((Builder.engine) == nullptr);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
		CHECK_FALSE(Builder.GetCompilationSession()->GetASTContext().IsSealed());
		CHECK_FALSE(bool(Builder.GetDefinitions()));
		CHECK(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified));
		CHECK(Builder.GetCompilationSession()->IsASTVerified());
		CHECK(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsBuilt));
		asCDefinitions* Definitions = Builder.GetDefinitions();
		REQUIRE((Definitions) != nullptr);
		CHECK((Definitions->GetState()) == (asEDefinitionState::Building));
		REQUIRE((Definitions->GetTypes().Num()) == (1));
		REQUIRE((Definitions->GetFunctions().Num()) == (2));
		CHECK((Definitions->GetBoundEngine()) == nullptr);
		CHECK(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::LayoutsFinalized));
		CHECK((Definitions->GetState()) == (asEDefinitionState::Building));
		CHECK(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen));
		CHECK((Definitions->GetState()) == (asEDefinitionState::Frozen));
		CHECK((Definitions->GetBoundEngine()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.FullAndSplitRunsProduceIdenticalStageObservations", "[Compile][BuilderStages]")
{
		FInput FullInput(TEXT("int First() { return 1; } int Second() { return 2; }"));
		FInput SplitInput(TEXT("int First() { return 1; } int Second() { return 2; }"), 4);
		asCBuilder Full(FullInput.Sources, FullInput.Options);
		asCBuilder Split(SplitInput.Sources, SplitInput.Options);
		CHECK(Full.RunThrough());
		for (uint8 Step = 1; Step < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Step)
		{
			const auto Stage = static_cast<AS_NAMESPACE_QUALIFIER asEBuilderStage>(Step);
			CHECK(Split.RunStage(Stage));
			CHECK((Split.GetStageResult(Stage)->Text) == (Full.GetStageResult(Stage)->Text));
			CHECK((Split.GetStageResult(Stage)->Json) == (Full.GetStageResult(Stage)->Json));
			TSharedPtr<FJsonObject> Parsed;
			CHECK(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Split.GetStageResult(Stage)->Json), Parsed));
		}
		CHECK((Split.GetCompilationSession()->GetBodyAnalysisStatistics().StartedWorkers) == (2));
		CHECK((Split.GetCompilationSession()->GetBodyAnalysisStatistics().AnalyzedFragments) == (2));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.EqualFunctionSignaturesShareTheCanonicalTypeButNotFunctionDefinitions", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("int First(int Left) { return Left; } int Second(int Right) { return Right; }"), 2);
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		const auto* Session = Builder.GetCompilationSession();
		const auto* First = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Session->Lookup(TEXT("First"))[0]);
		const auto* Second = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Session->Lookup(TEXT("Second"))[0]);
		CHECK((Second->GetResolvedSignature()) == (First->GetResolvedSignature()));
		CHECK_FALSE(First->GetStableIdentity() == Second->GetStableIdentity());
		TUniquePtr<asCDefinitions> Definitions = Builder.TakeDefinitions();
		REQUIRE((Definitions.Get()) != nullptr);
		REQUIRE((Definitions->FindFunction(First->GetStableIdentity())) != nullptr);
		REQUIRE((Definitions->FindFunction(Second->GetStableIdentity())) != nullptr);
		CHECK_FALSE(Definitions->FindFunction(First->GetStableIdentity()) == Definitions->FindFunction(Second->GetStableIdentity()));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.IllegalOrderDoesNotConsumeOrPoisonTheCurrentStage", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("int Value() { return 3; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK_FALSE(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen));
		CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
		CHECK(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed));
		CHECK_FALSE(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed));
		CHECK(Builder.RunThrough());
		CHECK(Builder.RunThrough());
		CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.PreprocessorSelectionIsRetainedAndDoesNotConstructDeclarations", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("#if ENABLED\nint Selected() { return 1; }\n#else\ninvalid @@@\n#endif\n"));
		Input.Options.PreprocessorFlags.Add(TEXT("ENABLED"), true);
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed));
		CHECK((Builder.GetCompilationSession()) == nullptr);
		REQUIRE((Builder.GetPreprocessedSources().Num()) == (1));
		CHECK(Builder.GetPreprocessedSources()[0].IsValid());
		CHECK(Builder.RunThrough());
		REQUIRE((Builder.GetDefinitions()->GetFunctions().Num()) == (1));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.RecoveryStopsDefinitionPublicationAndKeepsFailureObservation", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("int Broken() { return Missing; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed));
		CHECK_FALSE(bool(Builder.GetDefinitions()));
		const auto* Attempt = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed);
		REQUIRE((Attempt) != nullptr);
		CHECK_FALSE(Attempt->Succeeded);
		CHECK_FALSE(Attempt->Error.IsEmpty());
		CHECK_FALSE(Builder.RunThrough());
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.ForwardDefaultDependenciesAreIndependentOfDeclarationOrder", "[Compile][BuilderStages]")
{
		FInput Forward(TEXT("int First(int Value=Second()) { return Value; } int Second(int Value=7) { return Value; } int Use() { return First(); }"), 4);
		FInput Reverse(TEXT("int Second(int Value=7) { return Value; } int First(int Value=Second()) { return Value; } int Use() { return First(); }"), 1);
		asCBuilder A(Forward.Sources, Forward.Options);
		asCBuilder B(Reverse.Sources, Reverse.Options);
		CHECK(A.RunThrough()); CHECK(B.RunThrough());
		CHECK((B.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text) == (A.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.CyclicDefaultDependenciesCannotPublishDefinitions", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("int First(int Value=Second()) { return Value; } int Second(int Value=First()) { return Value; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK_FALSE(bool(Builder.GetDefinitions()));
		CHECK(Builder.GetCompilationSession()->SerializeStableBodyDiagnostics().Contains(TEXT("initializer-dependency-cycle")));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.EnumExpressionsResolveBeforeHostDeclarationOutput", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("enum Flags { A=6*7, B=A+1, C=1<<4, D=C|2, E };"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
		auto* Enumeration = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCRecordDecl>(Builder.GetCompilationSession()->Lookup(TEXT("Flags"))[0]);
		const int64 Expected[] = {42, 43, 16, 18, 19};
		int Index = 0;
		for (auto* Declaration : Enumeration->GetDecls())
		{
			auto* Constant = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(Declaration);
			CHECK(Constant->HasResolvedValue());
			CHECK((Constant->GetValue()) == (Expected[Index++]));
		}
		const bool Built = Builder.RunThrough();
		{
			INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
			CHECK(Built);
		}
		CHECK((Builder.GetDefinitions()->GetTypes()[0]->GetEnumValueCount()) == (asUINT(5)));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.EnumForwardAndGlobalConstantDependenciesUseOriginalTypedExpressions", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("enum Answer { Result=Answer::Base+Offset, Base=40 }; const int Offset=1+1;"));
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool Built = Builder.RunThrough();
		{
			INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
			CHECK(Built);
		}
		const auto* Result = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(Builder.GetCompilationSession()->Lookup(TEXT("Result"))[0]);
		CHECK((Result->GetValue()) == (int64(42)));
		const auto* Offset = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCVarDecl>(Builder.GetCompilationSession()->Lookup(TEXT("Offset"))[0]);
		REQUIRE((Offset->GetInitializer()) != nullptr);
		CHECK(Offset->GetInitializer()->IsSealed());
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.EnumShortCircuitDoesNotEvaluateUnselectedConstantFailure", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("enum Choice { Value=false ? 1/0 : 42 };"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(Builder.GetCompilationSession()->Lookup(TEXT("Value"))[0])->GetValue()) == (int64(42)));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.InvalidEnumConstantsFailBeforeDefinitionPublication", "[Compile][BuilderStages]")
{
		for (const TCHAR* Source : {TEXT("enum Bad { A=1/0 };"), TEXT("enum Bad { A=2147483647, B };"),
			TEXT("enum Bad { A=1<<32 };"), TEXT("enum Bad { A=B, B=A };"), TEXT("int Get(){return 1;} enum Bad { A=Get() };"), TEXT("enum Bad { A=1.5 }; ")})
		{
			FInput Input(Source); asCBuilder Builder(Input.Sources, Input.Options);
			CHECK_FALSE(Builder.RunThrough());
			CHECK_FALSE(bool(Builder.GetDefinitions()));
			CHECK_FALSE(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved)->Succeeded);
		}
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.InvalidOptionsRejectBeforeLexing", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("void Valid() {}"));
		Input.Options.StableScope.Reset();
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed));
		REQUIRE((Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady)) != nullptr);
		CHECK_FALSE(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady)->Succeeded);
		CHECK((Builder.GetCompilationSession()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.EmptyTranslationUnitHasAValidVerifiedSourceAnchor", "[Compile][BuilderStages]")
{
		FInput Input(TEXT(""));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		REQUIRE((Builder.GetDefinitions()->GetTypes().Num()) == (0));
		REQUIRE((Builder.GetDefinitions()->GetFunctions().Num()) == (0));
		CHECK((Builder.GetCompilationSession()->GetBodyAnalysisStatistics().StartedWorkers) == (0));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.ForeignDiagnosticSnapshotRejectsTheBuilderInput", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("void Work() {}"));
		FInput Foreign(TEXT("void Elsewhere() {}"));
		asCBuilder Builder(Input.Sources, Input.Options);
		asCBuilder Other(Foreign.Sources, Foreign.Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
		CHECK(Other.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
		TConstArrayView<uint8> Slice;
		const AS_NAMESPACE_QUALIFIER asCSourceRange Mixed(
			Builder.GetSourceManager()->MakeLocation(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), 0),
			Other.GetSourceManager()->MakeLocation(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), 1));
		CHECK_FALSE(Builder.GetSourceManager()->TryGetBytes(Mixed, Slice));
		CHECK_FALSE(Other.GetSourceManager()->TryGetBytes(Mixed, Slice));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.BodyLookupUsesItsNamespaceBeforeUnrelatedSameNameDeclarations", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("namespace A { class Item {}; int Read() { Item Local; return 1; } int Use() { return Read(); } } "
			"namespace B { class Item {}; int Read() { Item Local; return 2; } int Use() { return Read(); } }"), 4);
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		const auto* Session = Builder.GetCompilationSession();
		REQUIRE((Session->GetBodyFragments().Num()) == (6));
		REQUIRE((Builder.GetDefinitions()->GetTypes().Num()) == (2));
		REQUIRE((Builder.GetDefinitions()->GetFunctions().Num()) == (6));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.UnrelatedNamespaceDeclarationsAreNotImplicitlyVisible", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("namespace A { int Hidden() { return 1; } } namespace B { int Use() { return Hidden(); } }"), 2);
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK_FALSE(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed)->Succeeded);
		CHECK_FALSE(bool(Builder.GetDefinitions()));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.UnknownConditionalFlagStopsBeforeDeclarationCollection", "[Compile][BuilderStages]")
{
		FInput Input(TEXT("#if MISSING\nvoid Work() {}\n#endif\n"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK((Builder.GetCompilationSession()) == nullptr);
		const auto* Attempt = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed);
		REQUIRE((Attempt) != nullptr);
		CHECK_FALSE(Attempt->Succeeded);
		CHECK_FALSE(Attempt->Diagnostics.IsEmpty());
		CHECK_FALSE(bool(Builder.GetDefinitions()));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.ManyParallelBodiesRetainTheSerialCanonicalProjection", "[Compile][BuilderStages]")
{
		FString Source;
		for (int32 Index = 0; Index < 64; ++Index)
			Source += FString::Printf(TEXT("int Function%d() { return %d; }\n"), Index, Index);
		FInput SerialInput(Source, 1);
		FInput ParallelInput(Source, 8);
		asCBuilder Serial(SerialInput.Sources, SerialInput.Options);
		asCBuilder Parallel(ParallelInput.Sources, ParallelInput.Options);
		CHECK(Serial.RunThrough());
		CHECK(Parallel.RunThrough());
		CHECK((Parallel.GetCompilationSession()->GetBodyAnalysisStatistics().StartedWorkers) == (8));
		CHECK((Parallel.GetCompilationSession()->GetBodyAnalysisStatistics().AnalyzedFragments) == (64));
		CHECK((Parallel.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified)->Json) == (Serial.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified)->Json));
		CHECK((Parallel.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text) == (Serial.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.FrozenImageOutlivesTheBuilderAndRetainsIdentityContext", "[Compile][BuilderStages]")
{
		TUniquePtr<asCDefinitions> Definitions;
		{
			FInput Input(TEXT("class Kept {};"));
			asCBuilder Builder(Input.Sources, Input.Options);
			CHECK(Builder.RunThrough());
			Definitions = Builder.TakeDefinitions();
		}
		CHECK(Definitions->GetIdentityContext().IsValid());
		REQUIRE((Definitions->GetTypes().Num()) == (1));
		CHECK((FString(UTF8_TO_TCHAR(Definitions->GetTypes()[0]->GetName()))) == (FString(TEXT("Kept"))));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.DefinitionDumpDistinguishesSameSizeFieldsWithDifferentTypes", "[Compile][BuilderStages]")
{
		FInput IntegerInput(TEXT("struct Payload { int Value; };"));
		FInput FloatInput(TEXT("struct Payload { float32 Value; };"));
		asCBuilder IntegerBuilder(IntegerInput.Sources, IntegerInput.Options);
		asCBuilder FloatBuilder(FloatInput.Sources, FloatInput.Options);
		CHECK(IntegerBuilder.RunThrough());
		CHECK(FloatBuilder.RunThrough());
		CHECK((FloatBuilder.GetDefinitions()->GetTypes()[0]->GetSize()) == (IntegerBuilder.GetDefinitions()->GetTypes()[0]->GetSize()));
		CHECK((IntegerBuilder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text) != (FloatBuilder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)->Text));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.LayoutFailureRetainsExactReasonAndDoesNotFreezeTheDraft", "[Compile][BuilderStages]")
	{
		FInput Input(TEXT("struct Left { Right Next; }; struct Right { Left Previous; };"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsBuilt));
		auto Draft = Builder.GetDefinitions();
		REQUIRE(Draft != nullptr);
		CHECK((Draft->GetState()) == (asEDefinitionState::Building));
		CHECK_FALSE(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::LayoutsFinalized));
		const auto* Attempt = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::LayoutsFinalized);
		CHECK(Attempt->MetadataStatus.IsSet());
		CHECK((Attempt->MetadataStatus.GetValue()) == (asEDefinitionResult::RecursiveValueType));
		CHECK_FALSE(bool(Builder.GetDefinitions()));
		CHECK_FALSE(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen));
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.PreprocessorIfdefRequiresEnabledGatesDisabledFlag", "[Compile][BuilderStages]")
	{
		const FString Source = TEXT(
			"#ifdef MYFLAG\n"
			"int FromIfdef() { return 1; }\n"
			"#else\n"
			"int FromElse() { return 2; }\n"
			"#endif\n"
			"#ifndef MYFLAG\n"
			"int FromIfndef() { return 3; }\n"
			"#endif\n");

		// Default mode: #ifdef checks key presence, so a disabled flag still takes the active branch
		{
			FInput Input(Source);
			Input.Options.PreprocessorFlags.Add(TEXT("MYFLAG"), false);
			CHECK_FALSE(Input.Options.PreprocessorIfdefRequiresEnabled);

			asCBuilder Builder(Input.Sources, Input.Options);
			const bool bBuilt = Builder.RunThrough();
			{
				INFO(TCHAR_TO_UTF8(*Input.DescribeFailure(Builder)));
				REQUIRE(bBuilt);
			}

			bool bHasIfdef = false;
			bool bHasElse = false;
			bool bHasIfndef = false;
			for (const asCScriptFunction* Function : Builder.GetDefinitions()->GetFunctions())
			{
				if (Function->name == "FromIfdef")
				{
					bHasIfdef = true;
				}
				else if (Function->name == "FromElse")
				{
					bHasElse = true;
				}
				else if (Function->name == "FromIfndef")
				{
					bHasIfndef = true;
				}
			}

			CHECK(bHasIfdef);
			CHECK_FALSE(bHasElse);
			CHECK_FALSE(bHasIfndef);
		}

		// Unreal single-pass mode: #ifdef requires the flag to be enabled
		{
			FInput Input(Source);
			Input.Options.PreprocessorFlags.Add(TEXT("MYFLAG"), false);
			Input.Options.PreprocessorIfdefRequiresEnabled = true;

			asCBuilder Builder(Input.Sources, Input.Options);
			const bool bBuilt = Builder.RunThrough();
			{
				INFO(TCHAR_TO_UTF8(*Input.DescribeFailure(Builder)));
				REQUIRE(bBuilt);
			}

			bool bHasIfdef = false;
			bool bHasElse = false;
			bool bHasIfndef = false;
			for (const asCScriptFunction* Function : Builder.GetDefinitions()->GetFunctions())
			{
				if (Function->name == "FromIfdef")
				{
					bHasIfdef = true;
				}
				else if (Function->name == "FromElse")
				{
					bHasElse = true;
				}
				else if (Function->name == "FromIfndef")
				{
					bHasIfndef = true;
				}
			}

			CHECK_FALSE(bHasIfdef);
			CHECK(bHasElse);
			CHECK(bHasIfndef);
		}
	}

	TEST_CASE("AngelscriptCore.Compile.BuilderStages.SyntheticSourceAndRecordMembersPreserveSnapshotAndEmitByteCode", "[Compile][BuilderStages]")
	{
		FInput Input(TEXT("class Widget { int BaseValue; };"));
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected));

		const AS_NAMESPACE_QUALIFIER asCSourceManager* Sources = Builder.GetSourceManager();
		REQUIRE(Sources != nullptr);
		const uint64 SnapshotBefore = Sources->GetSnapshotID();

		AS_NAMESPACE_QUALIFIER asCCompilationSession* Session = Builder.GetCompilationSession();
		REQUIRE(Session != nullptr);
		AS_NAMESPACE_QUALIFIER asCTranslationUnitDecl* Unit = Session->GetTranslationUnit();
		REQUIRE(Unit != nullptr);

		const TConstArrayView<AS_NAMESPACE_QUALIFIER asCDecl*> FoundWidgets = Unit->Lookup(TEXT("Widget"));
		REQUIRE(FoundWidgets.Num() == 1);
		auto* Widget = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCRecordDecl>(FoundWidgets[0]);
		REQUIRE(Widget != nullptr);

		REQUIRE(Session->AppendSyntheticRecordMembers(*Widget, TEXT("Widget.SyntheticMembers.as"), TEXT("int GetDouble() const { return BaseValue * 2; }")));
		REQUIRE(Session->AppendSyntheticSource(TEXT("Widget.SyntheticCompanion.as"), TEXT("int UseWidget() { Widget Local; Local.BaseValue = 21; return Local.GetDouble(); }")));

		CHECK(Sources->GetSnapshotID() == SnapshotBefore);
		CHECK(Session->GetASTContext().GetSources().GetSnapshotID() == SnapshotBefore);

		const bool bBuilt = Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted);
		{
			INFO(TCHAR_TO_UTF8(*Input.DescribeFailure(Builder)));
			REQUIRE(bBuilt);
		}

		CHECK(Builder.GetStage() == AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted);
		CHECK(Session->IsASTVerified());
		REQUIRE(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified) != nullptr);
		CHECK(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified)->Succeeded);
		REQUIRE(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted) != nullptr);
		CHECK(Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted)->Succeeded);

		const TConstArrayView<AS_NAMESPACE_QUALIFIER asCDecl*> FoundMethod = Session->Lookup(TEXT("GetDouble"));
		const TConstArrayView<AS_NAMESPACE_QUALIFIER asCDecl*> FoundCompanion = Session->Lookup(TEXT("UseWidget"));
		REQUIRE(FoundMethod.Num() == 1);
		REQUIRE(FoundCompanion.Num() == 1);
		const auto* SyntheticMethod = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(FoundMethod[0]);
		const auto* SyntheticCompanion = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(FoundCompanion[0]);
		REQUIRE(SyntheticMethod != nullptr);
		REQUIRE(SyntheticCompanion != nullptr);
		CHECK(SyntheticMethod->GetSourceRange().Begin.SnapshotID == SnapshotBefore);
		CHECK(SyntheticCompanion->GetSourceRange().Begin.SnapshotID == SnapshotBefore);

		bool bFoundMethod = false;
		bool bFoundCompanion = false;
		for (const asCScriptFunction* Function : Builder.GetDefinitions()->GetFunctions())
		{
			if (Function->name == "GetDouble")
			{
				bFoundMethod = true;
			}
			else if (Function->name == "UseWidget")
			{
				bFoundCompanion = true;
			}
		}
		CHECK(bFoundMethod);
		CHECK(bFoundCompanion);
	}
}
