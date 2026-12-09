#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptGeneratedProvenanceFile
{
using namespace AngelscriptPreprocessorTestUtils;
using FPreprocessSession = PreprocessorTestHelpers::FSession;

FPreprocessSession RunPreprocessSession(FAngelscriptEngine& Engine, const PreprocessorTestHelpers::FFixtureFile& File)
{
	return PreprocessorTestHelpers::RunPreprocessSession(
		Engine,
		File,
		FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
}

FString CollectSyntheticCompanionCode(const asCSourceManager* SourceManager)
{
	FString SyntheticCombined;
	if (SourceManager == nullptr || SourceManager->GetFileCount() <= 1u)
	{
		return SyntheticCombined;
	}
	// File IDs are 1-based: File 1 is raw authored UTF-8, File 2..N are synthetic companions.
	for (asUINT FileId = 2u; FileId <= SourceManager->GetFileCount(); ++FileId)
	{
		TConstArrayView<uint8> Bytes;
		if (SourceManager->TryGetBytes(asCSourceFileID(FileId), Bytes) && !Bytes.IsEmpty())
		{
			if (!SyntheticCombined.IsEmpty())
			{
				SyntheticCombined += TEXT("\n");
			}
			FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
			SyntheticCombined.AppendChars(Converter.Get(), Converter.Length());
		}
	}
	return SyntheticCombined;
}

bool ExecuteOriginalAnswer(FRuntimeLiteralFixture& Owner)
{
	auto Module = Owner.GetModule(TEXT("Tests.Preprocessor.SourceFidelity.RuntimeHelpers"));
	if (!Owner.Test.TestTrue(TEXT("Single-pass runtime helper module is published"), Module.IsValid())
		|| !Owner.Test.TestNotNull(TEXT("Single-pass module owns SDK code"), Module->ScriptModule))
	{
		return false;
	}
	asIScriptFunction* Function = nullptr;
	for (asUINT Index = 0; Index < Module->ScriptModule->GetFunctionCount(); ++Index)
	{
		auto* Candidate = Module->ScriptModule->GetFunctionByIndex(Index);
		if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "GetCacheAnswer") || Candidate->GetParamCount()
			|| Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType())
		{
			continue;
		}
		const char* Namespace = Candidate->GetNamespace();
		if (Namespace && *Namespace) continue;
		if (Function) { Owner.Test.AddError(TEXT("GetCacheAnswer is ambiguous")); return false; }
		Function = Candidate;
	}
	if (!Owner.Test.TestNotNull(TEXT("GetCacheAnswer function is published"), Function)) return false;
	auto* SDK = Owner.CompiledOwner->GetScriptEngine();
	auto* ContextOwner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
	if (!Owner.Test.TestNotNull(TEXT("Single-pass runtime uses owned engine context"), ContextOwner)) return false;
	FAngelscriptEngineScope Scope(*ContextOwner);
	asIScriptContext* Context = SDK->CreateContext();
	if (!Owner.Test.TestNotNull(TEXT("GetCacheAnswer VM context exists"), Context)) return false;
	ON_SCOPE_EXIT { Context->Release(); };
	if (!Owner.Test.TestTrue(TEXT("GetCacheAnswer prepares"), Context->Prepare(Function) >= 0)
		|| !Owner.Test.TestEqual(TEXT("GetCacheAnswer executes"), Context->Execute(), asEXECUTION_FINISHED))
	{
		return false;
	}
	return Owner.Test.TestEqual(TEXT("GetCacheAnswer returns 7"), int32(Context->GetReturnDWord()), 7);
}

struct FBindFixture_RuntimeGeneratedSourceFidelityTests_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void RawSourceLocationFidelityWithNonAsciiAndSubsystemSyntheticHelper()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{
			FAngelscriptEngineScope EngineScope(Engine);

