#include "RuntimePreprocessorTestUtils.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptPreprocessorImportFile
{
using namespace AngelscriptPreprocessorTestUtils;

static asIScriptFunction* FindNoArgIntFunction(FAutomationTestBase& Test, asIScriptModule& Module, const char* Name)
{
	asIScriptFunction* Result = nullptr;
	for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
	{
		asIScriptFunction* Candidate = Module.GetFunctionByIndex(Index);
		if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), Name) != 0
			|| Candidate->GetParamCount() != 0
			|| Candidate->GetReturnTypeId() != asTYPEID_INT32
			|| Candidate->GetObjectType() != nullptr)
		{
			continue;
		}
		const char* Namespace = Candidate->GetNamespace();
		if (Namespace && *Namespace)
		{
			continue;
		}
		if (Result != nullptr)
		{
			Test.AddError(TEXT("Ambiguous script function lookup"));
			return nullptr;
		}
		Result = Candidate;
	}
	Test.TestNotNull(TEXT("Expected script function exists in compiled module"), Result);
	return Result;
}

static bool ExecuteNoArgIntFunction(FAutomationTestBase& Test, FAngelscriptEngine& Engine, asIScriptFunction& Function, int32& OutValue)
{
	asIScriptEngine* SDK = Engine.GetScriptEngine();
	if (!Test.TestNotNull(TEXT("Compiled engine owns live SDK"), SDK))
	{
		return false;
	}
	FAngelscriptEngineScope Scope(Engine);
	asIScriptContext* Context = SDK->CreateContext();
	if (!Test.TestNotNull(TEXT("Script execution context created"), Context))
	{
		return false;
	}
	ON_SCOPE_EXIT { Context->Release(); };
	if (!Test.TestTrue(TEXT("Script function prepares"), Context->Prepare(&Function) >= 0)
		|| !Test.TestEqual(TEXT("Script function executes"), Context->Execute(), int32(asEXECUTION_FINISHED)))
	{
		return false;
	}
	OutValue = int32(Context->GetReturnDWord());
	return true;
}

struct FMultiFileRuntimeProgram
{
	const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString Root = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/import-removal") / Id);
	FAngelscriptEngine Engine;

	~FMultiFileRuntimeProgram()
	{
		Engine.Stop();
		IFileManager::Get().DeleteDirectory(*Root, false, true);
	}

	bool Start(FAutomationTestBase& Test, const TArray<TPair<FString, FString>>& Files)
	{
		if (!Test.TestTrue(TEXT("Program root created"), IFileManager::Get().MakeDirectory(*Root, true)))
		{
			return false;
		}
		for (const auto& File : Files)
		{
			const FString FullPath = Root / File.Key;
			if (!Test.TestTrue(TEXT("Program subdirectory created"), IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullPath), true))
				|| !Test.TestTrue(TEXT("Program source written"), FFileHelper::SaveStringToFile(File.Value, *FullPath)))
			{
				return false;
			}
		}
		FAngelscriptEngineStartupRequest Request{true, true};
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/ASImportRemoval_") + Id;
		Request.bEnableModuleCache = false;
		Engine.Start(Request);
		return Engine.IsReady();
	}
};

