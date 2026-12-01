#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace BlueprintEventWrapperCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
    struct FCurrentEventWrapperRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentEventWrapperRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("EventWrapperSeed"),TEXT("EventWrapperSeed.as"),TEXT("int EventWrapperSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    struct FAngelscriptCompileTraceSummary
    {
        bool bUsedPreprocessor=false;
        bool bCompileSucceeded=false;
        TArray<AngelscriptPreprocessorTestUtils::FCompileDiagnosticObservation> Diagnostics;
    };
    static bool CompileModuleWithSummary(FCurrentEventWrapperRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary)
    {
        Summary=FAngelscriptCompileTraceSummary();if(!Fixture)return false;
        auto& Test=Fixture->Runtime.Test;
        if(!Test.TestEqual(TEXT("Original event wrapper compile requests full publication"),Type,ECompileType::FullReload)
            ||!Test.TestTrue(TEXT("Original event wrapper compile uses preprocessing"),UsePreprocessor))return false;
        const FString Root=Fixture->Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture->Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/Filename);
        if(!Test.TestTrue(TEXT("Original event wrapper nested source stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original event wrapper nested directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original event wrapper source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());Owner->ResetDiagnostics();
        int32 Observed=0;
        const auto Hook=FAngelscriptPreprocessor::OnPostProcessCode.AddLambda([&](FAngelscriptPreprocessor& Processor)
        {
            const auto Actual=Processor.GetSummary();
            for(const auto& File:Actual.Files)
                if(FPaths::IsSamePath(File.AbsoluteFilename,Path)&&File.ModuleName==ModuleName.ToString()
                    &&File.ProcessedCodeCharacterCount>0&&Actual.Stage==EAngelscriptPreprocessorSummaryStage::PostProcessCode)
                {Summary.bUsedPreprocessor=true;++Observed;}
        });
        ON_SCOPE_EXIT{FAngelscriptPreprocessor::OnPostProcessCode.Remove(Hook);};
        const auto Result=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural);
        Summary.bCompileSucceeded=Result==EAngelscriptSourceReloadResult::Applied;
        for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)Summary.Diagnostics.Add({D.Message,D.bIsError});
        if(Summary.Diagnostics.IsEmpty()&&!Fixture->Runtime.CompiledOwner->GetDiagnostic().IsEmpty())Summary.Diagnostics.Add({Fixture->Runtime.CompiledOwner->GetDiagnostic(),!Summary.bCompileSucceeded});
        Test.TestEqual(TEXT("Actual preprocessing observes the complete original target exactly once"),Observed,1);
        Test.TestTrue(TEXT("Event wrapper compilation keeps the same Runtime SDK owner"),Owner==FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine()));
        return Summary.bCompileSucceeded;
    }

namespace CompilerBlueprintEventWrapperTest
{
	static const FName ModuleName(TEXT("Tests.Compiler.BlueprintEventWrapperExecutesImplementation"));
	static const FString RelativeScriptPath(TEXT("Tests/Compiler/BlueprintEventWrapperExecutesImplementation.as"));
	static const FString ClassName(TEXT("UCompilerBlueprintEventWrapperCarrier"));
	static const FString ComputeFunctionName(TEXT("Compute"));
	static const FString EntryFunctionName(TEXT("Entry"));

    FString WriteFixture(FCurrentEventWrapperRuntime& Fixture,const FString& RelativePath,const FString& Contents)
    {
        auto& Test=Fixture.Runtime.Test;
        const FString Root=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/RelativePath);
        if(!Test.TestTrue(TEXT("Original event wrapper path stays under Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original event wrapper directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original event wrapper source reaches disk"),FFileHelper::SaveStringToFile(Contents,*Path)))return FString();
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
}

