#include "CQTest.h"
#include "RuntimeCompilerNamespaceExecutionUtils.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerNamespaceRoundtripCoveragePrivate
{
using namespace CompilerNamespaceExecutionUtils;
namespace CompilerNamespaceTest
{
	static const FName ModuleName(TEXT("Tests.Compiler.NamespacedAnnotatedClassStaticHelperRoundTrip"));
	static const FString RelativeScriptPath(TEXT("Tests/Compiler/NamespacedAnnotatedClassStaticHelperRoundTrip.as"));
	static const FString ClassName(TEXT("UNamespaceCarrier"));
	static const FString EntryDecl(TEXT("int Entry()"));
	static const FString MethodName(TEXT("GetValue"));

    FString WriteFixture(FCurrentCompilerSurfaceRuntime& Fixture,const FString& RelativePath,const FString& Contents)
    {return Fixture.Write(RelativePath,Contents);}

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

TEST_CLASS_WITH_FLAGS(CompilerNamespaceRoundtripCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(NamespacedAnnotatedClassStaticHelperRoundTrip)
	{
	using namespace CompilerNamespaceTest;


		const FString ScriptSource = TEXT(R"AS(
	namespace Gameplay
	{
		UCLASS()
		class UNamespaceCarrier : UObject
		{
			UFUNCTION()
			int GetValue()
			{
				return 42;
			}
		}
	}

	int Entry()
	{
		return Gameplay::UNamespaceCarrier::StaticClass() != nullptr ? 42 : 0;
	}
	)AS");

        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler namespace/execution fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString AbsoluteScriptPath = CompilerNamespaceTest::WriteFixture(
            Runtime,
			CompilerNamespaceTest::RelativeScriptPath,
			ScriptSource);
		ON_SCOPE_EXIT
		{

			IFileManager::Get().Delete(*AbsoluteScriptPath, false, true);
		};

		Engine.ResetDiagnostics();

		TArray<TPair<FString, FString>> FilePairs;
		FilePairs.Emplace(CompilerNamespaceTest::RelativeScriptPath, AbsoluteScriptPath);
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		TArray<TUniquePtr<asCBuilder>> Builders;
		const bool bPreprocessSucceeded = AngelscriptPreprocessorTestUtils::PreprocessorTestHelpers::RunSinglePassOnFiles(
			&Engine,
			FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
			FilePairs,
			Modules,
			nullptr,
			nullptr,
			&Builders);

		int32 PreprocessErrorCount = 0;
		const TArray<FString> PreprocessMessages = CompilerNamespaceTest::CollectDiagnosticMessages(
			Engine,
			AbsoluteScriptPath,
			PreprocessErrorCount);

		ASSERT_THAT(IsTrue(
			bPreprocessSucceeded,
			TEXT("Namespaced annotated class test case should preprocess successfully")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessErrorCount,
			TEXT("Namespaced annotated class test case should keep preprocessing errors at zero")));
		ASSERT_THAT(AreEqual(
			0,
			PreprocessMessages.Num(),
			TEXT("Namespaced annotated class test case should keep preprocessing diagnostics empty")));
		ASSERT_THAT(AreEqual(
			1,
			Modules.Num(),
			TEXT("Namespaced annotated class test case should emit exactly one module descriptor")));
		if (!bPreprocessSucceeded || Modules.Num() != 1)
		{
			return;
		}

		const TSharedRef<FAngelscriptModuleDesc> ModuleDesc = Modules[0];
		const TSharedPtr<FAngelscriptClassDesc> ClassDesc = ModuleDesc->GetClass(CompilerNamespaceTest::ClassName);
		if (!this->Assert.IsTrue(ClassDesc.IsValid(), TEXT("Namespaced annotated class test case should parse the annotated class descriptor")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			ClassDesc->Namespace.IsSet(),
			TEXT("Namespaced annotated class test case should record the class namespace during preprocessing")));
		if (ClassDesc->Namespace.IsSet())
		{
			ASSERT_THAT(AreEqual(
				FString(TEXT("Gameplay")),
				ClassDesc->Namespace.GetValue(),
				TEXT("Namespaced annotated class test case should preserve the Gameplay namespace")));
		}

		if (!this->Assert.IsTrue(ModuleDesc->Code.Num() == 1, TEXT("Namespaced annotated class test case should keep one processed code section")))
		{
			return;
		}

		if (!this->Assert.IsTrue(
			Builders.Num() == 1 && Builders[0].IsValid() && Builders[0]->GetSourceManager() != nullptr,
			TEXT("Namespaced annotated class test case should expose the single-pass builder source manager")))
		{
			return;
		}

		const asCSourceManager& SourceManager = *Builders[0]->GetSourceManager();
		FString SyntheticCode;
		for (asUINT FileIndex = 2; FileIndex <= SourceManager.GetFileCount(); ++FileIndex)
		{
			TConstArrayView<uint8> Bytes;
			if (SourceManager.TryGetBytes(asCSourceFileID(FileIndex), Bytes) && Bytes.Num() > 0)
			{
				const FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
				SyntheticCode.AppendChars(Converter.Get(), Converter.Length());
			}
		}

		ASSERT_THAT(IsTrue(
			SyntheticCode.Contains(TEXT("namespace Gameplay")),
			TEXT("Namespaced annotated class test case should keep the generated helper inside the Gameplay namespace")));
		ASSERT_THAT(IsTrue(
			SyntheticCode.Contains(TEXT("__StaticType_UNamespaceCarrier")),
			TEXT("Namespaced annotated class test case should emit the __StaticType global for the namespaced class")));
		ASSERT_THAT(IsTrue(
			SyntheticCode.Contains(TEXT("namespace UNamespaceCarrier { UClass StaticClass()")),
			TEXT("Namespaced annotated class test case should emit the nested StaticClass helper wrapper")));

		Engine.ResetDiagnostics();

		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Runtime,
			ECompileType::FullReload,
			CompilerNamespaceTest::ModuleName,
			CompilerNamespaceTest::RelativeScriptPath,
			ScriptSource,
			true,
			Summary);

		ASSERT_THAT(IsTrue(
			bCompiled,
			TEXT("Namespaced annotated class test case should compile through the normal preprocessor pipeline")));
		ASSERT_THAT(IsTrue(
			Summary.bUsedPreprocessor,
			TEXT("Namespaced annotated class test case should record preprocessor usage in the compile summary")));
		ASSERT_THAT(IsTrue(
			Summary.bCompileSucceeded,
			TEXT("Namespaced annotated class test case should mark compile succeeded in the summary")));
		ASSERT_THAT(AreEqual(
			ECompileResult::FullyHandled,
			Summary.CompileResult,
			TEXT("Namespaced annotated class test case should compile as fully handled")));
		ASSERT_THAT(AreEqual(
			0,
			Summary.Diagnostics.Num(),
			TEXT("Namespaced annotated class test case should keep compile diagnostics empty")));
		if (!bCompiled)
		{
			return;
		}

		UClass* GeneratedClass = FindGeneratedClass(&Engine, *CompilerNamespaceTest::ClassName);
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Namespaced annotated class test case should materialize the generated class")))
		{
			return;
		}

		ASSERT_THAT(IsNotNull(
			FindGeneratedFunction(GeneratedClass, *CompilerNamespaceTest::MethodName),
			TEXT("Namespaced annotated class test case should materialize the generated class method")));

		int32 Result = 0;
		const bool bExecuted = ExecuteIntFunction(
			&Runtime,
			CompilerNamespaceTest::ModuleName,
			CompilerNamespaceTest::EntryDecl,
			Result);
		ASSERT_THAT(IsTrue(
			bExecuted,
			TEXT("Namespaced annotated class test case should execute the entry point")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(
				42,
				Result,
				TEXT("Namespaced annotated class test case should resolve Gameplay::UNamespaceCarrier::StaticClass() at runtime")));
		}

		}

	}
};
}
#endif
