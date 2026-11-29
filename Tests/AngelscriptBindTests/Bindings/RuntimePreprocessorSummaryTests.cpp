#include "RuntimePreprocessorTestUtils.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptSummaryFile
{
using namespace AngelscriptPreprocessorTestUtils;
using namespace PreprocessorTestHelpers;
using FPreprocessResult = FResult;

struct FPreprocessSession
{
    TUniquePtr<FAngelscriptPreprocessor> Owned;
    FAngelscriptPreprocessor& Preprocessor;
    FResult Result;
    explicit FPreprocessSession(const FAngelscriptPreprocessorContext& Context) : Owned(MakeUnique<FAngelscriptPreprocessor>(Context)), Preprocessor(*Owned) {}
    FPreprocessSession(FPreprocessSession&& Other) : Owned(MoveTemp(Other.Owned)), Preprocessor(*Owned), Result(MoveTemp(Other.Result)) {}
};

TArray<FFixtureFile> WriteFixtures(TConstArrayView<TPair<FString, FString>> Inputs)
{
    TArray<FFixtureFile> Files;
    for (const auto& Input : Inputs) Files.Emplace(Input.Key, Input.Value);
    return Files;
}

FPreprocessSession RunPreprocessSession(FAngelscriptEngine& Engine, const TArray<FFixtureFile>& Files, const FAngelscriptPreprocessorContext& Context)
{
    FPreprocessSession Session(Context);
    Engine.ResetDiagnostics();
    for (const auto& File : Files) Session.Preprocessor.AddFile(File.RelativePath, File.AbsolutePath);
    Session.Result.bSuccess = Session.Preprocessor.Preprocess();
    Session.Result.Modules = Session.Preprocessor.GetModulesToCompile();
    for (const auto& Pair : Engine.Diagnostics) Session.Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
    for (const auto& Diagnostic : Session.Result.AllDiagnostics) if (Diagnostic.bIsError) ++Session.Result.ErrorCount;
    return Session;
}

FResult RunPreprocess(FAngelscriptEngine& Engine, const FFixtureFile& File)
{
    auto Context = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
    Context.bUseAutomaticImportMethod = false;
    return RunPreprocessSession(Engine, {File}, Context).Result;
}

void VerifyHookSourceRuntime(FRuntimeLiteralFixture& Fixture, const FFixtureFile& File)
{
    FString Source;
    if (!Fixture.Test.TestTrue(TEXT("Original summary hook source is readable"), FFileHelper::LoadFileToString(Source, *File.AbsolutePath))) return;
    FCompileObservation Observation;
    if (!Fixture.Test.TestTrue(TEXT("Original summary hook source reaches Runtime Ready"), Fixture.Compile(FName(TEXT("Tests.Preprocessor.Summary.HookAvailability")), File.RelativePath, Source, Observation))) return;
    UClass* Class = Fixture.CompiledOwner->FindScriptClass(TEXT("USummaryHookCarrier"));
    if (!Fixture.Test.TestNotNull(TEXT("Original hook carrier is published"), Class)) return;
    FIntProperty* Property = FindFProperty<FIntProperty>(Class, TEXT("Value"));
    UObject* CDO = Class->GetDefaultObject();
    if (!Fixture.Test.TestNotNull(TEXT("Original hook property is published"), Property) || !Fixture.Test.TestNotNull(TEXT("Original hook class owns CDO"), CDO)) return;
    Fixture.Test.TestEqual(TEXT("Original hook property starts with its native default"), Property->GetPropertyValue_InContainer(CDO), 0);
    Property->SetPropertyValue_InContainer(CDO, 42);
    if (Fixture.Test.TestEqual(TEXT("Original hook property supports native round trip"), Property->GetPropertyValue_InContainer(CDO), 42))
        Fixture.Test.AddInfo(TEXT("PreprocessorSummaryHook NativePropertyRoundTrip=42 CaptureClosed=1"));
}

struct FBindFixture_RuntimePreprocessorSummaryTests_PreprocessorSummaries_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
struct FHookSummaryCapture
{
	FDelegateHandle ProcessChunksHandle;
	FDelegateHandle PostProcessCodeHandle;
	TArray<FAngelscriptPreprocessorSummary> ProcessChunksSummaries;
	TArray<FAngelscriptPreprocessorSummary> PostProcessCodeSummaries;

	FHookSummaryCapture()
	{
		ProcessChunksHandle = FAngelscriptPreprocessor::OnProcessChunks.AddRaw(this, &FHookSummaryCapture::HandleProcessChunks);
		PostProcessCodeHandle = FAngelscriptPreprocessor::OnPostProcessCode.AddRaw(this, &FHookSummaryCapture::HandlePostProcessCode);
	}

	~FHookSummaryCapture()
	{
		if (ProcessChunksHandle.IsValid())
		{
			FAngelscriptPreprocessor::OnProcessChunks.Remove(ProcessChunksHandle);
		}

		if (PostProcessCodeHandle.IsValid())
		{
			FAngelscriptPreprocessor::OnPostProcessCode.Remove(PostProcessCodeHandle);
		}
	}

	void HandleProcessChunks(FAngelscriptPreprocessor& Preprocessor)
	{
		ProcessChunksSummaries.Add(Preprocessor.GetSummary());
	}

	void HandlePostProcessCode(FAngelscriptPreprocessor& Preprocessor)
	{
		PostProcessCodeSummaries.Add(Preprocessor.GetSummary());
	}
};

public:
	void SummaryReportsCurrentScriptStructure()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		TPair<FString, FString> FixtureData[] = {
			{
				TEXT("Tests/Preprocessor/Summary/Shared.as"),
				TEXT(R"(
UENUM()
enum ESummaryState
{
    Idle,
    Active
}

delegate float FSummaryDelegate();

UCLASS()
class USummaryShared : UObject
{
    UFUNCTION()
    float GetAmount()
    {
        return 3.0;
    }

    UPROPERTY()
    int SharedValue;
}
)"),
			},
			{
				TEXT("Tests/Preprocessor/Summary/Consumer.as"),
				TEXT(R"(
import Tests.Preprocessor.Summary.Shared;

UCLASS()
class USummaryConsumer : UObject
{
    UPROPERTY()
    int ConsumerValue;
}
)"),
			},
		};

		TArray<FFixtureFile> Files = WriteFixtures(MakeArrayView(FixtureData));

		FAngelscriptPreprocessorContext Context = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
		Context.bUseAutomaticImportMethod = false;
		FPreprocessSession Session = RunPreprocessSession(Engine, Files, Context);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertNoDiagnostics(*TestRunner, Session.Result);

		const FAngelscriptPreprocessorSummary Summary = Session.Preprocessor.GetSummary();
		ASSERT_THAT(IsTrue(Summary.bSucceeded, TEXT("Summary should report success")));
		ASSERT_THAT(AreEqual(2, Summary.FileCount, TEXT("Summary should report two files")));
		ASSERT_THAT(AreEqual(2, Summary.ModuleCount, TEXT("Summary should report two modules")));
		ASSERT_THAT(AreEqual(1, Summary.ImportCount, TEXT("Summary should report one explicit import")));
		ASSERT_THAT(AreEqual(2, Summary.ClassCount, TEXT("Summary should report two classes")));
		ASSERT_THAT(AreEqual(1, Summary.FunctionCount, TEXT("Summary should report one function")));
		ASSERT_THAT(AreEqual(2, Summary.PropertyCount, TEXT("Summary should report two properties")));
		ASSERT_THAT(AreEqual(1, Summary.EnumCount, TEXT("Summary should report one enum")));
		ASSERT_THAT(AreEqual(0, Summary.DelegateCount, TEXT("Current preprocessing summary has no removed-keyword delegate descriptors")));
		ASSERT_THAT(IsTrue(Summary.GeneratedCodeSectionCount > 0, TEXT("Summary should report generated code")));
		ASSERT_THAT(IsTrue(Summary.ProcessedCodeCharacterCount > 0, TEXT("Summary should report processed code")));

		ASSERT_THAT(IsTrue(
			Summary.ModuleNames.Contains(TEXT("Tests.Preprocessor.Summary.Shared")),
			TEXT("Summary should contain shared module name")));
		ASSERT_THAT(IsTrue(
			Summary.ModuleNames.Contains(TEXT("Tests.Preprocessor.Summary.Consumer")),
			TEXT("Summary should contain consumer module name")));
		ASSERT_THAT(IsTrue(
			Summary.ClassNames.Contains(TEXT("USummaryShared")) && Summary.ClassNames.Contains(TEXT("USummaryConsumer")),
			TEXT("Summary should contain class names")));
		ASSERT_THAT(IsTrue(
			Summary.FunctionNames.Contains(TEXT("GetAmount")),
			TEXT("Summary should contain function name")));
		ASSERT_THAT(IsTrue(
			Summary.PropertyNames.Contains(TEXT("SharedValue")) && Summary.PropertyNames.Contains(TEXT("ConsumerValue")),
			TEXT("Summary should contain property names")));
		ASSERT_THAT(IsTrue(
			Summary.EnumNames.Contains(TEXT("ESummaryState")),
			TEXT("Summary should contain enum name")));
		ASSERT_THAT(IsFalse(
			Summary.DelegateNames.Contains(TEXT("FSummaryDelegate")),
			TEXT("Current preprocessing summary omits removed-keyword delegate name")));

		const FAngelscriptPreprocessorFileSummary* ConsumerFile = Summary.Files.FindByPredicate(
			[](const FAngelscriptPreprocessorFileSummary& FileSummary)
			{
				return FileSummary.ModuleName == TEXT("Tests.Preprocessor.Summary.Consumer");
			});

		if (this->Assert.IsNotNull(ConsumerFile, TEXT("Summary should include a consumer file summary")))
		{
			ASSERT_THAT(AreEqual(1, ConsumerFile->ImportCount, TEXT("Consumer file should report one import")));
			ASSERT_THAT(IsTrue(ConsumerFile->ImportedModuleNames.Contains(TEXT("Tests.Preprocessor.Summary.Shared")), TEXT("Consumer file should report its imported module")));
			ASSERT_THAT(AreEqual(1, ConsumerFile->ClassCount, TEXT("Consumer file should report one class")));
		}

		TestRunner->AddInfo(TEXT("PreprocessorSummaryStructure Files=2 Imports=1 Classes=2 Functions=1 Properties=2 Enums=1 LegacyDelegates=0"));
		}
	}

	void SummaryAvailableAtExistingHookPoints()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		FFixtureFile File(TEXT("Tests/Preprocessor/Summary/HookAvailability.as"), TEXT(R"(
UCLASS()
class USummaryHookCarrier : UObject
{
    UPROPERTY()
    int Value;
}
)"));

		{
		FHookSummaryCapture Capture;
		ON_SCOPE_EXIT
		{
			FAngelscriptPreprocessor::OnProcessChunks.Remove(Capture.ProcessChunksHandle);
			Capture.ProcessChunksHandle.Reset();
			FAngelscriptPreprocessor::OnPostProcessCode.Remove(Capture.PostProcessCodeHandle);
			Capture.PostProcessCodeHandle.Reset();
		};

		FPreprocessResult Result = RunPreprocess(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertNoDiagnostics(*TestRunner, Result);

		ASSERT_THAT(AreEqual(1, Capture.ProcessChunksSummaries.Num(), TEXT("ProcessChunks hook should capture one summary")));
		ASSERT_THAT(AreEqual(1, Capture.PostProcessCodeSummaries.Num(), TEXT("PostProcessCode hook should capture one summary")));

		if (Capture.ProcessChunksSummaries.Num() == 1)
		{
			const FAngelscriptPreprocessorSummary& ProcessSummary = Capture.ProcessChunksSummaries[0];
			ASSERT_THAT(AreEqual(EAngelscriptPreprocessorSummaryStage::ProcessChunks, ProcessSummary.Stage, TEXT("ProcessChunks summary should identify its phase")));
			ASSERT_THAT(AreEqual(1, ProcessSummary.ClassCount, TEXT("ProcessChunks summary should report class count")));
			ASSERT_THAT(AreEqual(1, ProcessSummary.PropertyCount, TEXT("ProcessChunks summary should report property count")));
			ASSERT_THAT(AreEqual(0, ProcessSummary.ProcessedCodeCharacterCount, TEXT("ProcessChunks summary should not report final processed code yet")));
		}

		if (Capture.PostProcessCodeSummaries.Num() == 1)
		{
			const FAngelscriptPreprocessorSummary& PostSummary = Capture.PostProcessCodeSummaries[0];
			ASSERT_THAT(AreEqual(EAngelscriptPreprocessorSummaryStage::PostProcessCode, PostSummary.Stage, TEXT("PostProcessCode summary should identify its phase")));
			ASSERT_THAT(AreEqual(1, PostSummary.ClassCount, TEXT("PostProcessCode summary should report class count")));
			ASSERT_THAT(AreEqual(1, PostSummary.PropertyCount, TEXT("PostProcessCode summary should report property count")));
			ASSERT_THAT(IsTrue(PostSummary.ProcessedCodeCharacterCount > 0, TEXT("PostProcessCode summary should report final processed code")));
		}

		TestRunner->AddInfo(TEXT("PreprocessorSummaryStages ProcessChunks=1 PostProcessCode=1 ExactSnapshots=1"));
		}
		VerifyHookSourceRuntime(RuntimeOwner, File);
		}
	}

};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorSummaries.SummaryReportsCurrentScriptStructure", "[Bindings][PreprocessorSummaries]")
{
	FBindFixture_RuntimePreprocessorSummaryTests_PreprocessorSummaries_0 FixtureInstance;
	FixtureInstance.SummaryReportsCurrentScriptStructure();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorSummaries.SummaryAvailableAtExistingHookPoints", "[Bindings][PreprocessorSummaries]")
{
	FBindFixture_RuntimePreprocessorSummaryTests_PreprocessorSummaries_0 FixtureInstance;
	FixtureInstance.SummaryAvailableAtExistingHookPoints();
}

}
#endif
