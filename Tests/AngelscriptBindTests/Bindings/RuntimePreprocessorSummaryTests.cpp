#include "RuntimePreprocessorTestUtils.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptSummaryFile
{
using namespace AngelscriptPreprocessorTestUtils;
using namespace PreprocessorTestHelpers;
using FPreprocessResult = FResult;

using FPreprocessSession = PreprocessorTestHelpers::FSession;

TArray<FFixtureFile> WriteFixtures(TConstArrayView<TPair<FString, FString>> Inputs)
{
    TArray<FFixtureFile> Files;
    for (const auto& Input : Inputs) Files.Emplace(Input.Key, Input.Value);
    return Files;
}

FPreprocessSession RunPreprocessSession(FAngelscriptEngine& Engine, const TArray<FFixtureFile>& Files, const FAngelscriptPreprocessorContext& Context)
{
    return PreprocessorTestHelpers::RunPreprocessSession(Engine, Files, Context);
}

FResult RunPreprocess(FAngelscriptEngine& Engine, const FFixtureFile& File)
{
    auto Context = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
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
	FDelegateHandle ListenerHandle;
	TArray<FAngelscriptPreprocessorSummary> PostProcessCodeSummaries;

	FHookSummaryCapture()
	{
		ListenerHandle = FAngelscriptCompilationEvents::RegisterListener(
			[this](const FAngelscriptCompilationEvent& Event)
			{
				if (Event.Type == EAngelscriptCompilationEventType::PreprocessPostProcessCode)
				{
					PostProcessCodeSummaries.Add(Event.PreprocessorSummary);
				}
			});
	}

	~FHookSummaryCapture()
	{
		if (ListenerHandle.IsValid())
		{
			FAngelscriptCompilationEvents::UnregisterListener(ListenerHandle);
		}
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
		FPreprocessSession Session = PreprocessorTestHelpers::RunPreprocessSession(Engine, Files, Context);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertNoDiagnostics(*TestRunner, Session.Result);

		const FAngelscriptPreprocessorSummary& Summary = Session.Result.Summary;
		ASSERT_THAT(IsTrue(Summary.bSucceeded, TEXT("Summary should report success")));
		ASSERT_THAT(AreEqual(2, Summary.FileCount, TEXT("Summary should report two files")));
		ASSERT_THAT(AreEqual(2, Summary.ModuleCount, TEXT("Summary should report two modules")));
		ASSERT_THAT(IsTrue(Summary.ProcessedCodeCharacterCount > 0, TEXT("Summary should report processed code")));

		ASSERT_THAT(IsTrue(
			Summary.ModuleNames.Contains(TEXT("Tests.Preprocessor.Summary.Shared")),
			TEXT("Summary should contain shared module name")));
		ASSERT_THAT(IsTrue(
			Summary.ModuleNames.Contains(TEXT("Tests.Preprocessor.Summary.Consumer")),
			TEXT("Summary should contain consumer module name")));

		const FAngelscriptModuleDesc* SharedMod = Session.Result.FindModule(TEXT("Tests.Preprocessor.Summary.Shared"));
		const FAngelscriptModuleDesc* ConsumerMod = Session.Result.FindModule(TEXT("Tests.Preprocessor.Summary.Consumer"));
		ASSERT_THAT(IsNotNull(SharedMod, TEXT("Shared module should be projected")));
		ASSERT_THAT(IsNotNull(ConsumerMod, TEXT("Consumer module should be projected")));
		if (SharedMod != nullptr)
		{
			ASSERT_THAT(AreEqual(1, SharedMod->Enums.Num(), TEXT("Shared module should report one enum")));
			ASSERT_THAT(IsTrue(SharedMod->GetClass(TEXT("USummaryShared")).IsValid(), TEXT("Shared module should project USummaryShared")));
			if (const auto SharedClass = SharedMod->GetClass(TEXT("USummaryShared")))
			{
				ASSERT_THAT(IsTrue(SharedClass->GetMethod(TEXT("GetAmount")).IsValid(), TEXT("USummaryShared should project GetAmount")));
				ASSERT_THAT(IsTrue(SharedClass->GetProperty(TEXT("SharedValue")).IsValid(), TEXT("USummaryShared should project SharedValue")));
			}
			ASSERT_THAT(AreEqual(0, SharedMod->Delegates.Num(), TEXT("Removed-keyword delegate produces no delegate descriptor")));
		}
		if (ConsumerMod != nullptr)
		{
			ASSERT_THAT(IsTrue(ConsumerMod->GetClass(TEXT("USummaryConsumer")).IsValid(), TEXT("Consumer module should project USummaryConsumer")));
			if (const auto ConsumerClass = ConsumerMod->GetClass(TEXT("USummaryConsumer")))
			{
				ASSERT_THAT(IsTrue(ConsumerClass->GetProperty(TEXT("ConsumerValue")).IsValid(), TEXT("USummaryConsumer should project ConsumerValue")));
			}
		}

		const FAngelscriptPreprocessorFileSummary* ConsumerFile = Summary.Files.FindByPredicate(
			[](const FAngelscriptPreprocessorFileSummary& FileSummary)
			{
				return FileSummary.ModuleName == TEXT("Tests.Preprocessor.Summary.Consumer");
			});

		if (this->Assert.IsNotNull(ConsumerFile, TEXT("Summary should include a consumer file summary")))
		{
			ASSERT_THAT(AreEqual(0, ConsumerFile->ImportCount, TEXT("Consumer file should report zero manual imports")));
			ASSERT_THAT(IsTrue(ConsumerFile->ImportedModuleNames.IsEmpty(), TEXT("Consumer file should report no manual imported modules")));
		}

		TestRunner->AddInfo(TEXT("PreprocessorSummaryStructure Files=2 Classes=2 Functions=1 Properties=2 Enums=1 LegacyDelegates=0"));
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
			if (Capture.ListenerHandle.IsValid())
			{
				FAngelscriptCompilationEvents::UnregisterListener(Capture.ListenerHandle);
				Capture.ListenerHandle.Reset();
			}
		};

		FPreprocessResult Result = RunPreprocess(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertNoDiagnostics(*TestRunner, Result);

		ASSERT_THAT(AreEqual(1, Capture.PostProcessCodeSummaries.Num(), TEXT("PostProcessCode hook should capture one summary")));

		if (Capture.PostProcessCodeSummaries.Num() == 1)
		{
			const FAngelscriptPreprocessorSummary& PostSummary = Capture.PostProcessCodeSummaries[0];
			ASSERT_THAT(AreEqual(EAngelscriptPreprocessorSummaryStage::PostProcessCode, PostSummary.Stage, TEXT("PostProcessCode summary should identify its phase")));
			ASSERT_THAT(AreEqual(1, PostSummary.FileCount, TEXT("PostProcessCode summary should report file count")));
			ASSERT_THAT(IsTrue(PostSummary.ProcessedCodeCharacterCount > 0, TEXT("PostProcessCode summary should report final processed code")));
		}

		TestRunner->AddInfo(TEXT("PreprocessorSummaryStages PostProcessCode=1 ExactSnapshots=1"));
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
