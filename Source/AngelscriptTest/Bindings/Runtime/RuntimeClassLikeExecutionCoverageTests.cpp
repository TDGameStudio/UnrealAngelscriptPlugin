#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ClassLikeExecutionCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
namespace CompilerClassLikeExecutionTest
{
	static const FName ModuleName(TEXT("Tests.Compiler.ClassLikeMethodExecutionRoundTrip"));
	static const FString ScriptFilename(TEXT("Tests/Compiler/ClassLikeMethodExecutionRoundTrip.as"));
	static const FName GeneratedClassName(TEXT("UCompilerClassLikeExecutionCarrier"));
	static const FName VerifyFunctionName(TEXT("VerifyRoundTrip"));
}
    struct FCurrentClassLikeRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentClassLikeRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ClassLikeExecutionSeed"),TEXT("ClassLikeExecutionSeed.as"),TEXT("int ClassLikeExecutionSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    struct FAngelscriptCompileTraceSummary
    {
        bool bUsedPreprocessor=false;
        bool bCompileSucceeded=false;
        TArray<AngelscriptPreprocessorTestUtils::FCompileDiagnosticObservation> Diagnostics;
    };
    static bool CompileModuleWithSummary(FCurrentClassLikeRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary)
    {
        Summary=FAngelscriptCompileTraceSummary();if(!Fixture)return false;
        auto& Test=Fixture->Runtime.Test;
        if(!Test.TestEqual(TEXT("Original class-like compile requests full publication"),Type,ECompileType::FullReload)
            ||!Test.TestTrue(TEXT("Original class-like compile uses preprocessing"),UsePreprocessor))return false;
        const FString Root=Fixture->Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture->Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/Filename);
        if(!Test.TestTrue(TEXT("Original class-like nested source stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original class-like nested directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original class-like source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());Owner->ResetDiagnostics();
        int32 Observed=0;
        const FDelegateHandle Hook=FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
        {
            if(Event.Type!=EAngelscriptCompilationEventType::PreprocessPostProcessCode)return;
            const auto& Actual=Event.PreprocessorSummary;
            for(const auto& File:Actual.Files)
                if(FPaths::IsSamePath(File.AbsoluteFilename,Path)&&File.ModuleName==ModuleName.ToString()
                    &&File.ProcessedCodeCharacterCount>0&&Actual.Stage==EAngelscriptPreprocessorSummaryStage::PostProcessCode)
                {Summary.bUsedPreprocessor=true;++Observed;}
        });
        ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
        const auto Result=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural);
        Summary.bCompileSucceeded=Result==EAngelscriptSourceReloadResult::Applied;
        for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)Summary.Diagnostics.Add({D.Message,D.bIsError});
        if(Summary.Diagnostics.IsEmpty()&&!Fixture->Runtime.CompiledOwner->GetDiagnostic().IsEmpty())Summary.Diagnostics.Add({Fixture->Runtime.CompiledOwner->GetDiagnostic(),!Summary.bCompileSucceeded});
        Test.TestEqual(TEXT("Actual preprocessing observes the complete original target exactly once"),Observed,1);
        Test.TestTrue(TEXT("Class-like compilation keeps the same Runtime SDK owner"),Owner==FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine()));
        return Summary.bCompileSucceeded;
    }
TEST_CLASS_WITH_FLAGS(ClassLikeExecutionCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ClassLikeMethodExecutionRoundTrip)
	{


		const FString ScriptSource = TEXT(R"AS(
	UCLASS()
	class UCompilerClassLikeExecutionCarrier : UObject
	{
		UFUNCTION()
		UClass EchoPlainClass(UClass Value)
		{
			return Value;
		}

		UFUNCTION()
		TSubclassOf<AActor> EchoActorClass(TSubclassOf<AActor> Value)
		{
			return Value;
		}

		UFUNCTION()
		TSoftClassPtr<AActor> EchoSoftActorClass(TSoftClassPtr<AActor> Value)
		{
			return Value;
		}

		UFUNCTION()
		int VerifyRoundTrip()
		{
			if (!(EchoPlainClass(AActor::StaticClass()) == AActor::StaticClass()))
				return 10;

			if (!(EchoActorClass(ACameraActor::StaticClass()) == ACameraActor::StaticClass()))
				return 20;

			TSoftClassPtr<AActor> SoftActorClass = TSoftClassPtr<AActor>(AActor::StaticClass());
			if (!(EchoSoftActorClass(SoftActorClass).Get() == AActor::StaticClass()))
				return 30;

			return 1;
		}
	}
	)AS");

        FCurrentClassLikeRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Class-like execution fixture owns current Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);



		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Runtime,
			ECompileType::FullReload,
			CompilerClassLikeExecutionTest::ModuleName,
			CompilerClassLikeExecutionTest::ScriptFilename,
			ScriptSource,
			true,
			Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Class-like method execution round-trip should compile successfully")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Class-like method execution round-trip should run through the preprocessor path")));
		ASSERT_THAT(IsTrue(Summary.bCompileSucceeded, TEXT("Class-like method execution round-trip should mark compile succeeded in the summary")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Class-like method execution round-trip should not emit diagnostics")));
		if (!bCompiled)
		{
			return;
		}

		UClass* GeneratedClass = FindGeneratedClass(&Engine, CompilerClassLikeExecutionTest::GeneratedClassName);
		ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("Class-like method execution round-trip should generate the annotated carrier class")));

		UFunction* EchoPlainClass = FindGeneratedFunction(GeneratedClass, TEXT("EchoPlainClass"));
		UFunction* EchoActorClass = FindGeneratedFunction(GeneratedClass, TEXT("EchoActorClass"));
		UFunction* EchoSoftActorClass = FindGeneratedFunction(GeneratedClass, TEXT("EchoSoftActorClass"));
		UFunction* VerifyRoundTrip = FindGeneratedFunction(GeneratedClass, CompilerClassLikeExecutionTest::VerifyFunctionName);
		ASSERT_THAT(IsNotNull(EchoPlainClass, TEXT("Class-like method execution round-trip should expose EchoPlainClass")));
		ASSERT_THAT(IsNotNull(EchoActorClass, TEXT("Class-like method execution round-trip should expose EchoActorClass")));
		ASSERT_THAT(IsNotNull(EchoSoftActorClass, TEXT("Class-like method execution round-trip should expose EchoSoftActorClass")));
		ASSERT_THAT(IsNotNull(VerifyRoundTrip, TEXT("Class-like method execution round-trip should expose VerifyRoundTrip")));

		UObject* RuntimeObject = NewObject<UObject>(GetTransientPackage(), GeneratedClass, TEXT("CompilerClassLikeExecutionCarrier"));
		ASSERT_THAT(IsNotNull(RuntimeObject, TEXT("Class-like method execution round-trip should instantiate the generated class")));

		int32 Result = 0;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, RuntimeObject, VerifyRoundTrip, Result);
		ASSERT_THAT(IsTrue(
			bExecuted,
			TEXT("Class-like method execution round-trip should execute the generated verification method")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(
				1,
				Result,
				TEXT("Class-like method execution round-trip should preserve plain class, subclass and soft-class marshalling")));
		}

		}

	}
};
}
#endif
