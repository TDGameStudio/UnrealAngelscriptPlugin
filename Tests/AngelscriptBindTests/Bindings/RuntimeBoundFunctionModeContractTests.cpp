#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "frontend/AST/as_type_context.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeBoundFunctionModeContractTests_BoundFunctionModeContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    static int32 NativeValue(){return 17;}
    struct FHost
    {
        TUniquePtr<asCDefinitions> Definitions;FAngelscriptBindState State;TUniquePtr<FAngelscriptBinds> Binds;
        explicit FHost(FAutomationTestBase& Test)
        {
            asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;Definitions=asCDefinitions::Create(Options);
            if(!Test.TestNotNull(TEXT("Actual detached Host definitions"),Definitions.Get()))return;
            auto Types=MakeShared<asCTypeContext,ESPMode::ThreadSafe>();
            if(!Test.TestEqual(TEXT("Actual Host stable identity context"),Definitions->SetIdentityContext(Types),asEDefinitionResult::Succeeded))return;
            Binds=MakeUnique<FAngelscriptBinds>(*Definitions,State);
        }
        FAngelscriptBoundFunction Add(const ANSICHAR* Signature){return Binds->BindGlobalFunctionForTarget(Signature,&NativeValue);}
    };
public:
    void DetachedHostValidityDoesNotRequireOrFabricateSdkIdentity()
    {
        FAngelscriptBoundFunction Empty;ASSERT_THAT(IsFalse(Empty.IsValid()));
        ASSERT_THAT(IsFalse(FAngelscriptBoundFunction::ForHostMetadata(nullptr).IsValid()));
        ASSERT_THAT(IsFalse(FAngelscriptBoundFunction(nullptr,0).IsValid()));
        FHost Host(*TestRunner);ASSERT_THAT(IsNotNull(Host.Binds.Get()));if(!Host.Binds)return;
        auto Bound=Host.Add("int HostValue()");ASSERT_THAT(IsFalse(Host.Binds->HasRegistrationFailure()));
        ASSERT_THAT(AreEqual(1,Host.Definitions->GetFunctions().Num()));auto* Function=Host.Definitions->GetFunctions()[0];
        ASSERT_THAT(IsNotNull(Function));ASSERT_THAT(IsNull(Function->GetEngine()));ASSERT_THAT(IsTrue(Bound.IsValid()));
        ASSERT_THAT(AreEqual(0,Bound.GetFunctionId()));ASSERT_THAT(IsNull(Bound.GetFunction()));
        const auto Copy=Bound;ASSERT_THAT(IsTrue(Copy.IsValid()));ASSERT_THAT(IsNull(Copy.GetFunction()));
        Bound.Documentation(TEXT("Host authoring does not write SDK documentation"));
        Bound.NativeConstructor("UnusedHostType").NativeDestructor("UnusedHostType").NativeAssignment("UnusedHostType");
        Bound.NativeUObjectCast(TEXT("UObject"),false).NativeMethod("UnusedHostMethod").NativeFunction("UnusedHostFunction").NativeFunctionHeader("UnusedHostFunction","UnusedHostHeader.h");
        Bound.NativeUFunction(nullptr,TEXT("UnusedHostUFunction")).NativeTArrayIndex().NativeTArrayIteratorCreate().NativeTArrayIteratorProceed();
        Bound.NativeTemplateInstantiatedCall("UnusedHostTemplate").NativeDelegateExecute().NativeMulticastExecute().NativeEventFunctionExecute().NativePushArgument().NativePushArgumentRef();
        ASSERT_THAT(IsTrue(Bound.IsValid()));ASSERT_THAT(IsNull(Bound.GetFunction()));ASSERT_THAT(IsNull(Function->GetEngine()));ASSERT_THAT(IsFalse(Host.Binds->HasRegistrationFailure()));
    }
    void CopiedInterleavedHostResultsKeepExactOwnerAndSurviveFreeze()
    {
        FHost A(*TestRunner),B(*TestRunner);ASSERT_THAT(IsNotNull(A.Binds.Get()));ASSERT_THAT(IsNotNull(B.Binds.Get()));if(!A.Binds || !B.Binds)return;
        auto First=A.Add("int SameName()");auto Second=B.Add("int SameName()");auto Copy=First;
        ASSERT_THAT(IsTrue(First.IsValid()));ASSERT_THAT(IsTrue(Second.IsValid()));ASSERT_THAT(IsTrue(Copy.IsValid()));
        auto* FunctionA=A.Definitions->GetFunctions()[0];auto* FunctionB=B.Definitions->GetFunctions()[0];
        ASSERT_THAT(IsTrue(FunctionA!=FunctionB));ASSERT_THAT(IsFalse(FunctionA->traits.GetTrait(asTRAIT_NODISCARD)));ASSERT_THAT(IsFalse(FunctionB->traits.GetTrait(asTRAIT_NODISCARD)));
        Copy.NoDiscard();ASSERT_THAT(IsTrue(FunctionA->traits.GetTrait(asTRAIT_NODISCARD)));ASSERT_THAT(IsFalse(FunctionB->traits.GetTrait(asTRAIT_NODISCARD)));
        First.NoDiscard(false);Second.NoDiscard();ASSERT_THAT(IsFalse(FunctionA->traits.GetTrait(asTRAIT_NODISCARD)));ASSERT_THAT(IsTrue(FunctionB->traits.GetTrait(asTRAIT_NODISCARD)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,A.Definitions->FinalizeLayouts()));ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,B.Definitions->FinalizeLayouts()));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,A.Definitions->Freeze()));ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,B.Definitions->Freeze()));
        ASSERT_THAT(IsTrue(A.Definitions->IsFrozen()));ASSERT_THAT(IsTrue(B.Definitions->IsFrozen()));
        ASSERT_THAT(IsTrue(First.IsValid()));ASSERT_THAT(IsTrue(Second.IsValid()));ASSERT_THAT(IsTrue(Copy.IsValid()));
        ASSERT_THAT(IsNull(First.GetFunction()));ASSERT_THAT(IsNull(Second.GetFunction()));
        ASSERT_THAT(IsNull(FunctionA->GetEngine()));ASSERT_THAT(IsNull(FunctionB->GetEngine()));
        ASSERT_THAT(IsFalse(FunctionA->traits.GetTrait(asTRAIT_NODISCARD)));ASSERT_THAT(IsTrue(FunctionB->traits.GetTrait(asTRAIT_NODISCARD)));
    }
};

TEST_CASE("AngelscriptBind.Bindings.BoundFunctionModeContracts.DetachedHostValidityDoesNotRequireOrFabricateSdkIdentity", "[Bindings][BoundFunctionModeContracts]")
{
	FBindFixture_RuntimeBoundFunctionModeContractTests_BoundFunctionModeContracts_0 FixtureInstance;
	FixtureInstance.DetachedHostValidityDoesNotRequireOrFabricateSdkIdentity();
}
TEST_CASE("AngelscriptBind.Bindings.BoundFunctionModeContracts.CopiedInterleavedHostResultsKeepExactOwnerAndSurviveFreeze", "[Bindings][BoundFunctionModeContracts]")
{
	FBindFixture_RuntimeBoundFunctionModeContractTests_BoundFunctionModeContracts_0 FixtureInstance;
	FixtureInstance.CopiedInterleavedHostResultsKeepExactOwnerAndSurviveFreeze();
}

#endif
