#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptGeneratedProvenanceFile
{
using namespace AngelscriptPreprocessorTestUtils;
using FPreprocessSession = PreprocessorTestHelpers::FSession;

FPreprocessSession RunPreprocessSession(FAngelscriptEngine& Engine, const PreprocessorTestHelpers::FFixtureFile& File)
{
    FPreprocessSession Session;
    Engine.ResetDiagnostics();
    TGuardValue<bool> Imports(Engine.bUseAutomaticImportMethod, false);
    Session.Preprocessor = MakeUnique<FAngelscriptPreprocessor>(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
    Session.Preprocessor->AddFile(File.RelativePath, File.AbsolutePath);
    Session.Result.bSuccess = Session.Preprocessor->Preprocess();
    Session.Result.Modules = Session.Preprocessor->GetModulesToCompile();
    for (const auto& Pair : Engine.Diagnostics) Session.Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
    for (const auto& Diagnostic : Session.Result.AllDiagnostics) if (Diagnostic.bIsError) ++Session.Result.ErrorCount;
    return Session;
}

bool ExecuteOriginalAnswer(FRuntimeLiteralFixture& Owner)
{
    auto Module = Owner.GetModule(TEXT("Tests.Preprocessor.SourceProvenance.PostProcessHook"));
    if (!Owner.Test.TestTrue(TEXT("Original postprocess module is published"), Module.IsValid()) || !Owner.Test.TestNotNull(TEXT("Original module owns SDK code"), Module->ScriptModule)) return false;
    asIScriptFunction* Function = nullptr;
    for (asUINT Index = 0; Index < Module->ScriptModule->GetFunctionCount(); ++Index)
    {
        auto* Candidate = Module->ScriptModule->GetFunctionByIndex(Index);
        if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "GetCacheAnswer") || Candidate->GetParamCount() || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType()) continue;
        const char* Namespace = Candidate->GetNamespace(); if (Namespace && *Namespace) continue;
        if (Function) { Owner.Test.AddError(TEXT("Original GetCacheAnswer is ambiguous")); return false; }
        Function = Candidate;
    }
    if (!Owner.Test.TestNotNull(TEXT("Original GetCacheAnswer function is published"), Function)) return false;
    auto* SDK = Owner.CompiledOwner->GetScriptEngine();
    auto* ContextOwner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
    if (!Owner.Test.TestNotNull(TEXT("Original postprocess code uses new Runtime context"), ContextOwner)) return false;
    FAngelscriptEngineScope Scope(*ContextOwner);
    asIScriptContext* Context = SDK->CreateContext(); if (!Owner.Test.TestNotNull(TEXT("Original GetCacheAnswer VM context exists"), Context)) return false;
    ON_SCOPE_EXIT { Context->Release(); };
    if (!Owner.Test.TestTrue(TEXT("Original GetCacheAnswer prepares"), Context->Prepare(Function) >= 0) || !Owner.Test.TestEqual(TEXT("Original GetCacheAnswer executes"), Context->Execute(), asEXECUTION_FINISHED)) return false;
    return Owner.Test.TestEqual(TEXT("Actual rewritten original function returns7"), int32(Context->GetReturnDWord()), 7);
}

namespace AngelscriptPreprocessorGeneratedSourceProvenanceTests
{
	static const FAngelscriptProcessedSourceProvenanceRange* FindGeneratedRange(
		const FAngelscriptModuleDesc::FCodeSection& Section,
		const EAngelscriptGeneratedSourceKind Kind)
	{
		return Section.SourceProvenance.FindByPredicate(
			[Kind](const FAngelscriptProcessedSourceProvenanceRange& Range)
			{
				return Range.bHasGeneratedOrigin
					&& Range.GeneratedKind == Kind;
			});
	}
}


