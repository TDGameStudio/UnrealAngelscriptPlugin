#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace ContextPoolLifetimeContractsPrivate
{
    static int32 NativeValue(){return 73;}
    struct FCurrentRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int PoolLifetimeSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };
    struct FBindFixture_RuntimeContextPoolLifetimeContractTests_ContextPoolLifetimeContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ContextPoolLifetimeContracts = FBindFixture_RuntimeContextPoolLifetimeContractTests_ContextPoolLifetimeContracts_0;

        void ReturnUsesReceivingEngineAndRetirementPreservesOtherOwnerPool()
        {
            FCurrentRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);auto* A=RuntimeA.Start(TEXT("ASPoolLifetimeA")),*B=RuntimeB.Start(TEXT("ASPoolLifetimeB"));ASSERT_THAT(IsTrue(A!=nullptr&&B!=nullptr));
            asIScriptEngine* SdkA=A->GetScriptEngine(),*SdkB=B->GetScriptEngine();
            const int32 Before=FAngelscriptEngine::GetLocalPooledContextCountForTesting(nullptr);
            ASSERT_THAT(AreEqual(0,FAngelscriptEngine::GetLocalPooledContextCountForTesting(SdkA)));ASSERT_THAT(AreEqual(0,FAngelscriptEngine::GetLocalPooledContextCountForTesting(SdkB)));
            FAngelscriptBinds BindsB(*B);auto Function=BindsB.BindGlobalFunctionForTarget("int PoolNativeValue()",&NativeValue);ASSERT_THAT(IsTrue(Function>=0));auto* FunctionView=SdkB->GetFunctionById(Function);ASSERT_THAT(IsNotNull(FunctionView));
            asIScriptContext* ContextA=SdkA->RequestContext(),*ContextB=SdkB->RequestContext();ASSERT_THAT(IsTrue(ContextA!=nullptr&&ContextB!=nullptr&&ContextA!=ContextB));
            ASSERT_THAT(IsTrue(ContextA->GetEngine()==SdkA&&ContextB->GetEngine()==SdkB));
            ASSERT_THAT(AreEqual(0,ContextB->Prepare(FunctionView)));ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),ContextB->Execute()));ASSERT_THAT(AreEqual(asDWORD(73),ContextB->GetReturnDWord()));
            {FAngelscriptEngineScope ScopeB(*B);SdkA->ReturnContext(ContextA);}
            {FAngelscriptEngineScope ScopeA(*A);SdkB->ReturnContext(ContextB);}
            ASSERT_THAT(AreEqual(1,FAngelscriptEngine::GetLocalPooledContextCountForTesting(SdkA)));ASSERT_THAT(AreEqual(1,FAngelscriptEngine::GetLocalPooledContextCountForTesting(SdkB)));
            ASSERT_THAT(AreEqual(Before+2,FAngelscriptEngine::GetLocalPooledContextCountForTesting(nullptr)));
            RuntimeA.Fixture.StopCompiled();A=nullptr;
            ASSERT_THAT(AreEqual(Before+1,FAngelscriptEngine::GetLocalPooledContextCountForTesting(nullptr)));
            ASSERT_THAT(AreEqual(1,FAngelscriptEngine::GetLocalPooledContextCountForTesting(SdkB)));
            auto* Reused=SdkB->RequestContext();ASSERT_THAT(IsTrue(Reused==ContextB&&Reused->GetEngine()==SdkB));
            ASSERT_THAT(AreEqual(int(asEXECUTION_UNINITIALIZED),int(Reused->GetState())));
            ASSERT_THAT(AreEqual(0,Reused->Prepare(FunctionView)));ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Reused->Execute()));ASSERT_THAT(AreEqual(asDWORD(73),Reused->GetReturnDWord()));
            SdkB->ReturnContext(Reused);RuntimeB.Fixture.StopCompiled();B=nullptr;
            ASSERT_THAT(AreEqual(Before,FAngelscriptEngine::GetLocalPooledContextCountForTesting(nullptr)));
        }
    };

TEST_CASE("AngelscriptBind.Bindings.ContextPoolLifetimeContracts.ReturnUsesReceivingEngineAndRetirementPreservesOtherOwnerPool", "[Bindings][ContextPoolLifetimeContracts]")
{
	FBindFixture_RuntimeContextPoolLifetimeContractTests_ContextPoolLifetimeContracts_0 FixtureInstance;
	FixtureInstance.ReturnUsesReceivingEngineAndRetirementPreservesOtherOwnerPool();
}

}
#endif