struct FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void ImportStatementPassedThroughByPreprocessor()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Fixture(*TestRunner);
		if (!Fixture.EnsurePreprocessOwner()) return;

		FFixtureFile SharedFile(TEXT("Tests/Preprocessor/ImportRemoval/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 11;
}
)"));

		FFixtureFile ImportingFile(TEXT("Tests/Preprocessor/ImportRemoval/UsesImport.as"), TEXT(R"(
import Tests.Preprocessor.ImportRemoval.Shared;
int UseShared()
{
    return SharedValue();
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(SharedFile));
		Files.Emplace(MoveTemp(ImportingFile));

		const FResult Result = RunPreprocess(Fixture, Files);
		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 2);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* ImportingModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.ImportRemoval.UsesImport"));
		if (ImportingModule != nullptr)
		{
			ASSERT_THAT(AreEqual(
				0,
				ImportingModule->ImportedModules.Num(),
				TEXT("Preprocessor must not extract manual import statements")));
			AssertModuleCodeContains(
				*TestRunner, Result, *ImportingModule,
				TEXT("import Tests.Preprocessor.ImportRemoval.Shared;"));
		}
	}

	void ImportModuleSyntaxFailsCompilation()
	{
		FMultiFileRuntimeProgram Program;
		const bool bReady = Program.Start(*TestRunner, {
			{TEXT("Provider.as"), TEXT("int SharedValue() { return 11; }\n")},
			{TEXT("Consumer.as"), TEXT("import Provider;\nint Entry() { return SharedValue(); }\n")},
		});

		ASSERT_THAT(IsFalse(bReady, TEXT("Module-level 'import Provider;' must fail compilation")));
		ASSERT_THAT(AreEqual(0, Program.Engine.GetPublishedModuleCount(), TEXT("Failed import compilation publishes no modules")));
		ASSERT_THAT(IsTrue(
			Program.Engine.GetDiagnostic().Contains(TEXT("import-syntax-removed"))
			|| Program.Engine.GetDiagnostic().Contains(TEXT("import")),
			*FString::Printf(TEXT("Expected import removal diagnostic, got: %s"), *Program.Engine.GetDiagnostic())));
	}

	void ImportFunctionFromSyntaxFailsCompilation()
	{
		FMultiFileRuntimeProgram Program;
		const bool bReady = Program.Start(*TestRunner, {
			{TEXT("Provider.as"), TEXT("void Foo() {}\n")},
			{TEXT("Consumer.as"), TEXT("import void Foo() from \"Provider\";\nint Entry() { return 1; }\n")},
		});

		ASSERT_THAT(IsFalse(bReady, TEXT("Legacy 'import void Foo() from \"Bar\";' must fail compilation")));
		ASSERT_THAT(AreEqual(0, Program.Engine.GetPublishedModuleCount(), TEXT("Failed import compilation publishes no modules")));
		ASSERT_THAT(IsTrue(
			Program.Engine.GetDiagnostic().Contains(TEXT("import-syntax-removed"))
			|| Program.Engine.GetDiagnostic().Contains(TEXT("import")),
			*FString::Printf(TEXT("Expected import removal diagnostic, got: %s"), *Program.Engine.GetDiagnostic())));
	}

	void ImportIdentifierIsAllowed()
	{
		FMultiFileRuntimeProgram Program;
		const bool bReady = Program.Start(*TestRunner, {
			{TEXT("ImportIdentifier.as"), TEXT(R"(
USTRUCT()
struct FImportIdentifierPayload
{
    UPROPERTY()
    int import = 7;
}

UCLASS()
class UImportIdentifierCarrier : UObject
{
    UPROPERTY()
    int import = 13;

    UFUNCTION()
    int Compute(int import)
    {
        return import + this.import;
    }
}

int Helper(int import)
{
    int localSum = import;
    FImportIdentifierPayload Payload;
    return localSum + Payload.import;
}

int Entry()
{
    int import = 5;
    return Helper(import) + import;
}
)")},
		});

		ASSERT_THAT(IsTrue(bReady, *FString::Printf(TEXT("'import' as ordinary identifier should compile cleanly: %s"), *Program.Engine.GetDiagnostic())));
		if (!bReady)
		{
			return;
		}

		asIScriptEngine* SDK = Program.Engine.GetScriptEngine();
		asIScriptModule* Module = SDK ? SDK->GetModule("ImportIdentifier") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("ImportIdentifier module should exist")));
		if (Module != nullptr)
		{
			asIScriptFunction* EntryFn = FindNoArgIntFunction(*TestRunner, *Module, "Entry");
			if (EntryFn != nullptr)
			{
				int32 Result = 0;
				if (ExecuteNoArgIntFunction(*TestRunner, Program.Engine, *EntryFn, Result))
				{
					ASSERT_THAT(AreEqual(17, Result, TEXT("Entry() using 'import' as identifier should return 5 + 7 + 5 = 17")));
				}
			}
		}

		UClass* CarrierClass = Program.Engine.FindScriptClass(TEXT("UImportIdentifierCarrier"));
		ASSERT_THAT(IsNotNull(CarrierClass, TEXT("UImportIdentifierCarrier should be reflected")));
		if (CarrierClass != nullptr)
		{
			FIntProperty* ImportProp = FindFProperty<FIntProperty>(CarrierClass, TEXT("import"));
			ASSERT_THAT(IsNotNull(ImportProp, TEXT("UPROPERTY named 'import' should be reflected")));
			if (ImportProp != nullptr)
			{
				ASSERT_THAT(AreEqual(13, ImportProp->GetPropertyValue_InContainer(CarrierClass->GetDefaultObject()), TEXT("UPROPERTY 'import' CDO default should be 13")));
			}
		}
	}

	void ImportInsideDeadConditionalBranchIsStripped()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Fixture(*TestRunner);
		if (!Fixture.EnsurePreprocessOwner()) return;

		TArray<FFixtureFile> Files;
		Files.Emplace(TEXT("Tests/Preprocessor/ImportConditional/Consumer.as"), TEXT(R"(
#ifdef DEAD_IMPORT_BRANCH
import NonExistent.Module;
#endif
int Entry()
{
#ifdef DEAD_IMPORT_BRANCH
    return 1;
#else
    return 99;
#endif
}
)"));

		const FResult Result = RunPreprocess(Fixture, Files, {{TEXT("DEAD_IMPORT_BRANCH"), false}});
		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 0);

		const FAngelscriptModuleDesc* Consumer = Result.FindModule(
			TEXT("Tests.Preprocessor.ImportConditional.Consumer"));
		if (Consumer != nullptr)
		{
			ASSERT_THAT(AreEqual(0, Consumer->ImportedModules.Num(), TEXT("Dead branch should not record imports")));
			AssertModuleCodeContains(*TestRunner, Result, *Consumer, TEXT("return 99;"));
			AssertModuleCodeNotContains(*TestRunner, Result, *Consumer, TEXT("import NonExistent.Module;"));
		}
	}

	void AutomaticCrossModuleChainCompilesAndExecutes()
	{
		FMultiFileRuntimeProgram Program;
		const bool bReady = Program.Start(*TestRunner, {
			{TEXT("Wide/Root.as"), TEXT("int RootValue() { return 1; }\n")},
			{TEXT("Wide/A.as"), TEXT("int ValueA() { return RootValue() + 10; }\n")},
			{TEXT("Wide/B.as"), TEXT("int ValueB() { return RootValue() + 20; }\n")},
			{TEXT("Wide/C.as"), TEXT("int ValueC() { return RootValue() + 30; }\n")},
			{TEXT("Wide/Consumer.as"), TEXT("int Entry() { return ValueA() + ValueB() + ValueC(); }\n")},
		});

		ASSERT_THAT(IsTrue(bReady, *FString::Printf(TEXT("Wide automatic cross-module graph should compile: %s"), *Program.Engine.GetDiagnostic())));
		if (!bReady)
		{
			return;
		}
		ASSERT_THAT(AreEqual(5, Program.Engine.GetPublishedModuleCount(), TEXT("All 5 modules should publish")));

		asIScriptEngine* SDK = Program.Engine.GetScriptEngine();
		asIScriptModule* ConsumerModule = SDK ? SDK->GetModule("Wide.Consumer") : nullptr;
		ASSERT_THAT(IsNotNull(ConsumerModule, TEXT("Wide.Consumer module should exist")));
		if (ConsumerModule != nullptr)
		{
			asIScriptFunction* EntryFn = FindNoArgIntFunction(*TestRunner, *ConsumerModule, "Entry");
			if (EntryFn != nullptr)
			{
				int32 Result = 0;
				if (ExecuteNoArgIntFunction(*TestRunner, Program.Engine, *EntryFn, Result))
				{
					ASSERT_THAT(AreEqual(63, Result, TEXT("Entry() should return (1+10)+(1+20)+(1+30) = 63")));
				}
			}
		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.ImportStatementPassedThroughByPreprocessor", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.ImportStatementPassedThroughByPreprocessor();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.ImportModuleSyntaxFailsCompilation", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.ImportModuleSyntaxFailsCompilation();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.ImportFunctionFromSyntaxFailsCompilation", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.ImportFunctionFromSyntaxFailsCompilation();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.ImportIdentifierIsAllowed", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.ImportIdentifierIsAllowed();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.ImportInsideDeadConditionalBranchIsStripped", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.ImportInsideDeadConditionalBranchIsStripped();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.AutomaticCrossModuleChainCompilesAndExecutes", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.AutomaticCrossModuleChainCompilesAndExecutes();
}

}
#endif
