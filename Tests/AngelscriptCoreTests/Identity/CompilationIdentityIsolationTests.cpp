#include "TestHarness.h"
#include "frontend/AST/as_type_context.h"
#include "NativeEngineTestSupport.h"
#include "as_builder.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"


namespace CompilationIdentityIsolationTestHelpers
{
struct FSourceExecutionInput
{
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	explicit FSourceExecutionInput(
		const FString& Source,
		TSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> TypeContext,
		asCDefinitions* Host)
	{
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("Main.as"), Source));
		Options.StableScope = TEXT("vm-source");
		if (TypeContext.IsValid())
		{
			Options.TypeContext = TypeContext;
		}
		if (Host)
		{
			Options.Dependencies.Add(Host);
		}
	}
};

inline FString DescribeBuilderFailure(const asCBuilder& Builder)
{
	FString Out = FString::Printf(TEXT("stage=%d"), int32(Builder.GetStage()));
	for (uint8 Stage = 0; Stage < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Stage)
	{
		if (const auto* Result = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage)))
		{
			Out += FString::Printf(TEXT(" | %d succ=%d err=%s text=%s"),
				int32(Stage), Result->Succeeded ? 1 : 0, *Result->Error, *Result->Text);
		}
	}
	return Out;
}

	TSharedRef<asCTypeContext, ESPMode::ThreadSafe> ChildContext(const TSharedRef<asCTypeContext, ESPMode::ThreadSafe>& Parent)
	{
		return MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Parent->GetOptions(),
			MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(Parent->GetIdentityRegistryOwner()));
	}
	asCScriptFunction* Constructor(asCBuilder& Builder)
	{
		for (auto* Function : Builder.GetDefinitions()->GetFunctions())
			if (Function->GetDeclarationKind() == asEFunctionIdentityKind::Constructor) return Function;
		return nullptr;
	}
}

TEST_CASE("AngelscriptCore.Identity.CompilationIdentityIsolation.SiblingCompilationsKeepDefinitionFactsAndFrozenAuthenticationIndependent", "[Identity][CompilationIdentityIsolation]")
{
	using namespace CompilationIdentityIsolationTestHelpers;

	auto Parent=MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
	const asUINT ParentCount=Parent->GetIdentityRegistry().GetIdentityCount();
	auto FirstContext=ChildContext(Parent), SecondContext=ChildContext(Parent);
	FSourceExecutionInput First(TEXT("class Record {}"), FirstContext, nullptr), Second(TEXT("class Record { Record() {} }"), SecondContext, nullptr);
	First.Options.StableScope=Second.Options.StableScope=TEXT("same-source-declaration");
	asCBuilder FirstBuilder(First.Sources,First.Options), SecondBuilder(Second.Sources,Second.Options);
	{ INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(FirstBuilder))); CHECK(FirstBuilder.RunThrough()); }
	{ INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(SecondBuilder))); CHECK(SecondBuilder.RunThrough()); }
	auto* A=Constructor(FirstBuilder); auto* B=Constructor(SecondBuilder); REQUIRE(A != nullptr); REQUIRE(B != nullptr);
	CHECK(A->GetStableKey()==B->GetStableKey());
	CHECK(A->traits.GetTrait(asTRAIT_GENERATED_FUNCTION)); CHECK_FALSE(B->traits.GetTrait(asTRAIT_GENERATED_FUNCTION));
	CHECK(FirstBuilder.GetDefinitions()->ValidateFrozenDefinitions()); CHECK(SecondBuilder.GetDefinitions()->ValidateFrozenDefinitions());
	A->traits.SetTrait(asTRAIT_GENERATED_FUNCTION,false);
	CHECK_FALSE(FirstBuilder.GetDefinitions()->ValidateFrozenDefinitions());
	CHECK(SecondBuilder.GetDefinitions()->ValidateFrozenDefinitions());
	A->traits.SetTrait(asTRAIT_GENERATED_FUNCTION,true);
	CHECK(FirstBuilder.GetDefinitions()->ValidateFrozenDefinitions());
	CHECK(Parent->GetIdentityRegistry().GetIdentityCount() == ParentCount);
}

TEST_CASE("AngelscriptCore.Identity.CompilationIdentityIsolation.ChildSeesExplicitParentIdentitiesAddedAfterCreation", "[Identity][CompilationIdentityIsolation]")
{
	using namespace CompilationIdentityIsolationTestHelpers;

	auto Parent=MakeShared<asCTypeContext, ESPMode::ThreadSafe>(); auto Child=ChildContext(Parent);
	asSStableKey Key; CHECK(Parent->InternPrimitiveTypeUse(asEPrimitiveType::Int64,Key) == (asETypeIdentityStatus::Succeeded));
	asSStableTypeUseDescriptor Type; CHECK(Child->GetIdentityRegistry().ResolveTypeUse(Key,Type) == (asETypeIdentityStatus::Succeeded));
	CHECK(Type.Primitive == (asEPrimitiveType::Int64));
	CHECK(Child->GetIdentityRegistry().IsBasedOn(Parent->GetIdentityRegistry()));
	CHECK_FALSE(Parent->GetIdentityRegistry().IsBasedOn(Child->GetIdentityRegistry()));
}

TEST_CASE("AngelscriptCore.Identity.CompilationIdentityIsolation.SiblingDefinitionGraphsRemainForeignEvenWithOneParent", "[Identity][CompilationIdentityIsolation]")
{
	using namespace CompilationIdentityIsolationTestHelpers;

	auto Parent=MakeShared<asCTypeContext, ESPMode::ThreadSafe>(); auto First=ChildContext(Parent), Second=ChildContext(Parent);
	FSourceExecutionInput Source(TEXT("class Record {}"),First, nullptr); asCBuilder SourceBuilder(Source.Sources,Source.Options);
	{ INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(SourceBuilder))); CHECK(SourceBuilder.RunThrough()); }
	FSourceExecutionInput Control(TEXT("int Read() { return 7; }"),Second, nullptr); asCBuilder ControlBuilder(Control.Sources,Control.Options);
	{ INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(ControlBuilder))); CHECK(ControlBuilder.RunThrough()); }
	FSourceExecutionInput Rejected(TEXT("int Read() { return 7; }"),Second,SourceBuilder.GetDefinitions()); asCBuilder RejectedBuilder(Rejected.Sources,Rejected.Options);
	CHECK_FALSE(RejectedBuilder.RunThrough());
	CHECK(DescribeBuilderFailure(RejectedBuilder).Contains(TEXT("external-definitions-rejected")));
	CHECK_FALSE(Second->GetIdentityRegistry().IsBasedOn(First->GetIdentityRegistry()));
}

