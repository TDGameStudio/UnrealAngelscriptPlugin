#include "CQTest.h"
#include "RuntimeCompilerNamespaceExecutionUtils.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerSyntaxRecoveryCoveragePrivate
{
using namespace CompilerNamespaceExecutionUtils;
namespace CompilerFailureTest
{
	static const FName EmptyModuleName(TEXT("CompilerEmptySourceFailure"));
	static const FString EmptyScriptFilename(TEXT("CompilerEmptySourceFailure.as"));
	static const FName RecoveryModuleName(TEXT("CompilerEmptySourceRecovery"));
	static const FString RecoveryScriptFilename(TEXT("CompilerEmptySourceRecovery.as"));
	static const TCHAR* EmptySourceDiagnostic(TEXT("Script file contains no code to compile."));
	static const FName SyntaxFailureModuleName(TEXT("CompilerSyntaxErrorFailure"));
	static const FString SyntaxFailureScriptFilename(TEXT("CompilerSyntaxErrorFailure.as"));
	static const FName SyntaxFailureClassName(TEXT("UBrokenCarrier"));
	static const FName SyntaxFailureFunctionName(TEXT("GetValue"));
	static const int32 SyntaxFailureLine = 8;
	static const TCHAR* SyntaxDiagnosticFragment(TEXT("Expected ';'"));
	static const TCHAR* SyntaxDiagnosticFallbackFragment(TEXT("Instead found '}'"));

	static bool HasErrorDiagnostic(const TArray<FAngelscriptCompileTraceDiagnosticSummary>& Diagnostics)
	{
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Diagnostics)
		{
			if (Diagnostic.bIsError && !Diagnostic.Message.IsEmpty())
			{
				return true;
			}
		}

		return false;
	}

	static const FAngelscriptCompileTraceDiagnosticSummary* FindFirstErrorDiagnostic(const TArray<FAngelscriptCompileTraceDiagnosticSummary>& Diagnostics)
	{
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Diagnostics)
		{
			if (Diagnostic.bIsError)
			{
				return &Diagnostic;
			}
		}

		return nullptr;
	}

	static bool IsHandledCompileResult(const ECompileResult CompileResult)
	{
		return CompileResult == ECompileResult::FullyHandled
			|| CompileResult == ECompileResult::PartiallyHandled;
	}
}
    static bool CompileRecoveryWithSummary(FCurrentCompilerSurfaceRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors=false)
    {
        Summary=FAngelscriptCompileTraceSummary();if(!Fixture)return false;auto& Test=Fixture->Runtime.Test;
        if(!Test.TestEqual(TEXT("Original syntax recovery requests body-compatible reload"),Type,ECompileType::SoftReloadOnly)
            ||!Test.TestTrue(TEXT("Original syntax recovery requests preprocessing"),UsePreprocessor))return false;
        const FString Path=Fixture->Write(Filename,Source);if(Path.IsEmpty())return false;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());
        const auto Prior=Owner->GetModuleByModuleName(ModuleName.ToString());
        if(!Test.TestTrue(TEXT("Syntax recovery edits an existing published module"),Prior.IsValid()&&Prior->ScriptModule))return false;
        Owner->ResetDiagnostics();int32 Observed=0;
        const FDelegateHandle Hook=FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
        {
            if(Event.Type!=EAngelscriptCompilationEventType::PreprocessPostProcessCode)return;
            const auto& Actual=Event.PreprocessorSummary;for(const auto& File:Actual.Files)
                if(FPaths::IsSamePath(File.AbsoluteFilename,Path)&&File.ModuleName==ModuleName.ToString()
                    &&File.ProcessedCodeCharacterCount>0&&Actual.Stage==EAngelscriptPreprocessorSummaryStage::PostProcessCode)
                {Summary.bUsedPreprocessor=true;++Observed;Summary.ModuleNames.AddUnique(File.ModuleName);}
        });
        ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
        const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
        ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
        const auto Reload=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Compatible);
        Summary.bCompileSucceeded=Reload==EAngelscriptSourceReloadResult::Applied;
        Summary.CompileResult=Summary.bCompileSucceeded?ECompileResult::FullyHandled:ECompileResult::Error;
        Summary.ModuleDescCount=Summary.ModuleNames.Num();
        const auto Published=Owner->GetModuleByModuleName(ModuleName.ToString());
        if(Summary.bCompileSucceeded&&Published.IsValid()&&Published->ScriptModule&&Published!=Prior)Summary.CompiledModuleCount=1;
        for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)Summary.Diagnostics.Add({Pair.Key,D.Row,D.Column,D.bIsError,D.bIsInfo,D.Message});
        if(Summary.Diagnostics.IsEmpty()&&!Fixture->Runtime.CompiledOwner->GetDiagnostic().IsEmpty())Summary.Diagnostics.Add({Path,0,0,!Summary.bCompileSucceeded,false,Fixture->Runtime.CompiledOwner->GetDiagnostic()});
        Test.TestEqual(TEXT("Original syntax-recovery file actually preprocesses once"),Observed,1);
        Test.TestTrue(TEXT("Syntax recovery retains its ready Runtime owner"),Fixture->Runtime.CompiledOwner->IsReady()
            &&Owner==FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine()));
        for(const auto& D:Summary.Diagnostics)Test.AddInfo(FString::Printf(TEXT("ActualSyntaxDiagnostic: row=%d;column=%d;error=%d;message=%s"),D.Row,D.Column,D.bIsError,*D.Message));
        Test.AddInfo(FString::Printf(TEXT("ActualSyntaxRecoveryReload: result=%d;applied=%d;diagnostics=%d"),static_cast<int32>(Reload),Summary.bCompileSucceeded,Summary.Diagnostics.Num()));
        return Summary.bCompileSucceeded;
    }
