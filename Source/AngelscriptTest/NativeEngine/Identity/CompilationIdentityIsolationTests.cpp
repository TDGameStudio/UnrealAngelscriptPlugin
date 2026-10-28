#include "CQTest.h"
#include "frontend/AST/as_type_context.h"
#include "../SourceExecution/NativeSourceExecutionTestSupport.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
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

TEST_CLASS_WITH_FLAGS(CompilationIdentityIsolation, "Angelscript.UnitTest.NativeEngine.Identity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(SiblingCompilationsKeepDefinitionFactsAndFrozenAuthenticationIndependent)
	{
		auto Parent=MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
		const asUINT ParentCount=Parent->GetIdentityRegistry().GetIdentityCount();
		auto FirstContext=ChildContext(Parent), SecondContext=ChildContext(Parent);
		FSourceExecutionInput First(TEXT("class Record {}"), FirstContext, nullptr), Second(TEXT("class Record { Record() {} }"), SecondContext, nullptr);
		First.Options.StableScope=Second.Options.StableScope=TEXT("same-source-declaration");
		asCBuilder FirstBuilder(First.Sources,First.Options), SecondBuilder(Second.Sources,Second.Options);
		ASSERT_THAT(IsTrue(FirstBuilder.RunThrough(), *DescribeBuilderFailure(FirstBuilder)));
		ASSERT_THAT(IsTrue(SecondBuilder.RunThrough(), *DescribeBuilderFailure(SecondBuilder)));
		auto* A=Constructor(FirstBuilder); auto* B=Constructor(SecondBuilder); ASSERT_THAT(IsNotNull(A)); ASSERT_THAT(IsNotNull(B));
		ASSERT_THAT(IsTrue(A->GetStableKey()==B->GetStableKey()));
		ASSERT_THAT(IsTrue(A->traits.GetTrait(asTRAIT_GENERATED_FUNCTION))); ASSERT_THAT(IsFalse(B->traits.GetTrait(asTRAIT_GENERATED_FUNCTION)));
		ASSERT_THAT(IsTrue(FirstBuilder.GetDefinitions()->ValidateFrozenDefinitions())); ASSERT_THAT(IsTrue(SecondBuilder.GetDefinitions()->ValidateFrozenDefinitions()));
		A->traits.SetTrait(asTRAIT_GENERATED_FUNCTION,false);
		ASSERT_THAT(IsFalse(FirstBuilder.GetDefinitions()->ValidateFrozenDefinitions()));
		ASSERT_THAT(IsTrue(SecondBuilder.GetDefinitions()->ValidateFrozenDefinitions()));
		A->traits.SetTrait(asTRAIT_GENERATED_FUNCTION,true);
		ASSERT_THAT(IsTrue(FirstBuilder.GetDefinitions()->ValidateFrozenDefinitions()));
		ASSERT_THAT(AreEqual(ParentCount,Parent->GetIdentityRegistry().GetIdentityCount()));
	}
	TEST_METHOD(ChildSeesExplicitParentIdentitiesAddedAfterCreation)
	{
		auto Parent=MakeShared<asCTypeContext, ESPMode::ThreadSafe>(); auto Child=ChildContext(Parent);
		asSStableKey Key; ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded,Parent->InternPrimitiveTypeUse(asEPrimitiveType::Int64,Key)));
		asSStableTypeUseDescriptor Type; ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded,Child->GetIdentityRegistry().ResolveTypeUse(Key,Type)));
		ASSERT_THAT(AreEqual(asEPrimitiveType::Int64,Type.Primitive));
		ASSERT_THAT(IsTrue(Child->GetIdentityRegistry().IsBasedOn(Parent->GetIdentityRegistry())));
		ASSERT_THAT(IsFalse(Parent->GetIdentityRegistry().IsBasedOn(Child->GetIdentityRegistry())));
	}
	TEST_METHOD(SiblingDefinitionGraphsRemainForeignEvenWithOneParent)
	{
		auto Parent=MakeShared<asCTypeContext, ESPMode::ThreadSafe>(); auto First=ChildContext(Parent), Second=ChildContext(Parent);
		FSourceExecutionInput Source(TEXT("class Record {}"),First, nullptr); asCBuilder SourceBuilder(Source.Sources,Source.Options);
		ASSERT_THAT(IsTrue(SourceBuilder.RunThrough(),*DescribeBuilderFailure(SourceBuilder)));
		FSourceExecutionInput Control(TEXT("int Read() { return 7; }"),Second, nullptr); asCBuilder ControlBuilder(Control.Sources,Control.Options);
		ASSERT_THAT(IsTrue(ControlBuilder.RunThrough(),*DescribeBuilderFailure(ControlBuilder)));
		FSourceExecutionInput Rejected(TEXT("int Read() { return 7; }"),Second,SourceBuilder.GetDefinitions()); asCBuilder RejectedBuilder(Rejected.Sources,Rejected.Options);
		ASSERT_THAT(IsFalse(RejectedBuilder.RunThrough()));
		ASSERT_THAT(IsTrue(DescribeBuilderFailure(RejectedBuilder).Contains(TEXT("external-definitions-rejected"))));
		ASSERT_THAT(IsFalse(Second->GetIdentityRegistry().IsBasedOn(First->GetIdentityRegistry())));
	}
};
#endif