struct FBindFixture_RuntimeGeneratedSourceProvenanceTests_GeneratedSourceProvenance_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void LiteralAssetAndSubsystemGeneratedRangesRetainHonestAnchors()
	{
		using namespace AngelscriptPreprocessorGeneratedSourceProvenanceTests;
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{
			FAngelscriptEngineScope EngineScope(Engine);

			FFixtureFile File(
				TEXT("Tests/Preprocessor/SourceProvenance/Generated.as"),
				TEXT(R"AS(
// 非 ASCII 前缀验证 TCHAR/UTF-8 offset 不会混用。
UCLASS()
class USourceProvenanceSubsystem : UEngineSubsystem
{
}

asset SourceProvenanceAsset of UObject
{
			}
			)AS"));
			FString AuthoredSource;
			ASSERT_THAT(IsTrue(FFileHelper::LoadFileToString(
				AuthoredSource,
				*File.AbsolutePath)));
			const FPreprocessSession Session = RunPreprocessSession(Engine, File);
			AssertPreprocessSucceeded(*TestRunner, Session.Result);
			AssertModuleCount(*TestRunner, Session.Result, 1);
			AssertNoDiagnostics(*TestRunner, Session.Result);

			const FAngelscriptModuleDesc* const Module = AssertModuleExists(
				*TestRunner,
				Session.Result,
				TEXT("Tests.Preprocessor.SourceProvenance.Generated"));
			ASSERT_THAT(IsNotNull(Module));
			if (Module == nullptr)
			{
				return;
			}
			ASSERT_THAT(AreEqual(1, Module->Code.Num()));
			if (Module->Code.Num() != 1)
			{
				return;
			}

			const FAngelscriptModuleDesc::FCodeSection& Section = Module->Code[0];
			const FAngelscriptProcessedSourceProvenanceRange* const Literal =
				FindGeneratedRange(Section,
					EAngelscriptGeneratedSourceKind::LiteralAsset);
			const FAngelscriptProcessedSourceProvenanceRange* const Subsystem =
				FindGeneratedRange(Section,
					EAngelscriptGeneratedSourceKind::SubsystemAccessor);
			ASSERT_THAT(IsNotNull(Literal));
			ASSERT_THAT(IsNotNull(Subsystem));
			if (Literal == nullptr || Subsystem == nullptr)
			{
				return;
			}

			ASSERT_THAT(IsTrue(Literal->ProcessedCodeUnitLength > 0));
			ASSERT_THAT(IsTrue(Subsystem->ProcessedCodeUnitLength > 0));
			ASSERT_THAT(IsTrue(Section.Code.Mid(
				Literal->ProcessedCodeUnitOffset,
				Literal->ProcessedCodeUnitLength).Contains(
					TEXT("GetSourceProvenanceAsset"))));
			ASSERT_THAT(IsTrue(Section.Code.Mid(
				Subsystem->ProcessedCodeUnitOffset,
				Subsystem->ProcessedCodeUnitLength).Contains(TEXT("Get()"))));

			ASSERT_THAT(AreEqual(
				FString(TEXT("LiteralAsset:SourceProvenanceAsset")),
				Literal->GeneratorName));
			ASSERT_THAT(AreEqual(
				FString(TEXT("SubsystemAccessor:USourceProvenanceSubsystem")),
				Subsystem->GeneratorName));
			ASSERT_THAT(IsTrue(Literal->bHasGeneratedAuthoredAnchor));
			ASSERT_THAT(IsTrue(Subsystem->bHasGeneratedAuthoredAnchor));
			ASSERT_THAT(AreEqual(7u, Literal->GeneratedAuthoredAnchor.Row));
			ASSERT_THAT(AreEqual(3u, Subsystem->GeneratedAuthoredAnchor.Row));

			// Authored anchors are already UTF-8 byte offsets; the Chinese comment
			// makes this differ from the corresponding TCHAR code-unit offset.
			const int32 AuthoredClassOffset = AuthoredSource.Find(
				TEXT("class USourceProvenanceSubsystem"));
			ASSERT_THAT(IsTrue(AuthoredClassOffset != INDEX_NONE));
			const FString AuthoredPrefix = AuthoredSource.Left(AuthoredClassOffset);
			const FTCHARToUTF8 AuthoredPrefixUtf8(*AuthoredPrefix);
			ASSERT_THAT(AreEqual(
				static_cast<uint32>(AuthoredPrefixUtf8.Length()),
				Subsystem->GeneratedAuthoredAnchor.SourceOffset));
			ASSERT_THAT(IsTrue(
				Subsystem->GeneratedAuthoredAnchor.SourceOffset
					> static_cast<uint32>(AuthoredClassOffset)));
			TestRunner->AddInfo(TEXT("GeneratedProvenanceAnchors LiteralRow7=1 SubsystemRow3=1 Utf8BytesDistinctFromTChar=1"));
		}
	}

	void PostProcessCodeReplacementKeepsTrailingGeneratedRangesInBounds()
	{
		using namespace AngelscriptPreprocessorGeneratedSourceProvenanceTests;
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{
			FAngelscriptEngineScope EngineScope(Engine);

			int32 ReplacementCount = 0;
			const FDelegateHandle HookHandle =
				FAngelscriptPreprocessor::OnPostProcessCode.AddLambda(
					[&ReplacementCount](FAngelscriptPreprocessor& Preprocessor)
					{
						for (FAngelscriptPreprocessor::FFile& File
							: Preprocessor.Files)
						{
							ReplacementCount += File.ProcessedCode.ReplaceInline(
								TEXT("CACHE_EXTERNAL_VALUE"),
								TEXT("7"),
								ESearchCase::CaseSensitive);
						}
					});
			ON_SCOPE_EXIT
			{
				FAngelscriptPreprocessor::OnPostProcessCode.Remove(HookHandle);
			};

			FFixtureFile File(
				TEXT("Tests/Preprocessor/SourceProvenance/PostProcessHook.as"),
				TEXT(R"AS(
class FCachePayload
{
	int Count;
}

int GetCacheAnswer()
{
	return CACHE_EXTERNAL_VALUE;
}
			)AS"));
			const FPreprocessSession Session = RunPreprocessSession(Engine, File);
			AssertPreprocessSucceeded(*TestRunner, Session.Result);
			AssertModuleCount(*TestRunner, Session.Result, 1);
			AssertNoDiagnostics(*TestRunner, Session.Result);
			ASSERT_THAT(AreEqual(1, ReplacementCount));

			const FAngelscriptModuleDesc* const Module = AssertModuleExists(
				*TestRunner,
				Session.Result,
				TEXT("Tests.Preprocessor.SourceProvenance.PostProcessHook"));
			ASSERT_THAT(IsNotNull(Module));
			if (Module == nullptr)
			{
				return;
			}
			ASSERT_THAT(AreEqual(1, Module->Code.Num()));
			if (Module->Code.Num() != 1)
			{
				return;
			}

			const FAngelscriptModuleDesc::FCodeSection& Section = Module->Code[0];
			ASSERT_THAT(IsTrue(Section.Code.Contains(TEXT("return 7;"))));
			ASSERT_THAT(IsFalse(Section.Code.Contains(
				TEXT("CACHE_EXTERNAL_VALUE"))));

			for (const FAngelscriptProcessedSourceProvenanceRange& Range
				: Section.SourceProvenance)
			{
				ASSERT_THAT(IsTrue(Range.ProcessedCodeUnitOffset >= 0));
				ASSERT_THAT(IsTrue(Range.ProcessedCodeUnitLength > 0));
				ASSERT_THAT(IsTrue(
					Range.ProcessedCodeUnitOffset <= Section.Code.Len()));
				ASSERT_THAT(IsTrue(
					Range.ProcessedCodeUnitLength
						<= Section.Code.Len()
							- Range.ProcessedCodeUnitOffset));
			}

			const FAngelscriptProcessedSourceProvenanceRange* const Helper =
				FindGeneratedRange(
					Section,
					EAngelscriptGeneratedSourceKind::StaticClassHelper);
			ASSERT_THAT(IsNotNull(Helper));
			if (Helper == nullptr)
			{
				return;
			}
			ASSERT_THAT(IsTrue(Section.Code.Mid(
				Helper->ProcessedCodeUnitOffset,
				Helper->ProcessedCodeUnitLength).Contains(
					TEXT("__StaticType_FCachePayload"))));
			TestRunner->AddInfo(TEXT("GeneratedProvenanceRanges Replacement1=1 AllRangesBounded=1 StaticHelperRetained=1"));
		}
	}


    void OriginalPostprocessSourceExecutesThroughRuntime()
    {
        FRuntimeLiteralFixture Owner(*TestRunner);
        if (!Owner.EnsurePreprocessOwner()) return;
        int32 ReplacementCount = 0;
        const FDelegateHandle Hook = FAngelscriptPreprocessor::OnPostProcessCode.AddLambda([&](FAngelscriptPreprocessor& Processor)
        {
            for (auto& File : Processor.Files)
                if (File.Module->ModuleName == TEXT("Tests.Preprocessor.SourceProvenance.PostProcessHook"))
                    ReplacementCount += File.ProcessedCode.ReplaceInline(TEXT("CACHE_EXTERNAL_VALUE"), TEXT("7"), ESearchCase::CaseSensitive);
        });
        ON_SCOPE_EXIT { FAngelscriptPreprocessor::OnPostProcessCode.Remove(Hook); };
        const FString Source = TEXT(R"AS(
class FCachePayload
{
	int Count;
}

int GetCacheAnswer()
{
	return CACHE_EXTERNAL_VALUE;
}
			)AS");
        FCompileObservation Observation;
        const bool Ready = Owner.Compile(FName(TEXT("Tests.Preprocessor.SourceProvenance.PostProcessHook")), TEXT("Tests/Preprocessor/SourceProvenance/PostProcessHook.as"), Source, Observation);
        if (!TestRunner->TestTrue(TEXT("Exact original postprocess program reaches Runtime Ready"), Ready)) return;
        bool Good = TestRunner->TestEqual(TEXT("Original source is rewritten once during Runtime compilation"), ReplacementCount, 1);
        Good &= ExecuteOriginalAnswer(Owner);
        if (Good) TestRunner->AddInfo(TEXT("GeneratedProvenanceRuntime OriginalSource=1 Replacement1=1 GetCacheAnswer=7"));
    }

};

TEST_CASE("AngelscriptBind.Bindings.GeneratedSourceProvenance.LiteralAssetAndSubsystemGeneratedRangesRetainHonestAnchors", "[Bindings][GeneratedSourceProvenance]")
{
	FBindFixture_RuntimeGeneratedSourceProvenanceTests_GeneratedSourceProvenance_0 FixtureInstance;
	FixtureInstance.LiteralAssetAndSubsystemGeneratedRangesRetainHonestAnchors();
}
TEST_CASE("AngelscriptBind.Bindings.GeneratedSourceProvenance.PostProcessCodeReplacementKeepsTrailingGeneratedRangesInBounds", "[Bindings][GeneratedSourceProvenance]")
{
	FBindFixture_RuntimeGeneratedSourceProvenanceTests_GeneratedSourceProvenance_0 FixtureInstance;
	FixtureInstance.PostProcessCodeReplacementKeepsTrailingGeneratedRangesInBounds();
}
TEST_CASE("AngelscriptBind.Bindings.GeneratedSourceProvenance.OriginalPostprocessSourceExecutesThroughRuntime", "[Bindings][GeneratedSourceProvenance]")
{
	FBindFixture_RuntimeGeneratedSourceProvenanceTests_GeneratedSourceProvenance_0 FixtureInstance;
	FixtureInstance.OriginalPostprocessSourceExecutesThroughRuntime();
}

}
#endif