TEST_CLASS_WITH_FLAGS(CompilerSyntaxRecoveryCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(SyntaxErrorFailsWithoutResidualReflection)
	{
		using namespace CompilerFailureTest;

		const FString InitialScript = TEXT(R"AS(
	UCLASS()
	class UBrokenCarrier : UObject
	{
		UFUNCTION()
		int GetValue()
		{
			return 7;
		}
	}
	)AS");
		const FString BrokenScript = TEXT(R"AS(
	UCLASS()
	class UBrokenCarrier : UObject
	{
		UFUNCTION()
		int GetValue()
		{
			return 8
		}
	}
	)AS");
		const FString FixedScript = TEXT(R"AS(
	UCLASS()
	class UBrokenCarrier : UObject
	{
		UFUNCTION()
		int GetValue()
		{
			return 9;
		}
	}
	)AS");

        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler syntax-recovery fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);



		const bool bInitialCompiled = CompileAnnotatedModuleFromMemory(
			&Runtime,
			CompilerFailureTest::SyntaxFailureModuleName,
			CompilerFailureTest::SyntaxFailureScriptFilename,
			InitialScript);
		if (!this->Assert.IsTrue(bInitialCompiled, TEXT("Syntax-error recovery test should compile the initial annotated module")))
		{
			return;
		}

		UClass* InitialClass = FindGeneratedClass(&Engine, CompilerFailureTest::SyntaxFailureClassName);
		if (!this->Assert.IsNotNull(InitialClass, TEXT("Syntax-error recovery test should materialize the initial generated class")))
		{
			return;
		}

		UFunction* InitialFunction = FindGeneratedFunction(InitialClass, CompilerFailureTest::SyntaxFailureFunctionName);
		if (!this->Assert.IsNotNull(InitialFunction, TEXT("Syntax-error recovery test should find the initial generated function")))
		{
			return;
		}

		UObject* InitialObject = NewObject<UObject>(GetTransientPackage(), InitialClass);
		if (!this->Assert.IsNotNull(InitialObject, TEXT("Syntax-error recovery test should instantiate the initial generated class")))
		{
			return;
		}

		int32 InitialResult = 0;
		const bool bInitialExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, InitialObject, InitialFunction, InitialResult);
		ASSERT_THAT(IsTrue(
			bInitialExecuted,
			TEXT("Syntax-error recovery test should execute the initial generated function")));
		if (bInitialExecuted)
		{
			ASSERT_THAT(AreEqual(
				7,
				InitialResult,
				TEXT("Syntax-error recovery test should observe the initial runtime result before failure")));
		}

		FAngelscriptCompileTraceSummary BrokenSummary;
		const bool bBrokenCompiled = CompileRecoveryWithSummary(
			&Runtime,
			ECompileType::SoftReloadOnly,
			CompilerFailureTest::SyntaxFailureModuleName,
			CompilerFailureTest::SyntaxFailureScriptFilename,
			BrokenScript,
			true,
			BrokenSummary,
			true);
		ASSERT_THAT(IsFalse(
			bBrokenCompiled,
			TEXT("Syntax-error recovery test should fail the broken recompile")));
		ASSERT_THAT(IsTrue(
			BrokenSummary.bUsedPreprocessor,
			TEXT("Syntax-error recovery test should report that the broken recompile used the preprocessor-enabled pipeline")));
		ASSERT_THAT(AreEqual(
			ECompileResult::Error,
			BrokenSummary.CompileResult,
			TEXT("Syntax-error recovery test should surface a compile error result for the broken recompile")));

		const FAngelscriptCompileTraceDiagnosticSummary* BrokenDiagnostic =
			CompilerFailureTest::FindFirstErrorDiagnostic(BrokenSummary.Diagnostics);
		const bool bHasBrokenDiagnostic = this->Assert.IsNotNull(
			BrokenDiagnostic,
			TEXT("Syntax-error recovery test should capture an error diagnostic for the broken recompile"));
		if (bHasBrokenDiagnostic)
		{
			ASSERT_THAT(AreEqual(
				CompilerFailureTest::SyntaxFailureLine,
				BrokenDiagnostic->Row,
				TEXT("Syntax-error recovery test should point the diagnostic at the missing semicolon line")));
			ASSERT_THAT(IsTrue(
				!BrokenDiagnostic->Message.IsEmpty(),
				TEXT("Syntax-error recovery test should emit a non-empty diagnostic message for the broken recompile")));
			ASSERT_THAT(IsTrue(
				BrokenDiagnostic->Message.Contains(CompilerFailureTest::SyntaxDiagnosticFragment)
					|| BrokenDiagnostic->Message.Contains(CompilerFailureTest::SyntaxDiagnosticFallbackFragment),
				TEXT("Syntax-error recovery test should keep a syntax-oriented diagnostic message")));
		}

		UClass* ClassAfterFailure = FindGeneratedClass(&Engine, CompilerFailureTest::SyntaxFailureClassName);
		ASSERT_THAT(IsTrue(
			ClassAfterFailure == InitialClass,
			TEXT("Syntax-error recovery test should keep the previously generated class active after the broken recompile")));

		UFunction* FunctionAfterFailure = FindGeneratedFunction(ClassAfterFailure, CompilerFailureTest::SyntaxFailureFunctionName);
		ASSERT_THAT(IsTrue(
			FunctionAfterFailure == InitialFunction,
			TEXT("Syntax-error recovery test should keep the previously generated function active after the broken recompile")));

		if (ClassAfterFailure != nullptr && FunctionAfterFailure != nullptr)
		{
			UObject* ObjectAfterFailure = NewObject<UObject>(GetTransientPackage(), ClassAfterFailure);
			int32 ResultAfterFailure = 0;
			const bool bExecutedAfterFailure = ObjectAfterFailure != nullptr
				&& ExecuteGeneratedIntEventOnGameThread(&Engine, ObjectAfterFailure, FunctionAfterFailure, ResultAfterFailure);
			ASSERT_THAT(IsTrue(
				bExecutedAfterFailure,
				TEXT("Syntax-error recovery test should still execute the last good generated function after the broken recompile")));
			if (bExecutedAfterFailure)
			{
				ASSERT_THAT(AreEqual(
					7,
					ResultAfterFailure,
					TEXT("Syntax-error recovery test should keep the last good runtime result active after the broken recompile")));
			}
		}

		FAngelscriptCompileTraceSummary FixedSummary;
		const bool bFixedCompiled = CompileRecoveryWithSummary(
			&Runtime,
			ECompileType::SoftReloadOnly,
			CompilerFailureTest::SyntaxFailureModuleName,
			CompilerFailureTest::SyntaxFailureScriptFilename,
			FixedScript,
			true,
			FixedSummary);
		ASSERT_THAT(IsTrue(
			bFixedCompiled,
			TEXT("Syntax-error recovery test should successfully compile the fixed script after the broken recompile")));
		ASSERT_THAT(IsTrue(
			CompilerFailureTest::IsHandledCompileResult(FixedSummary.CompileResult),
			TEXT("Syntax-error recovery test should report a handled compile result for the fixed recompile")));
		ASSERT_THAT(AreEqual(
			1,
			FixedSummary.CompiledModuleCount,
			TEXT("Syntax-error recovery test should produce exactly one compiled module for the fixed recompile")));
		ASSERT_THAT(AreEqual(
			0,
			FixedSummary.Diagnostics.Num(),
			TEXT("Syntax-error recovery test should clear broken diagnostics once the script is fixed")));
		if (!bFixedCompiled)
		{
			return;
		}

		UClass* FixedClass = FindGeneratedClass(&Engine, CompilerFailureTest::SyntaxFailureClassName);
		if (!this->Assert.IsNotNull(FixedClass, TEXT("Syntax-error recovery test should keep a generated class available after the fixed recompile")))
		{
			return;
		}

		UFunction* FixedFunction = FindGeneratedFunction(FixedClass, CompilerFailureTest::SyntaxFailureFunctionName);
		if (!this->Assert.IsNotNull(FixedFunction, TEXT("Syntax-error recovery test should expose the fixed generated function")))
		{
			return;
		}

		UObject* FixedObject = NewObject<UObject>(GetTransientPackage(), FixedClass);
		if (!this->Assert.IsNotNull(FixedObject, TEXT("Syntax-error recovery test should instantiate the fixed generated class")))
		{
			return;
		}

		int32 FixedResult = 0;
		const bool bFixedExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, FixedObject, FixedFunction, FixedResult);
		ASSERT_THAT(IsTrue(
			bFixedExecuted,
			TEXT("Syntax-error recovery test should execute the fixed generated function after the broken recompile")));
		if (bFixedExecuted)
		{
			ASSERT_THAT(AreEqual(
				9,
				FixedResult,
				TEXT("Syntax-error recovery test should observe the updated runtime result after the fixed recompile")));
		}

		}
	}
};
}
#endif
