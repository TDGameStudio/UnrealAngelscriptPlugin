#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_type_context.h"
#include "CollisionQueryParams.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeCollisionDiagnosticContractTests_NativeCollisionDiagnosticContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }

public:
    void NativeConstructorTraitsAndCanonicalFactsRetainNoDiscard()
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeCtorFacts"),TEXT("int Run(){return 1;}"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        auto& SDK=*Module.GetModule().GetEngine();
        for(const ANSICHAR* Name:{"FCollisionQueryParams","FComponentQueryParams"})
        {
            auto* Info=SDK.GetTypeInfoByName(Name);ASSERT_THAT(IsNotNull(Info));if(!Info)return;int32 Found=0;
            for(asUINT Index=0;Index<Info->GetBehaviourCount();++Index)
            {
                asEBehaviours Kind=asBEHAVE_MAX;auto* Function=static_cast<asCScriptFunction*>(Info->GetBehaviourByIndex(Index,&Kind));
                if(Kind!=asBEHAVE_CONSTRUCT || !Function || Function->GetParamCount()!=3)continue;
                ++Found;TestRunner->AddInfo(FString::Printf(TEXT("NativeCtorFacts %s noDiscard=%d"),UTF8_TO_TCHAR(Name),Function->traits.GetTrait(asTRAIT_NODISCARD)?1:0));
                ASSERT_THAT(IsTrue(Function->traits.GetTrait(asTRAIT_NODISCARD)));
                AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Identity;ASSERT_THAT(IsTrue(Function->GetDefinitions()->GetIdentityContext()->GetIdentityRegistry().ResolveFunction(Function->GetStableKey(),Identity)==AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
                TestRunner->AddInfo(FString::Printf(TEXT("NativeCtorCanonicalFacts %s modifiers=%u"),UTF8_TO_TCHAR(Name),uint32(Identity.DefinitionModifiers)));
                ASSERT_THAT(IsTrue(Identity.Kind==AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor));
                ASSERT_THAT(IsTrue(Identity.Owner==Function->objectType->GetStableKey()));
                auto Definition=Identity;Definition.DefinitionModifiers=Definition.DefinitionModifiers|AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers::NoDiscard;
                ASSERT_THAT(IsTrue(Function->GetDefinitions()->GetIdentityContext()->GetIdentityRegistry().ValidateFunction(Function->GetStableKey(),Definition)==AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
                ASSERT_THAT(IsTrue(Function->GetDefinitions()->GetState()==asEDefinitionState::Frozen));
            }
            ASSERT_THAT(AreEqual(1,Found));
        }
    }
    void ScriptConstructorWarningsSurviveRuntimePublicationWithSourcePositions()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);FCompileObservation Observation;
        const bool Ready=Runtime.Compile(TEXT("WarningOrigin"),TEXT("WarningOrigin.as"),TEXT("// Unicode source: \u4e2d\u6587\nstruct Token{Token(int Value) no_discard{}}\nvoid F(){Token(1);}\nvoid G(){Token(2);}\n"),Observation);
        ASSERT_THAT(IsTrue(Ready));if(!Ready)return;auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());ASSERT_THAT(IsNotNull(Owner));
        int32 Count=0;TSet<int32> Rows;
        for(const auto& File:Owner->Diagnostics)
        {
            for(const auto& Diagnostic:File.Value.Diagnostics)
            {
                if(Diagnostic.bIsError || Diagnostic.bIsInfo || !Diagnostic.Message.Contains(TEXT("nodiscard")))continue;
                ++Count;Rows.Add(Diagnostic.Row);ASSERT_THAT(IsTrue(File.Key.EndsWith(TEXT("WarningOrigin.as"))));ASSERT_THAT(AreEqual(10,Diagnostic.Column));
                TestRunner->AddInfo(FString::Printf(TEXT("RuntimeWarningOrigin %s:%d:%d %s"),*File.Key,Diagnostic.Row,Diagnostic.Column,*Diagnostic.Message));
            }
        }
        ASSERT_THAT(AreEqual(2,Count));ASSERT_THAT(IsTrue(Rows.Contains(3)&&Rows.Contains(4)&&Rows.Num()==2));
    }
    void ConsumedScriptConstructionPublishesWithoutNoDiscardWarnings()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);FCompileObservation Observation;
        const bool Ready=Runtime.Compile(TEXT("WarningConsumed"),TEXT("WarningConsumed.as"),TEXT("struct Token{Token(int Value) no_discard{}} void F(){Token Used=Token(1);}"),Observation);
        ASSERT_THAT(IsTrue(Ready));if(!Ready)return;auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());ASSERT_THAT(IsNotNull(Owner));int32 Count=0;
        for(const auto& File:Owner->Diagnostics)for(const auto& Diagnostic:File.Value.Diagnostics)if(!Diagnostic.bIsError&&!Diagnostic.bIsInfo&&Diagnostic.Message.Contains(TEXT("nodiscard")))++Count;
        ASSERT_THAT(AreEqual(0,Count));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeCollisionDiagnosticContracts.NativeConstructorTraitsAndCanonicalFactsRetainNoDiscard", "[Bindings][NativeCollisionDiagnosticContracts]")
{
	FBindFixture_RuntimeNativeCollisionDiagnosticContractTests_NativeCollisionDiagnosticContracts_0 FixtureInstance;
	FixtureInstance.NativeConstructorTraitsAndCanonicalFactsRetainNoDiscard();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionDiagnosticContracts.ScriptConstructorWarningsSurviveRuntimePublicationWithSourcePositions", "[Bindings][NativeCollisionDiagnosticContracts]")
{
	FBindFixture_RuntimeNativeCollisionDiagnosticContractTests_NativeCollisionDiagnosticContracts_0 FixtureInstance;
	FixtureInstance.ScriptConstructorWarningsSurviveRuntimePublicationWithSourcePositions();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionDiagnosticContracts.ConsumedScriptConstructionPublishesWithoutNoDiscardWarnings", "[Bindings][NativeCollisionDiagnosticContracts]")
{
	FBindFixture_RuntimeNativeCollisionDiagnosticContractTests_NativeCollisionDiagnosticContracts_0 FixtureInstance;
	FixtureInstance.ConsumedScriptConstructionPublishesWithoutNoDiscardWarnings();
}

#endif
