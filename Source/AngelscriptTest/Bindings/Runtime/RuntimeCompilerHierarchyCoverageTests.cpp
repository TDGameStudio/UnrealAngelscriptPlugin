#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerHierarchyCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
    struct FCurrentCompilerHierarchyRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        TSet<FString> OriginalPaths;
        explicit FCurrentCompilerHierarchyRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("CompilerHierarchySeed"),TEXT("CompilerHierarchySeed.as"),TEXT("int CompilerHierarchySeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
        ECompileResult CompileModules(ECompileType Type,const TArray<TSharedRef<FAngelscriptModuleDesc>>& Inputs,TArray<TSharedRef<FAngelscriptModuleDesc>>& Out)
        {
            auto& Test=Runtime.Test;Out.Reset();
            if(!Test.TestEqual(TEXT("Original hierarchy compile requests full publication"),Type,ECompileType::FullReload))return ECompileResult::Error;
            auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
            if(!Test.TestNotNull(TEXT("Original hierarchy keeps explicit Runtime owner"),Owner))return ECompileResult::Error;
            TSet<FString> Observed;
            const FDelegateHandle Hook=FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
            {
                if(Event.Type!=EAngelscriptCompilationEventType::PreprocessPostProcessCode)return;
                const auto& Actual=Event.PreprocessorSummary;
                if(Actual.Stage!=EAngelscriptPreprocessorSummaryStage::PostProcessCode)return;
                for(const auto& File:Actual.Files)for(const FString& Path:OriginalPaths)
                    if(FPaths::IsSamePath(File.AbsoluteFilename,Path)&&File.ProcessedCodeCharacterCount>0)Observed.Add(Path);
            });
            ON_SCOPE_EXIT{FAngelscriptCompilationEvents::UnregisterListener(Hook);};
            const auto Result=Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural);
            if(Result!=EAngelscriptSourceReloadResult::Applied){Test.AddInfo(Runtime.CompiledOwner->GetDiagnostic());return ECompileResult::Error;}
            if(!Test.TestEqual(TEXT("Both complete original hierarchy sources really preprocess"),Observed.Num(),OriginalPaths.Num()))return ECompileResult::Error;
            for(const auto& Input:Inputs)
            {
                const auto Published=Owner->GetModuleByModuleName(Input->ModuleName);
                if(!Test.TestTrue(TEXT("Every requested hierarchy module is actually published"),Published.IsValid()&&Published->ScriptModule))return ECompileResult::Error;
                Out.Add(Published.ToSharedRef());
            }
            if(!Test.TestTrue(TEXT("Hierarchy compilation keeps original Runtime SDK owner"),Owner==FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine())))return ECompileResult::Error;
            return ECompileResult::FullyHandled;
        }
    };

namespace CompilerClassHierarchyTest
{
	static const FString BaseRelativeScriptPath(TEXT("Tests/Compiler/ClassHierarchy/Base.as"));
	static const FString ChildRelativeScriptPath(TEXT("Tests/Compiler/ClassHierarchy/Child.as"));
	static const FName BaseModuleName(TEXT("Tests.Compiler.ClassHierarchy.Base"));
	static const FName ChildModuleName(TEXT("Tests.Compiler.ClassHierarchy.Child"));
	static const FName BaseClassName(TEXT("UHierarchyBase"));
	static const FName ChildClassName(TEXT("UHierarchyChild"));
	static const FName DerivedFunctionName(TEXT("GetDerivedValue"));