namespace CompilerBlueprintEventMixedPushTest
{
	static const FName ModuleName(TEXT("Tests.Compiler.BlueprintEventWrapperUsesMixedPushPaths"));
	static const FString RelativeScriptPath(TEXT("Tests/Compiler/BlueprintEventWrapperUsesMixedPushPaths.as"));
	static const FString ClassName(TEXT("UCompilerBlueprintEventMixedPushCarrier"));
	static const FString EvaluateFunctionName(TEXT("EvaluateMixedPush"));
	static const FString EntryFunctionName(TEXT("Entry"));
}
TEST_CLASS_WITH_FLAGS(BlueprintEventCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
public:
    TEST_METHOD(SingleCallWrapperExecutesOriginalImplementation)
    {
        FCurrentEventWrapperRuntime Runtime(*TestRunner);auto* Owner=Runtime.Start();
        ASSERT_THAT(IsNotNull(Owner));FAngelscriptEngine& Engine=*Owner;FAngelscriptEngineScope Scope(Engine);
        const FString ScriptSource=TEXT(R"AS(
	UCLASS()
	class UCompilerBlueprintEventWrapperCarrier : UObject
	{
		UFUNCTION(BlueprintEvent)
		int Compute(int Value)
		{
			return Value + 21;
		}

		UFUNCTION()
		int Entry()
		{
			return Compute(21);
		}
	}
	)AS");
        const FString Path=CompilerBlueprintEventWrapperTest::WriteFixture(Runtime,CompilerBlueprintEventWrapperTest::RelativeScriptPath,ScriptSource);
        Engine.ResetDiagnostics();FAngelscriptPreprocessor Processor;Processor.AddFile(CompilerBlueprintEventWrapperTest::RelativeScriptPath,Path);
        ASSERT_THAT(IsTrue(Processor.Preprocess()));const auto Modules=Processor.GetModulesToCompile();ASSERT_THAT(AreEqual(1,Modules.Num()));
        const auto Class=Modules[0]->GetClass(CompilerBlueprintEventWrapperTest::ClassName);ASSERT_THAT(IsTrue(Class.IsValid()));
        const auto Event=Class->GetMethod(TEXT("Compute"));ASSERT_THAT(IsTrue(Event.IsValid()));
        ASSERT_THAT(IsTrue(Event->bBlueprintEvent));ASSERT_THAT(IsTrue(Event->bCanOverrideEvent));ASSERT_THAT(IsFalse(Event->bBlueprintCallable));
        ASSERT_THAT(AreEqual(FString(TEXT("Compute_Implementation")),Event->ScriptFunctionName));
        const FString& Code=Modules[0]->Code[0].Code;
        ASSERT_THAT(IsTrue(Code.Contains(TEXT("__AS_InvokeBlueprintEventReturn(this,"))));
        ASSERT_THAT(IsFalse(Code.Contains(TEXT("__Evt_Execute("))));ASSERT_THAT(IsFalse(Code.Contains(TEXT("__Evt_PushArgument"))));
        FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Runtime,ECompileType::FullReload,CompilerBlueprintEventWrapperTest::ModuleName,CompilerBlueprintEventWrapperTest::RelativeScriptPath,ScriptSource,true,Summary)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));ASSERT_THAT(IsTrue(Summary.bCompileSucceeded));ASSERT_THAT(AreEqual(0,Summary.Diagnostics.Num()));
        UClass* Generated=FindGeneratedClass(&Engine,*CompilerBlueprintEventWrapperTest::ClassName);ASSERT_THAT(IsNotNull(Generated));
        UFunction* EventFunction=FindGeneratedFunction(Generated,TEXT("Compute"));UFunction* Entry=FindGeneratedFunction(Generated,*CompilerBlueprintEventWrapperTest::EntryFunctionName);
        ASSERT_THAT(IsNotNull(EventFunction));ASSERT_THAT(IsNotNull(Entry));ASSERT_THAT(IsTrue(EventFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent)));
        ASSERT_THAT(IsFalse(EventFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable)));
        UObject* Object=NewObject<UObject>(GetTransientPackage(),Generated);ASSERT_THAT(IsNotNull(Object));
        int32 Result=0;ASSERT_THAT(IsTrue(ExecuteGeneratedIntEventOnGameThread(&Engine,Object,Entry,Result)));ASSERT_THAT(AreEqual(42,Result));
    }

    TEST_METHOD(SingleCallWrapperPreservesOriginalMixedArguments)
    {
        FCurrentEventWrapperRuntime Runtime(*TestRunner);auto* Owner=Runtime.Start();
        ASSERT_THAT(IsNotNull(Owner));FAngelscriptEngine& Engine=*Owner;FAngelscriptEngineScope Scope(Engine);
        const FString ScriptSource=TEXT(R"AS(
	UCLASS()
	class UCompilerBlueprintEventMixedPushCarrier : UObject
	{
		UFUNCTION(BlueprintEvent)
		int EvaluateMixedPush(const FString& Label, TSubclassOf<AActor> TypeValue)
		{
			return TypeValue == AActor::StaticClass() ? 42 : 0;
		}

		UFUNCTION()
		int Entry()
		{
			return EvaluateMixedPush("Alpha", AActor::StaticClass());
		}
	}
	)AS");
        const FString Path=CompilerBlueprintEventWrapperTest::WriteFixture(Runtime,CompilerBlueprintEventMixedPushTest::RelativeScriptPath,ScriptSource);
        Engine.ResetDiagnostics();FAngelscriptPreprocessor Processor;Processor.AddFile(CompilerBlueprintEventMixedPushTest::RelativeScriptPath,Path);
        ASSERT_THAT(IsTrue(Processor.Preprocess()));const auto Modules=Processor.GetModulesToCompile();ASSERT_THAT(AreEqual(1,Modules.Num()));
        const auto Class=Modules[0]->GetClass(CompilerBlueprintEventMixedPushTest::ClassName);ASSERT_THAT(IsTrue(Class.IsValid()));
        const auto Event=Class->GetMethod(TEXT("EvaluateMixedPush"));ASSERT_THAT(IsTrue(Event.IsValid()));
        ASSERT_THAT(IsTrue(Event->bBlueprintEvent));ASSERT_THAT(IsTrue(Event->bCanOverrideEvent));ASSERT_THAT(IsFalse(Event->bBlueprintCallable));
        ASSERT_THAT(AreEqual(FString(TEXT("EvaluateMixedPush_Implementation")),Event->ScriptFunctionName));
        const FString& Code=Modules[0]->Code[0].Code;
        ASSERT_THAT(IsTrue(Code.Contains(TEXT("__AS_InvokeBlueprintEventReturn(this,"))));
        ASSERT_THAT(IsFalse(Code.Contains(TEXT("__Evt_Execute("))));ASSERT_THAT(IsFalse(Code.Contains(TEXT("__Evt_PushArgument"))));
        FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Runtime,ECompileType::FullReload,CompilerBlueprintEventMixedPushTest::ModuleName,CompilerBlueprintEventMixedPushTest::RelativeScriptPath,ScriptSource,true,Summary)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));ASSERT_THAT(IsTrue(Summary.bCompileSucceeded));ASSERT_THAT(AreEqual(0,Summary.Diagnostics.Num()));
        UClass* Generated=FindGeneratedClass(&Engine,*CompilerBlueprintEventMixedPushTest::ClassName);ASSERT_THAT(IsNotNull(Generated));
        UFunction* EventFunction=FindGeneratedFunction(Generated,TEXT("EvaluateMixedPush"));UFunction* Entry=FindGeneratedFunction(Generated,*CompilerBlueprintEventMixedPushTest::EntryFunctionName);
        ASSERT_THAT(IsNotNull(EventFunction));ASSERT_THAT(IsNotNull(Entry));ASSERT_THAT(IsTrue(EventFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent)));
        ASSERT_THAT(IsFalse(EventFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable)));
        UObject* Object=NewObject<UObject>(GetTransientPackage(),Generated);ASSERT_THAT(IsNotNull(Object));
        int32 Result=0;ASSERT_THAT(IsTrue(ExecuteGeneratedIntEventOnGameThread(&Engine,Object,Entry,Result)));ASSERT_THAT(AreEqual(42,Result));
    }
};

}
#endif
