#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "AngelscriptSnippet.h"
#include "Editor.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(NativeSnippetContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        asIScriptModule* Seed=nullptr;FAngelscriptEngine* Owner=nullptr;
        explicit FProgram(FAutomationTestBase& Test):Fixture(Test)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(TEXT("ASNativeSnippetSeed"),TEXT("ASNativeSnippetSeed.as"),TEXT("int Seed(){return 37;}"),Observation))return;
            auto* SDK=Fixture.CompiledOwner->GetScriptEngine();Owner=FAngelscriptEngine::TryGetByScriptEngine(SDK);Seed=SDK->GetModule("ASNativeSnippetSeed");
            Test.TestNotNull(TEXT("Actual new Runtime snippet owner"),Owner);Test.TestNotNull(TEXT("Original owner seed module"),Seed);
        }
        FAngelscriptSnippetResult Execute(const FString& Source,bool Keep=false)
        {
            FAngelscriptSnippetRequest Request;Request.SourceText=Source;Request.SourceMode=EAngelscriptSnippetSourceMode::FullSource;Request.Label=TEXT("NativeSnippetContracts");Request.bKeepModuleForDebugging=Keep;
            FAngelscriptEngineScope Scope(*Owner);return FAngelscriptSnippetRunner::Execute(*Owner,Request);
        }
        bool SeedStillExecutes(FAutomationTestBase& Test)
        {AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test,*Seed,TEXT("int Seed()"));return Invoke.IsValid() && Test.TestEqual(TEXT("Temporary snippets leave original active module executable"),Invoke.CallAndReturn<int32>(INDEX_NONE),37);}
    };
    struct FSink
    {
        FString Name=TEXT("as.test.native.snippet.")+FGuid::NewGuid().ToString(EGuidFormats::Digits);IConsoleVariable* Variable=nullptr;
        explicit FSink(FAutomationTestBase& Test){Variable=IConsoleManager::Get().RegisterConsoleVariable(*Name,0,TEXT("Native snippet execution observer"));Test.TestNotNull(TEXT("Actual native snippet output sink"),Variable);}
        ~FSink(){if(Variable)IConsoleManager::Get().UnregisterConsoleObject(Variable);}
        FString Set(int32 Value)const{return FString::Printf(TEXT("FConsoleVariable Sink(\"%s\",0,\"native sink\");Sink.SetInt(%d);"),*Name,Value);}
    };
    static void VerifyDiscarded(FAutomationTestBase& Test,FProgram& Program,const FAngelscriptSnippetResult& Result)
    {
        Test.TestFalse(TEXT("Discarded snippet has no active module descriptor"),Program.Owner->GetModule(Result.ModuleName).IsValid());
        Test.TestNull(TEXT("Discarded snippet has no public SDK module shell"),Program.Owner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(*Result.ModuleName)));
    }