			FFixtureFile File(
				TEXT("Tests/Preprocessor/SourceFidelity/Generated.as"),
				TEXT(R"AS(
// 非 ASCII 前缀验证 TCHAR/UTF-8 offset 不会混用。
UCLASS()
class USourceFidelitySubsystem : UEngineSubsystem
{
}
			)AS"));
			FString AuthoredSource;
			ASSERT_THAT(IsTrue(FFileHelper::LoadFileToString(AuthoredSource, *File.AbsolutePath)));

			const FPreprocessSession Session = RunPreprocessSession(Engine, File);
			AssertPreprocessSucceeded(*TestRunner, Session.Result);
			AssertModuleCount(*TestRunner, Session.Result, 1);
			AssertNoDiagnostics(*TestRunner, Session.Result);

			const FAngelscriptModuleDesc* const Module = AssertModuleExists(
				*TestRunner,
				Session.Result,
				TEXT("Tests.Preprocessor.SourceFidelity.Generated"));
			ASSERT_THAT(IsNotNull(Module));
			if (Module == nullptr) return;

			ASSERT_THAT(AreEqual(1, Module->Code.Num()));
			ASSERT_THAT(AreEqual(1, Session.Builders.Num()));
			if (Module->Code.Num() != 1 || Session.Builders.Num() != 1) return;

			const asCSourceManager* SourceManager = Session.Builders[0]->GetSourceManager();
			ASSERT_THAT(IsNotNull(SourceManager));
			if (SourceManager == nullptr) return;

			// File 1 is raw authored UTF-8 (1-based asCSourceFileID); File 2+ are synthetic helpers appended via AppendSyntheticSource.
			ASSERT_THAT(IsTrue(SourceManager->GetFileCount() >= 2u));

			const int32 AuthoredClassOffset = AuthoredSource.Find(TEXT("class USourceFidelitySubsystem"));
			ASSERT_THAT(IsTrue(AuthoredClassOffset != INDEX_NONE));
			const FString AuthoredPrefix = AuthoredSource.Left(AuthoredClassOffset);
			const FTCHARToUTF8 AuthoredPrefixUtf8(*AuthoredPrefix);
			const uint32 Utf8ByteOffset = static_cast<uint32>(AuthoredPrefixUtf8.Length());
			ASSERT_THAT(IsTrue(Utf8ByteOffset > static_cast<uint32>(AuthoredClassOffset)));

			const asCSourceLocation ClassLoc = SourceManager->MakeLocation(asCSourceFileID(1), Utf8ByteOffset);
			asSPresumedLocation Presumed;
			ASSERT_THAT(IsTrue(SourceManager->TryGetPresumedLocation(ClassLoc, Presumed)));
			ASSERT_THAT(AreEqual(3u, Presumed.Line));
			ASSERT_THAT(AreEqual(1u, Presumed.Column));

			const FString Synthetic = CollectSyntheticCompanionCode(SourceManager);
			ASSERT_THAT(IsFalse(Synthetic.IsEmpty()));
			ASSERT_THAT(IsTrue(Synthetic.Contains(TEXT("Get()"))));
			ASSERT_THAT(IsTrue(Synthetic.Contains(TEXT("StaticClass()"))));

			TestRunner->AddInfo(TEXT("SinglePassSourceFidelity SubsystemRow3=1 Utf8BytesDistinctFromTChar=1 SyntheticSourceEmitted=1"));
		}
	}

	void SyntheticHelpersEmitForStaticClassAndBlueprintEvent()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{
			FAngelscriptEngineScope EngineScope(Engine);

			FFixtureFile File(
				TEXT("Tests/Preprocessor/SourceFidelity/SyntheticHelpers.as"),
				TEXT(R"AS(
struct FCachePayload
{
	int Count;
}

UCLASS()
class UProvenanceEventCarrier : UObject
{
	UFUNCTION(BlueprintEvent)
	void OnNotify(int Value)
	{
	}
}
			)AS"));

			const FPreprocessSession Session = RunPreprocessSession(Engine, File);
			AssertPreprocessSucceeded(*TestRunner, Session.Result);
			AssertModuleCount(*TestRunner, Session.Result, 1);
			AssertNoDiagnostics(*TestRunner, Session.Result);

			const FAngelscriptModuleDesc* const Module = AssertModuleExists(
				*TestRunner,
				Session.Result,
				TEXT("Tests.Preprocessor.SourceFidelity.SyntheticHelpers"));
			ASSERT_THAT(IsNotNull(Module));
			if (Module == nullptr) return;

			const TSharedPtr<FAngelscriptClassDesc> ClassDesc = Module->GetClass(TEXT("UProvenanceEventCarrier"));
			ASSERT_THAT(IsTrue(ClassDesc.IsValid()));
			if (ClassDesc.IsValid())
			{
				const TSharedPtr<FAngelscriptFunctionDesc> EventFunc = ClassDesc->GetMethod(TEXT("OnNotify"));
				ASSERT_THAT(IsTrue(EventFunc.IsValid() && EventFunc->bBlueprintEvent));
			}

			ASSERT_THAT(AreEqual(1, Session.Builders.Num()));
			if (Session.Builders.Num() == 1)
			{
				const FString Synthetic = CollectSyntheticCompanionCode(Session.Builders[0]->GetSourceManager());
				ASSERT_THAT(IsFalse(Synthetic.IsEmpty()));
				ASSERT_THAT(IsTrue(Synthetic.Contains(TEXT("StaticClass"))));
				ASSERT_THAT(IsTrue(Synthetic.Contains(TEXT("UProvenanceEventCarrier"))));
			}

			// Raw authored source remains unmodified in Module->Code[0].
			ASSERT_THAT(IsTrue(Module->Code.Num() == 1));
			if (Module->Code.Num() == 1)
			{
				ASSERT_THAT(IsTrue(Module->Code[0].Code.Contains(TEXT("struct FCachePayload"))));
				ASSERT_THAT(IsFalse(Module->Code[0].Code.Contains(TEXT("__StaticType_FCachePayload"))));
			}

			TestRunner->AddInfo(TEXT("SinglePassSyntheticHelpers StaticClass=1 BlueprintEvent=1 RawSourcePreserved=1"));
		}
	}

	void SinglePassRuntimeCompilesAndExecutesWithSyntheticHelpers()
	{
		FRuntimeLiteralFixture Owner(*TestRunner);
		if (!Owner.EnsurePreprocessOwner()) return;
		const FString Source = TEXT(R"AS(
struct FCachePayload
{
	int Count;
}

UCLASS()
class UProvenanceRuntimeCarrier : UObject
{
	UPROPERTY()
	FCachePayload Payload;
}

int GetCacheAnswer()
{
	return 7;
}
			)AS");
		FCompileObservation Observation;
		const bool Ready = Owner.Compile(
			FName(TEXT("Tests.Preprocessor.SourceFidelity.RuntimeHelpers")),
			TEXT("Tests/Preprocessor/SourceFidelity/RuntimeHelpers.as"),
			Source,
			Observation);
		if (!TestRunner->TestTrue(TEXT("Single-pass runtime helper program reaches Runtime Ready"), Ready)) return;
		const bool Good = ExecuteOriginalAnswer(Owner);
		if (Good) TestRunner->AddInfo(TEXT("SinglePassRuntimeHelpers OriginalSource=1 GetCacheAnswer=7"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.SinglePassSourceFidelity.RawSourceLocationFidelityWithNonAsciiAndSubsystemSyntheticHelper", "[Bindings][SinglePassSourceFidelity]")
{
	FBindFixture_RuntimeGeneratedSourceFidelityTests_0 FixtureInstance;
	FixtureInstance.RawSourceLocationFidelityWithNonAsciiAndSubsystemSyntheticHelper();
}
TEST_CASE("AngelscriptBind.Bindings.SinglePassSourceFidelity.SyntheticHelpersEmitForStaticClassAndBlueprintEvent", "[Bindings][SinglePassSourceFidelity]")
{
	FBindFixture_RuntimeGeneratedSourceFidelityTests_0 FixtureInstance;
	FixtureInstance.SyntheticHelpersEmitForStaticClassAndBlueprintEvent();
}
TEST_CASE("AngelscriptBind.Bindings.SinglePassSourceFidelity.SinglePassRuntimeCompilesAndExecutesWithSyntheticHelpers", "[Bindings][SinglePassSourceFidelity]")
{
	FBindFixture_RuntimeGeneratedSourceFidelityTests_0 FixtureInstance;
	FixtureInstance.SinglePassRuntimeCompilesAndExecutesWithSyntheticHelpers();
}

}
#endif
