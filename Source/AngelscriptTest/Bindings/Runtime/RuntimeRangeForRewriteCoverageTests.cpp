#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RangeForRewriteCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
    struct FCurrentRangeForRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentRangeForRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("RangeForSeed"),TEXT("RangeForSeed.as"),TEXT("int RangeForSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    struct FAngelscriptCompileTraceSummary
    {
        bool bUsedPreprocessor=false;
        bool bCompileSucceeded=false;
        TArray<AngelscriptPreprocessorTestUtils::FCompileDiagnosticObservation> Diagnostics;
    };
    static bool CompileModuleWithSummary(FCurrentRangeForRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors=false)
    {
        Summary=FAngelscriptCompileTraceSummary();if(!Fixture)return false;
        auto& Test=Fixture->Runtime.Test;
        if(!Test.TestEqual(TEXT("Original range for compile requests soft compatible publication"),Type,ECompileType::SoftReloadOnly)
            ||!Test.TestTrue(TEXT("Original range for compile uses preprocessing"),UsePreprocessor))return false;
        const FString Root=Fixture->Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture->Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/Filename);
        if(!Test.TestTrue(TEXT("Original range for nested source stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original range for nested directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original range for source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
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
        const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
        ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
        // The legacy SoftReloadOnly request also created its first module.
        // Current Runtime publishes a new disk file through its Editor
        // Structural transaction;existing-module edits keep Compatible mode.
        const auto Published=Owner->GetModuleByModuleName(ModuleName.ToString());
        const bool InitialPublication=!Published.IsValid()||!Published->ScriptModule;
        const auto Mode=InitialPublication?EAngelscriptSourceReloadMode::Structural:EAngelscriptSourceReloadMode::Compatible;
        Test.AddInfo(FString::Printf(TEXT("ActualRangeInitialPublication: %d"),InitialPublication?1:0));
        const auto Result=Fixture->Runtime.CompiledOwner->ReloadSources(Mode);
        Summary.bCompileSucceeded=Result==EAngelscriptSourceReloadResult::Applied;
        for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)Summary.Diagnostics.Add({D.Message,D.bIsError});
        if(Summary.Diagnostics.IsEmpty()&&!Fixture->Runtime.CompiledOwner->GetDiagnostic().IsEmpty())Summary.Diagnostics.Add({Fixture->Runtime.CompiledOwner->GetDiagnostic(),!Summary.bCompileSucceeded});
        Test.AddInfo(FString::Printf(TEXT("ActualRangeReloadResult: %d"),static_cast<int32>(Result)));
        for(const auto& Diagnostic:Summary.Diagnostics)Test.AddInfo(TEXT("ActualRangeCompileDiagnostic: ")+Diagnostic.Message);
        Test.TestEqual(TEXT("Actual preprocessing observes the complete original target exactly once"),Observed,1);
        Test.TestTrue(TEXT("Range for compilation keeps the same Runtime SDK owner"),Owner==FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine()));
        return Summary.bCompileSucceeded;
    }

    static bool ExecuteIntFunction(FCurrentRangeForRuntime* Fixture,const FString& Filename,FName ModuleName,const FString& Declaration,int32& Out)
    {
        return Fixture&&AngelscriptPreprocessorTestUtils::ExecuteIntFunction(&Fixture->Runtime,Filename,ModuleName,Declaration,Out);
    }

namespace CompilerControlFlowTest
{
	static const FName ModuleName(TEXT("Tests.Compiler.RangeBasedForRewriteSupportsBlockAndSingleLine"));
	static const FString RelativeScriptPath(TEXT("Tests/Compiler/RangeBasedForRewriteSupportsBlockAndSingleLine.as"));

    FString WriteFixture(FCurrentRangeForRuntime& Fixture,const FString& RelativePath,const FString& Contents)
    {
        auto& Test=Fixture.Runtime.Test;const FString Root=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/RelativePath);
        if(!Test.TestTrue(TEXT("Original range source path stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original range fixture directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original range source reaches disk"),FFileHelper::SaveStringToFile(Contents,*Path)))return FString();
        return Path;
    }

	TArray<FString> CollectDiagnosticMessages(
		const FAngelscriptEngine& Engine,
		const FString& AbsoluteFilename,
		int32& OutErrorCount)
	{
		OutErrorCount = 0;

		const FAngelscriptEngine::FDiagnostics* Diagnostics = Engine.Diagnostics.Find(AbsoluteFilename);
		if (Diagnostics == nullptr)
		{
			return {};
		}

		TArray<FString> Messages;
		for (const FAngelscriptEngine::FDiagnostic& Diagnostic : Diagnostics->Diagnostics)
		{
			Messages.Add(Diagnostic.Message);
			if (Diagnostic.bIsError)
			{
				++OutErrorCount;
			}
		}

		return Messages;
	}

	int32 CountOccurrences(const FString& Haystack, const FString& Needle)
	{
		if (Needle.IsEmpty())
		{
			return 0;
		}

		int32 Count = 0;
		int32 SearchFrom = 0;
		while (true)
		{
			const int32 FoundAt = Haystack.Find(Needle, ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchFrom);
			if (FoundAt == INDEX_NONE)
			{
				break;
			}

			++Count;
			SearchFrom = FoundAt + Needle.Len();
		}

		return Count;
	}
}
TEST_CLASS_WITH_FLAGS(RangeForRewriteCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(RangeBasedForRewriteSupportsBlockAndSingleLine)
	{


		const FString ScriptSource = TEXT(R"AS(
	int Entry()
	{
		TArray<int> Values;
		Values.Add(20);
		Values.Add(22);

		int BlockSum = 0;
		for (const int Value : Values)
		{
			BlockSum += Value;
		}

		int SingleLineSum = 0;
		for (const int Value : Values) SingleLineSum += Value;

		return BlockSum * 100 + SingleLineSum;
	}
	)AS");

        FCurrentRangeForRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Range for fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString AbsoluteScriptPath = CompilerControlFlowTest::WriteFixture(
            Runtime,
			CompilerControlFlowTest::RelativeScriptPath,
			ScriptSource);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().Delete(*AbsoluteScriptPath, false, true);
		};

		Engine.ResetDiagnostics();

		TArray<TPair<FString, FString>> FilePairs;
		FilePairs.Emplace(CompilerControlFlowTest::RelativeScriptPath, AbsoluteScriptPath);
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		const bool bPreprocessSucceeded = AngelscriptPreprocessorTestUtils::PreprocessorTestHelpers::RunSinglePassOnFiles(
			&Engine,
			FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
			FilePairs,
			Modules);

		int32 PreprocessErrorCount = 0;
		const TArray<FString> PreprocessMessages = CompilerControlFlowTest::CollectDiagnosticMessages(
			Engine,
			AbsoluteScriptPath,
			PreprocessErrorCount);
		FString ProcessedCode;
		if (Modules.Num() > 0 && Modules[0]->Code.Num() > 0)
		{
			ProcessedCode = Modules[0]->Code[0].Code;
			if (ProcessedCode.IsEmpty() && Modules[0]->Code[0].PrebuiltUtf8Source.IsValid())
			{
				const FUtf8String& Utf8 = Modules[0]->Code[0].PrebuiltUtf8Source->GetSourceText();
				ProcessedCode = FString(UTF8_TO_TCHAR(reinterpret_cast<const char*>(*Utf8)));
			}
		}

		ASSERT_THAT(IsTrue(
			bPreprocessSucceeded,
			TEXT("Range-based for rewrite test case should preprocess successfully")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessErrorCount,
			TEXT("Range-based for rewrite test case should not emit preprocessing errors")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessMessages.Num(),
			TEXT("Range-based for rewrite test case should keep preprocessing diagnostics empty")));
		ASSERT_THAT(AreEqual(
			1,
			Modules.Num(),
			TEXT("Range-based for rewrite test case should produce exactly one module descriptor")));
		ASSERT_THAT(AreEqual(
			CompilerControlFlowTest::ModuleName.ToString(),
			Modules[0]->ModuleName,
			TEXT("Range-based for rewrite test case should preserve the expected module name")));

		ASSERT_THAT(AreEqual(
			0,
			CompilerControlFlowTest::CountOccurrences(ProcessedCode, TEXT("_Iterator.CanProceed; )")),
			TEXT("Range-based for is handled natively by frontend Sema without preprocessor text rewrite")));
		ASSERT_THAT(AreEqual(
			0,
			CompilerControlFlowTest::CountOccurrences(ProcessedCode, TEXT("_Iterator.Proceed();")),
			TEXT("Range-based for is handled natively by frontend Sema without preprocessor text rewrite")));

		Engine.ResetDiagnostics();

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Runtime,
			ECompileType::SoftReloadOnly,
			CompilerControlFlowTest::ModuleName,
			CompilerControlFlowTest::RelativeScriptPath,
			ScriptSource,
			true,
			Summary,
			true);

		ASSERT_THAT(IsTrue(
			bCompiled,
			TEXT("Range-based for rewrite test case should compile through the normal preprocessor pipeline")));
		ASSERT_THAT(IsTrue(
			Summary.bUsedPreprocessor,
			TEXT("Range-based for rewrite test case should report that it used the preprocessor")));
		ASSERT_THAT(IsTrue(
			Summary.bCompileSucceeded,
			TEXT("Range-based for rewrite test case should mark compile succeeded in the summary")));
		ASSERT_THAT(AreEqual(
			0,
			Summary.Diagnostics.Num(),
			TEXT("Range-based for rewrite test case should keep compile diagnostics empty")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(
				&Runtime,
				CompilerControlFlowTest::RelativeScriptPath,
				CompilerControlFlowTest::ModuleName,
				TEXT("int Entry()"),
				EntryResult);
		ASSERT_THAT(IsTrue(
			bExecuted,
			TEXT("Range-based for rewrite test case should execute the compiled Entry function")));
		ASSERT_THAT(AreEqual(
			4242,
			EntryResult,
			TEXT("Range-based for rewrite test case should keep both block and single-line loop sums executable")));

		}

	}
};
}
#endif
