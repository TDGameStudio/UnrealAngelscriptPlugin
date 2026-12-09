#include "RuntimePreprocessorTestUtils.h"
#include "Tests/EnsureScope.h"
#include "Misc/AssertionMacros.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptBasicPreprocessorFile
{
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimePreprocessorBasicTests_PreprocessorBasic_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void BasicParse()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		FFixtureFile File(TEXT("Tests/Preprocessor/BasicModule.as"), TEXT(R"(
int ReturnSeven()
{
    return 7;
}
)"));

		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("BasicParse"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.BasicModule"));
		if (Module != nullptr)
		{
			ASSERT_THAT(AreEqual(1, Module->Code.Num(), TEXT("Basic parse should emit a single code section")));
			ASSERT_THAT(IsTrue(Module->Code[0].Code.Contains(TEXT("ReturnSeven")), TEXT("Processed code should contain the function body")));
		}

		}
	}

	void MacroDetection()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		FFixtureFile File(TEXT("Tests/Preprocessor/MacroActor.as"), TEXT(R"(
class AMacroActor : AActor
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UStaticMesh Mesh;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
    }
}
)"));

		auto Session = RunPreprocessSession(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Session.Result, TEXT("Tests.Preprocessor.MacroActor"));
		if (Module == nullptr) return;
		const TSharedPtr<FAngelscriptClassDesc> ActorClass = Module->GetClass(TEXT("AMacroActor"));
		ASSERT_THAT(IsTrue(ActorClass.IsValid(), TEXT("Should project AMacroActor class descriptor")));
		if (!ActorClass.IsValid()) return;

		const bool bHasPropertyMacro = ActorClass->GetProperty(TEXT("Mesh")).IsValid();
		const bool bHasFunctionMacro = ActorClass->GetMethod(TEXT("BeginPlay")).IsValid();

		ASSERT_THAT(IsTrue(bHasPropertyMacro, TEXT("Should record UPROPERTY descriptor for Mesh")));
		ASSERT_THAT(IsTrue(bHasFunctionMacro, TEXT("Should record UFUNCTION descriptor for BeginPlay")));

		}
	}

	void ImportParsing()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		FFixtureFile SharedFile(TEXT("Tests/Preprocessor/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 11;
}
)"));

		FFixtureFile ImportingFile(TEXT("Tests/Preprocessor/UsesImport.as"), TEXT(R"(
import Tests.Preprocessor.Shared;
int UseShared()
{
    return SharedValue();
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(SharedFile));
		Files.Emplace(MoveTemp(ImportingFile));

		auto Result = RunPreprocess(Engine, Files);

		// On-demand inspection of preprocessor output. Silent by default
		// (LogPreprocessorDump=NoLogging). Enable via:
		//   -LogCmds="LogPreprocessorDump Verbose"
		LogProcessedCode(Result, TEXT("ImportParsing"));

		AssertPreprocessFailed(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 2);
		AssertErrorCount(*TestRunner, Result, 1);
		AssertDiagnosticContains(*TestRunner, Result, TEXT("import"));

		const FAngelscriptModuleDesc* ImportingModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.UsesImport"));
		if (ImportingModule != nullptr)
		{
			ASSERT_THAT(AreEqual(0, ImportingModule->ImportedModules.Num(),
				TEXT("Single-pass AST lowering no longer extracts manual import declarations")));
			AssertModuleCodeContains(*TestRunner, Result, *ImportingModule,
				TEXT("import Tests.Preprocessor.Shared;"));
		}

		}
	}

	void LongSourceRemainsDeterministic()
	{
		using namespace PreprocessorTestHelpers;

		static constexpr int32 FunctionCount = 320;
		static constexpr int32 BaseReturnValue = 17;
		static constexpr int32 MinimumCodeLength = 30000;
		static constexpr int32 ExpectedEntryResult = 336;
		static const FName ModuleName(TEXT("Tests.Preprocessor.Stress.LongSourceRemainsDeterministic"));

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		// Build a long script with chained functions
		FString Source;
		Source.Reserve(FunctionCount * 160);
		Source += TEXT("// Long-source preprocessor stress fixture\n\n");

		for (int32 I = 0; I < FunctionCount; ++I)
		{
			Source += FString::Printf(
				TEXT("// Padding_%03d_abcdefghijklmnopqrstuvwxyz0123456789\n"), I);
			Source += FString::Printf(TEXT("int Value_%03d()\n{\n"), I);
			if (I == 0)
			{
				Source += FString::Printf(TEXT("    return %d;\n"), BaseReturnValue);
			}
			else
			{
				Source += FString::Printf(TEXT("    return Value_%03d() + 1;\n"), I - 1);
			}
			Source += TEXT("}\n\n");
		}
		Source += TEXT("int Entry()\n{\n");
		Source += FString::Printf(TEXT("    return Value_%03d();\n"), FunctionCount - 1);
		Source += TEXT("}\n");

		ASSERT_THAT(IsTrue(Source.Len() > MinimumCodeLength, TEXT("Stress fixture should exceed minimum length")));

		const FString RelativePath = TEXT("Tests/Preprocessor/Stress/LongSourceRemainsDeterministic.as");
		FFixtureFile File(RelativePath, Source);

		// First preprocess
		auto Result1 = RunPreprocess(Engine, File);
		LogProcessedCode(Result1, TEXT("LongSource_Pass1"));
		AssertPreprocessSucceeded(*TestRunner, Result1);
		AssertModuleCount(*TestRunner, Result1, 1);

		const FAngelscriptModuleDesc* Module1 = Result1.FindModule(ModuleName.ToString());
		if (!this->Assert.IsNotNull(Module1, TEXT("First preprocess should produce the module")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(!Module1->Code[0].Code.IsEmpty(), TEXT("Code should be non-empty")));
		ASSERT_THAT(IsTrue(Module1->Code[0].Code.Len() > MinimumCodeLength, TEXT("Code should exceed minimum length")));

		const int64 FirstCodeHash = Module1->CodeHash;
		const FString FirstCode = Module1->Code[0].Code;

		// Second preprocess — should be deterministic
		auto Result2 = RunPreprocess(Engine, File);
		LogProcessedCode(Result2, TEXT("LongSource_Pass2"));
		AssertPreprocessSucceeded(*TestRunner, Result2);

		const FAngelscriptModuleDesc* Module2 = Result2.FindModule(ModuleName.ToString());
		ASSERT_THAT(IsNotNull(Module2, TEXT("Second preprocess should produce the module")));
		ASSERT_THAT(AreEqual(FirstCodeHash, Module2->CodeHash, TEXT("Repeated preprocess should keep same code hash")));
		ASSERT_THAT(AreEqual(FirstCode, Module2->Code[0].Code, TEXT("Repeated preprocess should keep same code")));

		// Compile and execute
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativePath, Source, true, Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Long source should compile successfully")));
		ASSERT_THAT(AreEqual(1, Summary.CompiledModuleCount, TEXT("Should compile exactly one module")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Should emit no diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativePath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Entry should execute")));
		ASSERT_THAT(AreEqual(ExpectedEntryResult, EntryResult, TEXT("Entry should return expected chained value")));

		}
	}

	void PreprocessIsSingleUse()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Fixture(*TestRunner);
        if (!Fixture.EnsurePreprocessOwner()) return;
        FAngelscriptEngine& Engine = *Fixture.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		Engine.ResetDiagnostics();

		FFixtureFile FirstFile(TEXT("Tests/Preprocessor/ApiContract/First.as"), TEXT(R"(
int Entry()
{
    return 7;
}
)"));

		FFixtureFile SecondFile(TEXT("Tests/Preprocessor/ApiContract/Second.as"), TEXT(R"(
int Entry()
{
    return 11;
}
)"));

		// First: normal single-pass lowering with one file
		const FAngelscriptPreprocessorContext Context = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
		const FSession FirstSession = RunPreprocessSession(Engine, FirstFile, Context);
		ASSERT_THAT(IsTrue(FirstSession.Result.bSuccess, TEXT("First single-pass lowering should succeed")));
		ASSERT_THAT(AreEqual(1, FirstSession.Result.Modules.Num(), TEXT("First lowering should emit one module")));

		const FString FirstModuleName = TEXT("Tests.Preprocessor.ApiContract.First");
		const FString SecondModuleName = TEXT("Tests.Preprocessor.ApiContract.Second");
		const FAngelscriptModuleDesc* FirstModule = FirstSession.Result.FindModule(FirstModuleName);
		if (!this->Assert.IsNotNull(FirstModule, TEXT("First module should exist")))
		{
			return;
		}

		const int64 OriginalCodeHash = FirstModule->CodeHash;
		const FString OriginalCode = FirstModule->Code.Num() > 0 ? FirstModule->Code[0].Code : FString();

		// Second independent lowering on SecondFile does not mutate FirstSession's output
		const FSession SecondSession = RunPreprocessSession(Engine, SecondFile, Context);
		ASSERT_THAT(IsTrue(SecondSession.Result.bSuccess, TEXT("Second independent lowering should succeed")));
		ASSERT_THAT(AreEqual(1, SecondSession.Result.Modules.Num(), TEXT("Second lowering should emit one module")));
		ASSERT_THAT(IsNotNull(SecondSession.Result.FindModule(SecondModuleName), TEXT("Second module should exist")));
		ASSERT_THAT(IsNull(FirstSession.Result.FindModule(SecondModuleName), TEXT("First session should remain isolated from second")));

		bool Good = true;
		if (FirstModule->Code.Num() > 0)
		{
			Good &= TestRunner->TestEqual(TEXT("Isolated session keeps original code hash"), FirstModule->CodeHash, OriginalCodeHash);
			Good &= TestRunner->TestEqual(TEXT("Isolated session keeps original code bytes"), FirstModule->Code[0].Code, OriginalCode);
		}
		else Good = false;
		if (Good) TestRunner->AddInfo(TEXT("SinglePassStatelessIsolation FirstIsolated=1 SecondSucceeded=1 OriginalCodeStable=1"));
		}
	}

};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorBasic.BasicParse", "[Bindings][PreprocessorBasic]")
{
	FBindFixture_RuntimePreprocessorBasicTests_PreprocessorBasic_0 FixtureInstance;
	FixtureInstance.BasicParse();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorBasic.MacroDetection", "[Bindings][PreprocessorBasic]")
{
	FBindFixture_RuntimePreprocessorBasicTests_PreprocessorBasic_0 FixtureInstance;
	FixtureInstance.MacroDetection();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorBasic.ImportParsing", "[Bindings][PreprocessorBasic]")
{
	FBindFixture_RuntimePreprocessorBasicTests_PreprocessorBasic_0 FixtureInstance;
	FixtureInstance.ImportParsing();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorBasic.LongSourceRemainsDeterministic", "[Bindings][PreprocessorBasic]")
{
	FBindFixture_RuntimePreprocessorBasicTests_PreprocessorBasic_0 FixtureInstance;
	FixtureInstance.LongSourceRemainsDeterministic();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorBasic.PreprocessIsSingleUse", "[Bindings][PreprocessorBasic]")
{
	FBindFixture_RuntimePreprocessorBasicTests_PreprocessorBasic_0 FixtureInstance;
	FixtureInstance.PreprocessIsSingleUse();
}

}
#endif
