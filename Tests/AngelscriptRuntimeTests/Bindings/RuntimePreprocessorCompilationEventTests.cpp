#include "RuntimePreprocessorTestUtils.h"
#include "Compilation/AngelscriptCompilationEvents.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptPreprocessorEventFile
{
using namespace AngelscriptPreprocessorTestUtils;

PreprocessorTestHelpers::FResult RunPreprocess(FAngelscriptEngine& Engine, const PreprocessorTestHelpers::FFixtureFile& File)
{
    return PreprocessorTestHelpers::RunPreprocessSession(
        Engine, File, FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext()).Result;
}

struct FBindFixture_RuntimePreprocessorCompilationEventTests_PreprocessorEvents_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
 static const FAngelscriptCompilationEvent* FindFirstEvent(
	const TArray<FAngelscriptCompilationEvent>& Events,
	EAngelscriptCompilationEventType EventType)
 {
	return Events.FindByPredicate(
		[EventType](const FAngelscriptCompilationEvent& Event)
		{
			return Event.Type == EventType;
		});
 }

public:
 void HookMomentsEmitSummaryBackedCompilationEvents()
 {
	using namespace PreprocessorTestHelpers;

	FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
    if (!RuntimeOwner.EnsurePreprocessOwner()) return;
    FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
	{ FAngelscriptEngineScope _AutoEngineScope(Engine);

	TArray<FAngelscriptCompilationEvent> Events;
	const FDelegateHandle ListenerHandle = FAngelscriptCompilationEvents::RegisterListener(
		[&Events](const FAngelscriptCompilationEvent& Event)
		{
			Events.Add(Event);
		});
	ON_SCOPE_EXIT
	{
		FAngelscriptCompilationEvents::UnregisterListener(ListenerHandle);
	};

	FFixtureFile File(TEXT("Tests/Preprocessor/CompilationEvents/HookMoments.as"), TEXT(R"(
UCLASS()
class UCompilationEventsHookMoments : UObject
{
    UPROPERTY()
    int Value;

    UFUNCTION()
    int Entry()
    {
        return Value;
    }
}
)"));

	PreprocessorTestHelpers::FResult Result = RunPreprocess(Engine, File);

	AssertPreprocessSucceeded(*TestRunner, Result);
	AssertNoDiagnostics(*TestRunner, Result);

	const FAngelscriptCompilationEvent* PostProcessCodeEvent = FindFirstEvent(
		Events,
		EAngelscriptCompilationEventType::PreprocessPostProcessCode);

	ASSERT_THAT(IsNotNull(PostProcessCodeEvent, TEXT("PostProcessCode compilation event should be emitted")));
    if (!PostProcessCodeEvent) return;
	ASSERT_THAT(AreEqual(FName(TEXT("Preprocess.PostProcessCode")), PostProcessCodeEvent->Phase, TEXT("PostProcessCode phase should be stable")));
	ASSERT_THAT(AreEqual(EAngelscriptPreprocessorSummaryStage::PostProcessCode, PostProcessCodeEvent->PreprocessorSummary.Stage, TEXT("PostProcessCode summary should identify hook stage")));
	ASSERT_THAT(AreEqual(1, PostProcessCodeEvent->PreprocessorSummary.FileCount, TEXT("PostProcessCode summary should report file count")));
	ASSERT_THAT(IsTrue(PostProcessCodeEvent->PreprocessorSummary.ProcessedCodeCharacterCount > 0, TEXT("PostProcessCode summary should report final processed code")));
	ASSERT_THAT(IsTrue(PostProcessCodeEvent->ModuleNames.Contains(TEXT("Tests.Preprocessor.CompilationEvents.HookMoments")), TEXT("PostProcessCode event should carry module name")));
	ASSERT_THAT(AreEqual(1, PostProcessCodeEvent->FileCount, TEXT("PostProcessCode event should carry file count")));

    TestRunner->AddInfo(TEXT("PreprocessorEvents PostProcessStage=1 FileCount=1 ProcessedAfterPositive=1"));

	}
 }

 void ClassAnalyzeHookMutatesGeneratedStaticsThroughEngineHooks()
 {
	using namespace PreprocessorTestHelpers;

	FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
    if (!RuntimeOwner.EnsurePreprocessOwner()) return;
    FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
	{ FAngelscriptEngineScope _AutoEngineScope(Engine);

	int32 ClassAnalyzeCount = 0;
	Engine.GetClassAnalyze().BindLambda(
		[&ClassAnalyzeCount](FString& GeneratedStatics, TSharedPtr<FAngelscriptClassDesc> ClassDesc, bool& bHasStatics)
		{
			++ClassAnalyzeCount;
			if (ClassDesc.IsValid() && ClassDesc->ClassName == TEXT("UClassAnalyzeHookCarrier"))
			{
				GeneratedStatics += TEXT("\n int EngineHookValue() __generated { return 31; }");
				bHasStatics = true;
			}
		});
	ON_SCOPE_EXIT
	{
		Engine.GetClassAnalyze().Unbind();
	};

	FFixtureFile File(TEXT("Tests/Preprocessor/CompilationEvents/ClassAnalyzeHook.as"), TEXT(R"(
UCLASS()
class UClassAnalyzeHookCarrier : UObject
{
    UFUNCTION()
    int Entry()
    {
        return 5;
    }
}
)"));

	PreprocessorTestHelpers::FSession Session = PreprocessorTestHelpers::RunPreprocessSession(
		Engine, File, FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
	const PreprocessorTestHelpers::FResult& Result = Session.Result;

	AssertPreprocessSucceeded(*TestRunner, Result);
	AssertNoDiagnostics(*TestRunner, Result);
	ASSERT_THAT(AreEqual(1, ClassAnalyzeCount, TEXT("Class analyze hook should fire once for the class")));

	FAngelscriptModuleDesc* Module = AssertModuleExists(
		*TestRunner,
		Result,
		TEXT("Tests.Preprocessor.CompilationEvents.ClassAnalyzeHook"));
	if (Module != nullptr)
	{
		FString SyntheticCombined;
		if (Session.Builders.Num() == 1 && Session.Builders[0].IsValid())
		{
			const asCSourceManager* SourceManager = Session.Builders[0]->GetSourceManager();
			if (SourceManager != nullptr)
			{
				for (asUINT FileId = 2u; FileId <= SourceManager->GetFileCount(); ++FileId)
				{
					TConstArrayView<uint8> Bytes;
					if (SourceManager->TryGetBytes(asCSourceFileID(FileId), Bytes) && !Bytes.IsEmpty())
					{
						FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
						SyntheticCombined.AppendChars(Converter.Get(), Converter.Length());
					}
				}
			}
		}
		ASSERT_THAT(IsTrue(SyntheticCombined.Contains(TEXT("EngineHookValue")), TEXT("Synthetic companion code retains EngineHookValue from ClassAnalyze hook")));
		ASSERT_THAT(IsTrue(SyntheticCombined.Contains(TEXT("return 31;")), TEXT("Synthetic companion code retains hook body from ClassAnalyze hook")));
	}

    if (Module) TestRunner->AddInfo(TEXT("PreprocessorClassAnalyze Count=1 GeneratedEngineHookValue=1 GeneratedReturn31=1"));

	}
 }

};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorEvents.HookMomentsEmitSummaryBackedCompilationEvents", "[Bindings][PreprocessorEvents]")
{
	FBindFixture_RuntimePreprocessorCompilationEventTests_PreprocessorEvents_0 FixtureInstance;
	FixtureInstance.HookMomentsEmitSummaryBackedCompilationEvents();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorEvents.ClassAnalyzeHookMutatesGeneratedStaticsThroughEngineHooks", "[Bindings][PreprocessorEvents]")
{
	FBindFixture_RuntimePreprocessorCompilationEventTests_PreprocessorEvents_0 FixtureInstance;
	FixtureInstance.ClassAnalyzeHookMutatesGeneratedStaticsThroughEngineHooks();
}

}
#endif
