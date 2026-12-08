#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "AngelscriptCodeMode.h"
#include "HAL/IConsoleManager.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeNativeSnippetDiagnosticContractTests_NativeSnippetDiagnosticContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;FAngelscriptEngine* Owner=nullptr;asIScriptModule* Seed=nullptr;
        IConsoleVariable* CodeModeCVar=nullptr;int32 PrevCodeModeEnabled=0;
        FProgram(FAutomationTestBase& Test,const TCHAR* Name):Fixture(Test)
        {
            CodeModeCVar=IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
            if(CodeModeCVar!=nullptr){PrevCodeModeEnabled=CodeModeCVar->GetInt();CodeModeCVar->Set(1);}
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int Seed(){return 37;}"),Observation))return;
            auto* SDK=Fixture.CompiledOwner->GetScriptEngine();Owner=FAngelscriptEngine::TryGetByScriptEngine(SDK);Seed=SDK->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Actual diagnostic Runtime owner"),Owner);Test.TestNotNull(TEXT("Actual diagnostic seed module"),Seed);
        }
        ~FProgram()
        {
            if(CodeModeCVar!=nullptr){CodeModeCVar->Set(PrevCodeModeEnabled);}
        }
        FAngelscriptCodeModeResult Execute(const FString& Source,EAngelscriptCodeModeSourceMode Mode=EAngelscriptCodeModeSourceMode::Statements)
        {
            FAngelscriptCodeModeRequest Request;Request.SourceText=Source;Request.SourceMode=Mode;Request.Label=TEXT("NativeDiagnosticContracts");
            FAngelscriptEngineScope Scope(*Owner);return FAngelscriptCodeModeRunner::Execute(*Owner,Request);
        }
        bool SeedStillExecutes(FAutomationTestBase& Test)
        {AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test,*Seed,TEXT("int Seed()"));return Invoke.IsValid() && Test.TestEqual(TEXT("Diagnostic failure preserves original active module"),Invoke.CallAndReturn<int32>(INDEX_NONE),37);}
    };
    static void VerifyFailure(FAutomationTestBase& Test,FProgram& Program,const FAngelscriptCodeModeResult& Result)
    {
        Test.TestFalse(TEXT("Actual malformed source fails"),Result.bSucceeded);Test.TestEqual(TEXT("Actual compile failure result"),Result.ResultCode,EAngelscriptCodeModeResultCode::CompileFailed);
        if(!Test.TestTrue(TEXT("Empty virtual bucket no longer masks actual memory-source diagnostics"),Result.Diagnostics.Num()>0))return;
        bool Found=false;for(const auto& Diagnostic:Result.Diagnostics)
        {
            Test.TestEqual(TEXT("Actual diagnostic uses authored virtual source identity"),Diagnostic.Section,Result.VirtualPath);
            Test.TestTrue(TEXT("Returned diagnostic has a supplied positive line"),Diagnostic.Row>0);Test.TestTrue(TEXT("Returned diagnostic has a supplied positive column"),Diagnostic.Column>0);Test.TestTrue(TEXT("Returned diagnostic has a positive user row"),Diagnostic.UserRow>0);
            Found|=Diagnostic.bIsError && Diagnostic.Message.Contains(TEXT("missing-local-initializer")) && Diagnostic.Message.Contains(TEXT("expected local initializer"));
        }
        Test.TestTrue(TEXT("Real current frontend error survives diagnostic collection"),Found);
        Test.TestFalse(TEXT("Failed temporary module is not active"),Program.Owner->GetModule(Result.ModuleName).IsValid());
        Test.TestNull(TEXT("Snippet removes its virtual diagnostic bucket"),Program.Owner->Diagnostics.Find(Result.VirtualPath));
        Test.TestNull(TEXT("Snippet removes its memory-source fallback bucket after copying the result"),Program.Owner->Diagnostics.Find(FString()));
    }
