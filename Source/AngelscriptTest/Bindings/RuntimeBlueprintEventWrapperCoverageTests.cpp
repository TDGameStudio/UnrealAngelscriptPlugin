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
TEST_CLASS_WITH_FLAGS(BlueprintEventWrapperCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
#if 0 // Whole old generated-code contract cases;see Data/BlueprintEventWrapperCodegenContractHold-20261124.json
	TEST_METHOD(BlueprintEventWrapperExecutesImplementation)
	{


		const FString ScriptSource = TEXT(R"AS(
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

        FCurrentEventWrapperRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Event wrapper fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString AbsoluteScriptPath = CompilerBlueprintEventWrapperTest::WriteFixture(
            Runtime,
			CompilerBlueprintEventWrapperTest::RelativeScriptPath,
			ScriptSource);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().Delete(*AbsoluteScriptPath, false, true);
		};

		Engine.ResetDiagnostics();

		FAngelscriptPreprocessor Preprocessor;
		Preprocessor.AddFile(CompilerBlueprintEventWrapperTest::RelativeScriptPath, AbsoluteScriptPath);

		const bool bPreprocessSucceeded = Preprocessor.Preprocess();
		const TArray<TSharedRef<FAngelscriptModuleDesc>> Modules = Preprocessor.GetModulesToCompile();

		int32 PreprocessErrorCount = 0;
		const TArray<FString> PreprocessMessages = CompilerBlueprintEventWrapperTest::CollectDiagnosticMessages(
			Engine,
			AbsoluteScriptPath,
			PreprocessErrorCount);

		ASSERT_THAT(IsTrue(
			bPreprocessSucceeded,
			TEXT("BlueprintEvent wrapper test case should preprocess successfully")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessErrorCount,
			TEXT("BlueprintEvent wrapper test case should keep preprocessing errors at zero")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessMessages.Num(),
			TEXT("BlueprintEvent wrapper test case should keep preprocessing diagnostics empty")));
		ASSERT_THAT(AreEqual(
			1,
			Modules.Num(),
			TEXT("BlueprintEvent wrapper test case should emit exactly one module descriptor")));
		if (!bPreprocessSucceeded || Modules.Num() != 1)
		{
			return;
		}

		const TSharedRef<FAngelscriptModuleDesc> ModuleDesc = Modules[0];
		const TSharedPtr<FAngelscriptClassDesc> ClassDesc = ModuleDesc->GetClass(CompilerBlueprintEventWrapperTest::ClassName);
		if (!this->Assert.IsTrue(ClassDesc.IsValid(), TEXT("BlueprintEvent wrapper test case should parse the annotated class descriptor")))
		{
			return;
		}

		const TSharedPtr<FAngelscriptFunctionDesc> ComputeDesc = ClassDesc->GetMethod(CompilerBlueprintEventWrapperTest::ComputeFunctionName);
		const TSharedPtr<FAngelscriptFunctionDesc> EntryDesc = ClassDesc->GetMethod(CompilerBlueprintEventWrapperTest::EntryFunctionName);
		if (!this->Assert.IsTrue(ComputeDesc.IsValid(), TEXT("BlueprintEvent wrapper test case should parse the BlueprintEvent function descriptor"))
			|| !this->Assert.IsTrue(EntryDesc.IsValid(), TEXT("BlueprintEvent wrapper test case should parse the entry function descriptor")))
		{
			return;
		}

		const FString& ProcessedCode = ModuleDesc->Code[0].Code;
		ASSERT_THAT(IsTrue(
			ComputeDesc->bBlueprintEvent,
			TEXT("BlueprintEvent wrapper test case should mark Compute as a BlueprintEvent during preprocessing")));
		ASSERT_THAT(IsTrue(
			ComputeDesc->bCanOverrideEvent,
			TEXT("BlueprintEvent wrapper test case should leave Compute overridable during preprocessing")));
		ASSERT_THAT(IsFalse(
			ComputeDesc->bBlueprintCallable,
			TEXT("BlueprintEvent wrapper test case should not make a plain BlueprintEvent callable from blueprint by default")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("Compute_Implementation")),
			ComputeDesc->ScriptFunctionName,
			TEXT("BlueprintEvent wrapper test case should rename the backing script implementation")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("__Evt_Execute(this, __STATIC_NAME(")),
			TEXT("BlueprintEvent wrapper test case should inject an __Evt_Execute wrapper call into the processed code")));

		Engine.ResetDiagnostics();

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Runtime,
			ECompileType::FullReload,
			CompilerBlueprintEventWrapperTest::ModuleName,
			CompilerBlueprintEventWrapperTest::RelativeScriptPath,
			ScriptSource,
			true,
			Summary);

		ASSERT_THAT(IsTrue(
			bCompiled,
			TEXT("BlueprintEvent wrapper test case should compile through the normal preprocessor pipeline")));
		ASSERT_THAT(IsTrue(
			Summary.bUsedPreprocessor,
			TEXT("BlueprintEvent wrapper test case should record preprocessor usage in the compile summary")));
		ASSERT_THAT(IsTrue(
			Summary.bCompileSucceeded,
			TEXT("BlueprintEvent wrapper test case should mark compile succeeded in the summary")));
		ASSERT_THAT(AreEqual(
			0,
			Summary.Diagnostics.Num(),
			TEXT("BlueprintEvent wrapper test case should keep compile diagnostics empty")));
		if (!bCompiled)
		{
			return;
		}

		UClass* GeneratedClass = FindGeneratedClass(&Engine, *CompilerBlueprintEventWrapperTest::ClassName);
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("BlueprintEvent wrapper test case should materialize the generated class")))
		{
			return;
		}

		UFunction* ComputeFunction = FindGeneratedFunction(GeneratedClass, *CompilerBlueprintEventWrapperTest::ComputeFunctionName);
		UFunction* EntryFunction = FindGeneratedFunction(GeneratedClass, *CompilerBlueprintEventWrapperTest::EntryFunctionName);
		if (!this->Assert.IsNotNull(ComputeFunction, TEXT("BlueprintEvent wrapper test case should materialize the generated event wrapper function"))
			|| !this->Assert.IsNotNull(EntryFunction, TEXT("BlueprintEvent wrapper test case should materialize the generated entry function")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			ComputeFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("BlueprintEvent wrapper test case should surface Compute as a BlueprintEvent UFunction")));
		ASSERT_THAT(IsFalse(
			ComputeFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintEvent wrapper test case should keep Compute non-blueprint-callable without an explicit BlueprintCallable specifier")));

		UObject* RuntimeObject = NewObject<UObject>(GetTransientPackage(), GeneratedClass, TEXT("CompilerBlueprintEventWrapperCarrier"));
		if (!this->Assert.IsNotNull(RuntimeObject, TEXT("BlueprintEvent wrapper test case should instantiate the generated class")))
		{
			return;
		}

		int32 Result = 0;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, RuntimeObject, EntryFunction, Result);
		ASSERT_THAT(IsTrue(
			bExecuted,
			TEXT("BlueprintEvent wrapper test case should execute the generated entry function")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(
				42,
				Result,
				TEXT("BlueprintEvent wrapper test case should route through the wrapper and return the _Implementation result")));
		}

		}

	}

	TEST_METHOD(BlueprintEventWrapperUsesMixedPushPaths)
	{


		const FString ScriptSource = TEXT(R"AS(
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

        FCurrentEventWrapperRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Event wrapper fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString AbsoluteScriptPath = CompilerBlueprintEventWrapperTest::WriteFixture(
            Runtime,
			CompilerBlueprintEventMixedPushTest::RelativeScriptPath,
			ScriptSource);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().Delete(*AbsoluteScriptPath, false, true);
		};

		Engine.ResetDiagnostics();

		FAngelscriptPreprocessor Preprocessor;
		Preprocessor.AddFile(CompilerBlueprintEventMixedPushTest::RelativeScriptPath, AbsoluteScriptPath);

		const bool bPreprocessSucceeded = Preprocessor.Preprocess();
		const TArray<TSharedRef<FAngelscriptModuleDesc>> Modules = Preprocessor.GetModulesToCompile();

		int32 PreprocessErrorCount = 0;
		const TArray<FString> PreprocessMessages = CompilerBlueprintEventWrapperTest::CollectDiagnosticMessages(
			Engine,
			AbsoluteScriptPath,
			PreprocessErrorCount);

		ASSERT_THAT(IsTrue(
			bPreprocessSucceeded,
			TEXT("Mixed-push BlueprintEvent wrapper test case should preprocess successfully")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessErrorCount,
			TEXT("Mixed-push BlueprintEvent wrapper test case should keep preprocessing errors at zero")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessMessages.Num(),
			TEXT("Mixed-push BlueprintEvent wrapper test case should keep preprocessing diagnostics empty")));
		ASSERT_THAT(AreEqual(
			1,
			Modules.Num(),
			TEXT("Mixed-push BlueprintEvent wrapper test case should emit exactly one module descriptor")));
		if (!bPreprocessSucceeded || Modules.Num() != 1)
		{
			return;
		}

		const TSharedRef<FAngelscriptModuleDesc> ModuleDesc = Modules[0];
		const TSharedPtr<FAngelscriptClassDesc> ClassDesc = ModuleDesc->GetClass(CompilerBlueprintEventMixedPushTest::ClassName);
		if (!this->Assert.IsTrue(ClassDesc.IsValid(), TEXT("Mixed-push BlueprintEvent wrapper test case should parse the annotated class descriptor")))
		{
			return;
		}

		const TSharedPtr<FAngelscriptFunctionDesc> EventDesc = ClassDesc->GetMethod(CompilerBlueprintEventMixedPushTest::EvaluateFunctionName);
		const TSharedPtr<FAngelscriptFunctionDesc> EntryDesc = ClassDesc->GetMethod(CompilerBlueprintEventMixedPushTest::EntryFunctionName);
		if (!this->Assert.IsTrue(EventDesc.IsValid(), TEXT("Mixed-push BlueprintEvent wrapper test case should parse the BlueprintEvent function descriptor"))
			|| !this->Assert.IsTrue(EntryDesc.IsValid(), TEXT("Mixed-push BlueprintEvent wrapper test case should parse the entry function descriptor")))
		{
			return;
		}

		const FString& ProcessedCode = ModuleDesc->Code[0].Code;
		ASSERT_THAT(IsTrue(
			EventDesc->bBlueprintEvent,
			TEXT("Mixed-push BlueprintEvent wrapper test case should mark EvaluateMixedPush as a BlueprintEvent during preprocessing")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("EvaluateMixedPush_Implementation")),
			EventDesc->ScriptFunctionName,
			TEXT("Mixed-push BlueprintEvent wrapper test case should rename the backing script implementation")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("__Evt_PushArgumentRef__FString(Label);")),
			TEXT("Mixed-push BlueprintEvent wrapper test case should use specialized ref push code for const FString arguments")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("__Evt_PushArgument(TypeValue);")),
			TEXT("Mixed-push BlueprintEvent wrapper test case should use generic push code for TSubclassOf arguments")));

		Engine.ResetDiagnostics();

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Runtime,
			ECompileType::FullReload,
			CompilerBlueprintEventMixedPushTest::ModuleName,
			CompilerBlueprintEventMixedPushTest::RelativeScriptPath,
			ScriptSource,
			true,
			Summary);

		ASSERT_THAT(IsTrue(
			bCompiled,
			TEXT("Mixed-push BlueprintEvent wrapper test case should compile through the normal preprocessor pipeline")));
		ASSERT_THAT(IsTrue(
			Summary.bUsedPreprocessor,
			TEXT("Mixed-push BlueprintEvent wrapper test case should record preprocessor usage in the compile summary")));
		ASSERT_THAT(IsTrue(
			Summary.bCompileSucceeded,
			TEXT("Mixed-push BlueprintEvent wrapper test case should mark compile succeeded in the summary")));
		ASSERT_THAT(AreEqual(
			0,
			Summary.Diagnostics.Num(),
			TEXT("Mixed-push BlueprintEvent wrapper test case should keep compile diagnostics empty")));
		if (!bCompiled)
		{
			return;
		}

		UClass* GeneratedClass = FindGeneratedClass(&Engine, *CompilerBlueprintEventMixedPushTest::ClassName);
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Mixed-push BlueprintEvent wrapper test case should materialize the generated class")))
		{
			return;
		}

		UFunction* EventFunction = FindGeneratedFunction(GeneratedClass, *CompilerBlueprintEventMixedPushTest::EvaluateFunctionName);
		UFunction* EntryFunction = FindGeneratedFunction(GeneratedClass, *CompilerBlueprintEventMixedPushTest::EntryFunctionName);
		if (!this->Assert.IsNotNull(EventFunction, TEXT("Mixed-push BlueprintEvent wrapper test case should materialize the generated event wrapper function"))
			|| !this->Assert.IsNotNull(EntryFunction, TEXT("Mixed-push BlueprintEvent wrapper test case should materialize the generated entry function")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			EventFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("Mixed-push BlueprintEvent wrapper test case should surface EvaluateMixedPush as a BlueprintEvent UFunction")));

		UObject* RuntimeObject = NewObject<UObject>(GetTransientPackage(), GeneratedClass, TEXT("CompilerBlueprintEventMixedPushCarrier"));
		if (!this->Assert.IsNotNull(RuntimeObject, TEXT("Mixed-push BlueprintEvent wrapper test case should instantiate the generated class")))
		{
			return;
		}

		int32 Result = 0;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, RuntimeObject, EntryFunction, Result);
		ASSERT_THAT(IsTrue(
			bExecuted,
			TEXT("Mixed-push BlueprintEvent wrapper test case should execute the generated entry function")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(
				42,
				Result,
				TEXT("Mixed-push BlueprintEvent wrapper test case should route through the wrapper and preserve mixed push arguments")));
		}

		}

	}
#endif

};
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