public:
    TEST_METHOD(StatementEntryExecutesRealNativeSideEffectAndDiscards)
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Owner));if(!Program.Owner)return;FSink Sink(*TestRunner);if(!Sink.Variable)return;
        FAngelscriptSnippetRequest Request;Request.SourceText=Sink.Set(71);Request.Label=TEXT("ActualNativeStatement");
        FAngelscriptSnippetResult Result;{FAngelscriptEngineScope Scope(*Program.Owner);Result=FAngelscriptSnippetRunner::Execute(*Program.Owner,Request);}
        ASSERT_THAT(IsTrue(Result.bSucceeded,*Result.ErrorMessage));ASSERT_THAT(AreEqual(71,Sink.Variable->GetInt()));
        ASSERT_THAT(IsTrue(Result.EntryPointDeclaration.StartsWith(TEXT("void __SnippetMain_"))));VerifyDiscarded(*TestRunner,Program,Result);ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
    }
    TEST_METHOD(FullSourceSelectsExactGlobalVoidEntryAmongOtherSignatures)
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Owner));if(!Program.Owner)return;FSink Sink(*TestRunner);if(!Sink.Variable)return;
        const FString Source=TEXT("namespace Other{void Main(){")+Sink.Set(99)+TEXT("}}\nvoid Main(int Value){")+Sink.Set(88)+TEXT("}\nvoid Main(){")+Sink.Set(73)+TEXT("}");
        const auto Result=Program.Execute(Source);ASSERT_THAT(IsTrue(Result.bSucceeded,*Result.ErrorMessage));ASSERT_THAT(AreEqual(73,Sink.Variable->GetInt()));
        ASSERT_THAT(AreEqual(FString(TEXT("void Main()")),Result.EntryPointDeclaration));VerifyDiscarded(*TestRunner,Program,Result);
    }
    TEST_METHOD(RejectsParameterReturnNamespaceAndObjectEntriesThenRetries)
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Owner));if(!Program.Owner)return;FSink Sink(*TestRunner);if(!Sink.Variable)return;
        const FString Sources[]={TEXT("void Main(int Value=1){")+Sink.Set(99)+TEXT("}"),TEXT("int Main(){")+Sink.Set(99)+TEXT("return 7;}"),TEXT("namespace Other{void Main(){")+Sink.Set(99)+TEXT("}}"),TEXT("class EntryObject{void Main(){")+Sink.Set(99)+TEXT("}}")};
        ASSERT_THAT(IsTrue(GEditor==nullptr || GEditor->PlayWorld==nullptr,TEXT("Snippet metadata rejection runs outside PIE")));
        for(const FString& Source:Sources)
        {
            const auto Result=Program.Execute(Source);ASSERT_THAT(IsFalse(Result.bSucceeded));ASSERT_THAT(AreEqual(EAngelscriptSnippetResultCode::EntryPointMissing,Result.ResultCode));
            ASSERT_THAT(AreEqual(0,Sink.Variable->GetInt()));VerifyDiscarded(*TestRunner,Program,Result);ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
            ASSERT_THAT(IsTrue(GEditor==nullptr || GEditor->PlayWorld==nullptr,TEXT("Rejected snippet does not create a PIE world")));
        }
        const auto Retry=Program.Execute(TEXT("void Main(){")+Sink.Set(79)+TEXT("}"));ASSERT_THAT(IsTrue(Retry.bSucceeded,*Retry.ErrorMessage));ASSERT_THAT(AreEqual(79,Sink.Variable->GetInt()));VerifyDiscarded(*TestRunner,Program,Retry);
    }
    TEST_METHOD(KeptModulesRemainDistinctAndExplicitDiscardPreservesOwner)
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Owner));if(!Program.Owner)return;FSink Sink(*TestRunner);if(!Sink.Variable)return;
        const auto First=Program.Execute(TEXT("void Main(){")+Sink.Set(31)+TEXT("}"),true);ASSERT_THAT(IsTrue(First.bSucceeded,*First.ErrorMessage));ASSERT_THAT(AreEqual(31,Sink.Variable->GetInt()));
        const auto Second=Program.Execute(TEXT("void Main(){")+Sink.Set(43)+TEXT("}"),true);ASSERT_THAT(IsTrue(Second.bSucceeded,*Second.ErrorMessage));ASSERT_THAT(AreEqual(43,Sink.Variable->GetInt()));
        ASSERT_THAT(AreNotEqual(First.ModuleName,Second.ModuleName));ASSERT_THAT(IsTrue(Program.Owner->GetModule(First.ModuleName).IsValid()));ASSERT_THAT(IsTrue(Program.Owner->GetModule(Second.ModuleName).IsValid()));
        {FAngelscriptEngineScope Scope(*Program.Owner);Program.Owner->DiscardModule(*First.ModuleName);}
        VerifyDiscarded(*TestRunner,Program,First);ASSERT_THAT(IsTrue(Program.Owner->GetModule(Second.ModuleName).IsValid()));ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
        {FAngelscriptEngineScope Scope(*Program.Owner);Program.Owner->DiscardModule(*Second.ModuleName);}
        VerifyDiscarded(*TestRunner,Program,Second);ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
    }
};
#endif