    FString WriteFixture(FCurrentCompilerHierarchyRuntime& Fixture,const FString& RelativePath,const FString& Contents)
    {
        auto& Test=Fixture.Runtime.Test;const FString Root=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/RelativePath);
        if(!Test.TestTrue(TEXT("Original hierarchy source stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original hierarchy fixture directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original hierarchy source reaches disk"),FFileHelper::SaveStringToFile(Contents,*Path)))return FString();
        Fixture.OriginalPaths.Add(Path);return Path;
    }

	FAngelscriptModuleDesc* FindModuleByName(
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules,
		const FString& InModuleName)
	{
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
		{
			if (Module->ModuleName == InModuleName)
			{
				return &Module.Get();
			}
		}

		return nullptr;
	}

	TArray<FString> CollectDiagnosticMessages(
		FAngelscriptEngine& Engine,
		const TArray<FString>& AbsoluteFilenames,
		int32& OutErrorCount)
	{
		TArray<FString> Messages;
		OutErrorCount = 0;

		for (const FString& AbsoluteFilename : AbsoluteFilenames)
		{
			const FAngelscriptEngine::FDiagnostics* Diagnostics = Engine.Diagnostics.Find(AbsoluteFilename);
			if (Diagnostics == nullptr)
			{
				continue;
			}

			for (const FAngelscriptEngine::FDiagnostic& Diagnostic : Diagnostics->Diagnostics)
			{
				Messages.Add(Diagnostic.Message);
				if (Diagnostic.bIsError)
				{
					++OutErrorCount;
				}
			}
		}

		return Messages;
	}
}
TEST_CLASS_WITH_FLAGS(CompilerHierarchyCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ScriptSuperclassRoundTrip)
	{


        FCurrentCompilerHierarchyRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler hierarchy fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString BaseAbsoluteScriptPath = CompilerClassHierarchyTest::WriteFixture(
            Runtime,
			CompilerClassHierarchyTest::BaseRelativeScriptPath,
			TEXT(
				"UCLASS()\n"
				"class UHierarchyBase : UObject\n"
				"{\n"
				"    UFUNCTION()\n"
				"    int GetBaseValue()\n"
				"    {\n"
				"        return 7;\n"
				"    }\n"
				"}\n"));
		const FString ChildAbsoluteScriptPath = CompilerClassHierarchyTest::WriteFixture(
            Runtime,
			CompilerClassHierarchyTest::ChildRelativeScriptPath,
			TEXT(
				"UCLASS()\n"
				"class UHierarchyChild : UHierarchyBase\n"
				"{\n"
				"    UFUNCTION()\n"
				"    int GetDerivedValue()\n"
				"    {\n"
				"        return GetBaseValue();\n"
				"    }\n"
				"}\n"));

		ON_SCOPE_EXIT
		{
			IFileManager::Get().Delete(*BaseAbsoluteScriptPath, false, true);
			IFileManager::Get().Delete(*ChildAbsoluteScriptPath, false, true);
		};

		Engine.ResetDiagnostics();
		Engine.LastEmittedDiagnostics.Empty();

		TArray<TPair<FString, FString>> FilePairs;
		FilePairs.Emplace(CompilerClassHierarchyTest::BaseRelativeScriptPath, BaseAbsoluteScriptPath);
		FilePairs.Emplace(CompilerClassHierarchyTest::ChildRelativeScriptPath, ChildAbsoluteScriptPath);
		TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile;
		const bool bPreprocessSucceeded = AngelscriptPreprocessorTestUtils::PreprocessorTestHelpers::RunSinglePassOnFiles(
			&Engine,
			FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
			FilePairs,
			ModulesToCompile);

		int32 PreprocessErrorCount = 0;
		const FString PreprocessDiagnostics = FString::Join(
			CompilerClassHierarchyTest::CollectDiagnosticMessages(
				Engine,
				{BaseAbsoluteScriptPath, ChildAbsoluteScriptPath},
				PreprocessErrorCount),
			TEXT("\n"));

		ASSERT_THAT(IsTrue(
			bPreprocessSucceeded,
			TEXT("Script superclass round-trip should preprocess successfully")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessErrorCount,
			TEXT("Script superclass round-trip should keep preprocessing diagnostics empty")));
		ASSERT_THAT(IsTrue(
			PreprocessDiagnostics.IsEmpty(),
			TEXT("Script superclass round-trip should not accumulate preprocessing messages")));
		ASSERT_THAT(AreEqual(
			2,
			ModulesToCompile.Num(),
			TEXT("Script superclass round-trip should emit two module descriptors")));
		if (!bPreprocessSucceeded || ModulesToCompile.Num() != 2)
		{
			return;
		}

		FAngelscriptModuleDesc* BaseModuleDesc = CompilerClassHierarchyTest::FindModuleByName(
			ModulesToCompile,
			CompilerClassHierarchyTest::BaseModuleName.ToString());
		FAngelscriptModuleDesc* ChildModuleDesc = CompilerClassHierarchyTest::FindModuleByName(
			ModulesToCompile,
			CompilerClassHierarchyTest::ChildModuleName.ToString());
		if (!this->Assert.IsNotNull(BaseModuleDesc, TEXT("Script superclass round-trip should emit the base module descriptor"))
			|| !this->Assert.IsNotNull(ChildModuleDesc, TEXT("Script superclass round-trip should emit the child module descriptor")))
		{
			return;
		}

		TSharedPtr<FAngelscriptClassDesc> ChildClassDesc = ChildModuleDesc->GetClass(CompilerClassHierarchyTest::ChildClassName.ToString());
		if (!this->Assert.IsNotNull(ChildClassDesc.Get(), TEXT("Script superclass round-trip should preserve the child class descriptor after preprocessing")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			CompilerClassHierarchyTest::BaseClassName.ToString(),
			ChildClassDesc->SuperClass,
			TEXT("Script superclass round-trip should keep the child descriptor super class text stable")));

		Engine.ResetDiagnostics();

		TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
		const ECompileResult CompileResult = Runtime.CompileModules(
			ECompileType::FullReload,
			ModulesToCompile,
			CompiledModules);

		int32 CompileErrorCount = 0;
		const FString CompileDiagnostics = FString::Join(
			CompilerClassHierarchyTest::CollectDiagnosticMessages(
				Engine,
				{BaseAbsoluteScriptPath, ChildAbsoluteScriptPath},
				CompileErrorCount),
			TEXT("\n"));

		ASSERT_THAT(AreEqual(
			ECompileResult::FullyHandled,
			CompileResult,
			TEXT("Script superclass round-trip should compile as FullyHandled")));
		ASSERT_THAT(AreEqual(
			0,
			CompileErrorCount,
			TEXT("Script superclass round-trip should keep compile diagnostics empty")));
		ASSERT_THAT(IsTrue(
			CompileDiagnostics.IsEmpty(),
			TEXT("Script superclass round-trip should not accumulate compile messages")));
		ASSERT_THAT(AreEqual(
			2,
			CompiledModules.Num(),
			TEXT("Script superclass round-trip should materialize exactly two compiled modules")));
		if (CompileResult != ECompileResult::FullyHandled || CompiledModules.Num() != 2)
		{
			return;
		}

		UClass* GeneratedBaseClass = FindGeneratedClass(&Engine, CompilerClassHierarchyTest::BaseClassName);
		UClass* GeneratedChildClass = FindGeneratedClass(&Engine, CompilerClassHierarchyTest::ChildClassName);
		if (!this->Assert.IsNotNull(GeneratedBaseClass, TEXT("Script superclass round-trip should generate the base class"))
			|| !this->Assert.IsNotNull(GeneratedChildClass, TEXT("Script superclass round-trip should generate the child class")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			GeneratedChildClass->GetSuperClass() == GeneratedBaseClass,
			TEXT("Script superclass round-trip should keep the generated child super chain pointing at the generated base")));

		UFunction* DerivedFunction = FindGeneratedFunction(GeneratedChildClass, CompilerClassHierarchyTest::DerivedFunctionName);
		if (!this->Assert.IsNotNull(DerivedFunction, TEXT("Script superclass round-trip should expose GetDerivedValue on the generated child class")))
		{
			return;
		}

		UObject* RuntimeObject = GeneratedChildClass->GetDefaultObject();
		if (!this->Assert.IsNotNull(RuntimeObject, TEXT("Script superclass round-trip should materialize the child default object")))
		{
			return;
		}

		int32 Result = 0;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, RuntimeObject, DerivedFunction, Result);
		ASSERT_THAT(IsTrue(
			bExecuted,
			TEXT("Script superclass round-trip should execute the generated child method")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(
				7,
				Result,
				TEXT("Script superclass round-trip should let the child method call through to the scripted base implementation")));
		}

		}

	}
};
}
#endif