public:
    void FailureDiagnosticsSurviveCleanupAndSuccessfulRetry()
    {
        TestRunner->AddExpectedError(TEXT("Hot reload failed due to script compile errors"),EAutomationExpectedErrorFlags::Contains,0);
        FProgram Program(*TestRunner,TEXT("ASNativeSnippetDiagnosticA"));ASSERT_THAT(IsNotNull(Program.Owner));if(!Program.Owner)return;
        const auto Failed=Program.Execute(TEXT("int Broken = ;"));VerifyFailure(*TestRunner,Program,Failed);if(Failed.Diagnostics.IsEmpty())return;
        const FString RetainedMessage=Failed.Diagnostics[0].Message,RetainedSection=Failed.Diagnostics[0].Section;
        const auto Success=Program.Execute(TEXT("int Value = 42;"));ASSERT_THAT(IsTrue(Success.bSucceeded,*Success.ErrorMessage));ASSERT_THAT(AreEqual(0,Success.Diagnostics.Num()));
        ASSERT_THAT(AreEqual(RetainedMessage,Failed.Diagnostics[0].Message));ASSERT_THAT(AreEqual(RetainedSection,Failed.Diagnostics[0].Section));ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
        const auto FullSource=Program.Execute(TEXT("void Main(){int Broken = ;}"),EAngelscriptCodeModeSourceMode::FullSource);VerifyFailure(*TestRunner,Program,FullSource);
        for(const auto& Diagnostic:FullSource.Diagnostics)ASSERT_THAT(AreEqual(Diagnostic.Row,Diagnostic.UserRow));
        ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
    }
    void TemporaryDiagnosticsPreserveUnrelatedSourceAndIndependentOwner()
    {
        TestRunner->AddExpectedError(TEXT("Hot reload failed due to script compile errors"),EAutomationExpectedErrorFlags::Contains,0);
        FProgram Alpha(*TestRunner,TEXT("ASNativeSnippetDiagnosticAlpha")),Beta(*TestRunner,TEXT("ASNativeSnippetDiagnosticBeta"));
        ASSERT_THAT(IsNotNull(Alpha.Owner));ASSERT_THAT(IsNotNull(Beta.Owner));if(!Alpha.Owner || !Beta.Owner)return;
        const FString Unrelated=TEXT("/Angelscript/Memory/Unrelated/Preserved.as");auto& Existing=Alpha.Owner->Diagnostics.FindOrAdd(Unrelated);Existing.Filename=Unrelated;
        Existing.Diagnostics.Add({TEXT("Native unrelated diagnostic sentinel"),17,9,true,false});
        const FString BetaBefore=Beta.Owner->FormatDiagnostics();const int32 BetaBuckets=Beta.Owner->Diagnostics.Num();
        const auto Failed=Alpha.Execute(TEXT("int Broken = ;"));VerifyFailure(*TestRunner,Alpha,Failed);
        auto* Preserved=Alpha.Owner->Diagnostics.Find(Unrelated);ASSERT_THAT(IsNotNull(Preserved));if(!Preserved)return;
        ASSERT_THAT(AreEqual(1,Preserved->Diagnostics.Num()));ASSERT_THAT(AreEqual(FString(TEXT("Native unrelated diagnostic sentinel")),Preserved->Diagnostics[0].Message));ASSERT_THAT(AreEqual(17,Preserved->Diagnostics[0].Row));ASSERT_THAT(AreEqual(9,Preserved->Diagnostics[0].Column));
        for(const auto& Diagnostic:Failed.Diagnostics)ASSERT_THAT(IsFalse(Diagnostic.Message.Contains(TEXT("Native unrelated diagnostic sentinel"))));
        ASSERT_THAT(AreEqual(BetaBefore,Beta.Owner->FormatDiagnostics()));ASSERT_THAT(AreEqual(BetaBuckets,Beta.Owner->Diagnostics.Num()));ASSERT_THAT(IsTrue(Alpha.SeedStillExecutes(*TestRunner)));ASSERT_THAT(IsTrue(Beta.SeedStillExecutes(*TestRunner)));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeSnippetDiagnosticContracts.FailureDiagnosticsSurviveCleanupAndSuccessfulRetry", "[Bindings][NativeSnippetDiagnosticContracts]")
{
	FBindFixture_RuntimeNativeSnippetDiagnosticContractTests_NativeSnippetDiagnosticContracts_0 FixtureInstance;
	FixtureInstance.FailureDiagnosticsSurviveCleanupAndSuccessfulRetry();
}
TEST_CASE("AngelscriptBind.Bindings.NativeSnippetDiagnosticContracts.TemporaryDiagnosticsPreserveUnrelatedSourceAndIndependentOwner", "[Bindings][NativeSnippetDiagnosticContracts]")
{
	FBindFixture_RuntimeNativeSnippetDiagnosticContractTests_NativeSnippetDiagnosticContracts_0 FixtureInstance;
	FixtureInstance.TemporaryDiagnosticsPreserveUnrelatedSourceAndIndependentOwner();
}

#endif
