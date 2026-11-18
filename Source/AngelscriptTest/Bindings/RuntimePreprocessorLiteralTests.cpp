#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Preprocessor/AngelscriptPreprocessor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_module.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptSourceLiteralFile
{
struct FCompileObservation
{
    bool bUsedPreprocessor = false;
    int32 ObservedFiles = 0;
    TArray<FString> Diagnostics;
};

FString TrimLeadingNewline(FString Source)
{
    if (Source.StartsWith(TEXT("\r\n"))) Source.RightChopInline(2);
    else if (Source.StartsWith(TEXT("\n"))) Source.RightChopInline(1);
    return Source;
}

struct FRuntimeLiteralFixture
{
    FAutomationTestBase& Test;
    const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/source-literals") / Id);
    FAngelscriptRuntime PreprocessOwner;
    TUniquePtr<FAngelscriptRuntime> CompiledOwner;
    int32 CompileIndex = 0;
    FCompileObservation LastObservation;
    explicit FRuntimeLiteralFixture(FAutomationTestBase& InTest) : Test(InTest) {}
    bool EnsurePreprocessOwner()
    {
        if (PreprocessOwner.IsReady()) return true;
        const FString OwnerRoot = Root / TEXT("PreprocessOwner");
        if (!Test.TestTrue(TEXT("Preprocess owner root exists"), IFileManager::Get().MakeDirectory(*OwnerRoot, true))
            || !Test.TestTrue(TEXT("Preprocess owner bootstrap reaches disk"), FFileHelper::SaveStringToFile(TEXT("class ULiteralPreprocessOwner : UObject {}"), *(OwnerRoot / TEXT("Owner.as"))))) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(OwnerRoot);
        Request.ScriptPackageName = TEXT("/Script/ASLiteralPreprocess_") + Id;
        PreprocessOwner.Start(Request);
        return Test.TestTrue(TEXT("New Runtime owns preprocessor context"), PreprocessOwner.IsReady());
    }
    FAngelscriptEngine* PreprocessContext() const { return FAngelscriptEngine::TryGetByScriptEngine(PreprocessOwner.GetScriptEngine()); }
    void ResetDiagnostics() { if (auto* Owner = PreprocessContext()) Owner->ResetDiagnostics(); }
    void StopCompiled()
    {
        if (CompiledOwner)
        {
            CompiledOwner->Stop();
            Test.TestEqual(TEXT("Literal compilation releases its owned SDK"), CompiledOwner->GetNativeEngineReleaseCount(), CompiledOwner->GetNativeEngineCreateCount());
            CompiledOwner.Reset();
        }
    }
    void DiscardModule(const FString&) { StopCompiled(); }
    bool Compile(FName ModuleName, const FString& RelativePath, const FString& Source, FCompileObservation& Observation)
    {
        StopCompiled(); Observation = FCompileObservation();
        const FString CompileRoot = Root / FString::Printf(TEXT("Compile-%d"), ++CompileIndex);
        const FString AbsolutePath = FPaths::ConvertRelativePathToFull(CompileRoot / RelativePath);
        if (!Test.TestTrue(TEXT("Original literal path stays inside compile root"), FPaths::IsUnderDirectory(AbsolutePath, CompileRoot))
            || !Test.TestTrue(TEXT("Original literal nested directory exists"), IFileManager::Get().MakeDirectory(*FPaths::GetPath(AbsolutePath), true))
            || !Test.TestTrue(TEXT("Original literal source reaches disk"), FFileHelper::SaveStringToFile(TrimLeadingNewline(Source), *AbsolutePath))) return false;
        CompiledOwner = MakeUnique<FAngelscriptRuntime>();
        const FDelegateHandle Hook = FAngelscriptPreprocessor::OnPostProcessCode.AddLambda([&](FAngelscriptPreprocessor& Processor)
        {
            const auto Summary = Processor.GetSummary();
            for (const auto& File : Summary.Files)
                if (FPaths::IsSamePath(File.AbsoluteFilename, AbsolutePath) && File.ModuleName == ModuleName.ToString()
                    && File.ProcessedCodeCharacterCount > 0 && Summary.Stage == EAngelscriptPreprocessorSummaryStage::PostProcessCode)
                { Observation.bUsedPreprocessor = true; ++Observation.ObservedFiles; }
        });
        ON_SCOPE_EXIT { FAngelscriptPreprocessor::OnPostProcessCode.Remove(Hook); };
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(CompileRoot);
        Request.ScriptPackageName = FString::Printf(TEXT("/Script/ASSourceLiteral_%s_%d"), *Id, CompileIndex);
        CompiledOwner->Start(Request);
        const FString Diagnostic = CompiledOwner->GetDiagnostic();
        if (!Diagnostic.IsEmpty()) Observation.Diagnostics.Add(Diagnostic);
        LastObservation = Observation;
        Test.TestTrue(TEXT("Compilation observed actual preprocessing for the original file"), Observation.bUsedPreprocessor);
        Test.TestEqual(TEXT("Compilation observed the target file exactly once"), Observation.ObservedFiles, 1);
        Test.TestFalse(TEXT("Source literal tests keep legacy Runtime dormant"), FAngelscriptEngine::IsInitialized());
        if (!CompiledOwner->IsReady())
        {
            Test.TestEqual(TEXT("Malformed literal fails Runtime compilation"), CompiledOwner->GetState(), EAngelscriptRuntimeState::Failed);
            Test.TestEqual(TEXT("Malformed literal publishes no modules"), CompiledOwner->GetPublishedModuleCount(), 0);
            Test.TestNull(TEXT("Malformed literal SDK is released"), CompiledOwner->GetScriptEngine());
            Test.TestTrue(TEXT("Malformed literal diagnostic identifies original source"), Diagnostic.Contains(FPaths::GetCleanFilename(RelativePath)));
            Test.AddInfo(TEXT("LiteralCompileDiagnostic Path=") + RelativePath + TEXT(" ") + Diagnostic);
            Test.AddInfo(TEXT("LiteralCompileRejected Path=") + RelativePath + TEXT(" PreprocessObserved=1 NoPublication=1"));
        }
        return CompiledOwner->IsReady();
    }
    ~FRuntimeLiteralFixture()
    {
        StopCompiled(); PreprocessOwner.Stop();
        Test.TestEqual(TEXT("Preprocess owner releases its SDK"), PreprocessOwner.GetNativeEngineReleaseCount(), PreprocessOwner.GetNativeEngineCreateCount());
    }
};

namespace PreprocessorTestHelpers
{
    struct FFixtureFile
    {
        FString RelativePath, AbsolutePath;
        FFixtureFile(const FString& Relative, const FString& Source) : RelativePath(Relative)
        {
            const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/source-literal-preprocess") / FGuid::NewGuid().ToString(EGuidFormats::Digits));
            AbsolutePath = FPaths::ConvertRelativePathToFull(Root / Relative);
            check(FPaths::IsUnderDirectory(AbsolutePath, Root));
            check(IFileManager::Get().MakeDirectory(*FPaths::GetPath(AbsolutePath), true));
            check(FFileHelper::SaveStringToFile(TrimLeadingNewline(Source), *AbsolutePath));
        }
    };
    struct FResult
    {
        bool bSuccess = false;
        TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
        TArray<FAngelscriptEngine::FDiagnostic> AllDiagnostics;
        FAngelscriptModuleDesc* FindModule(const FString& Name) const
        { for (const auto& Module : Modules) if (Module->ModuleName == Name) return &Module.Get(); return nullptr; }
        FString JoinedCode(const FAngelscriptModuleDesc& Module) const
        { FString Code; for (const auto& Section : Module.Code) { if (!Code.IsEmpty()) Code += TEXT("\n"); Code += Section.Code; } return Code; }
    };
    FResult RunPreprocess(FRuntimeLiteralFixture& Fixture, const FFixtureFile& File)
    {
        FResult Result; if (!Fixture.EnsurePreprocessOwner()) return Result;
        auto* Owner = Fixture.PreprocessContext(); if (!Fixture.Test.TestNotNull(TEXT("Borrowed literal preprocessor context"), Owner)) return Result;
        FAngelscriptEngineScope Scope(*Owner); Owner->ResetDiagnostics();
        TGuardValue<bool> AutomaticImports(Owner->bUseAutomaticImportMethod, false);
        FAngelscriptPreprocessor Processor(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
        Processor.AddFile(File.RelativePath, File.AbsolutePath);
        Result.bSuccess = Processor.Preprocess(); Result.Modules = Processor.GetModulesToCompile();
        for (const auto& Pair : Owner->Diagnostics) Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
        return Result;
    }
    void LogProcessedCode(const FResult& Result, const FString& Label)
    {
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/source-literal-output") / FGuid::NewGuid().ToString(EGuidFormats::Digits));
        IFileManager::Get().MakeDirectory(*Root, true);
        for (int32 Index = 0; Index < Result.Modules.Num(); ++Index)
            FFileHelper::SaveStringToFile(Result.JoinedCode(Result.Modules[Index].Get()), *(Root / FString::Printf(TEXT("%s-%d.as"), *Label, Index)));
    }
    bool AssertPreprocessSucceeded(FAutomationTestBase& Test, const FResult& Result) { return Test.TestTrue(TEXT("Preprocessing should succeed"), Result.bSuccess); }
    bool AssertModuleCount(FAutomationTestBase& Test, const FResult& Result, int32 Count) { return Test.TestEqual(TEXT("Module count should match expected"), Result.Modules.Num(), Count); }
    bool AssertNoDiagnostics(FAutomationTestBase& Test, const FResult& Result) { return Test.TestEqual(TEXT("Should emit no diagnostics"), Result.AllDiagnostics.Num(), 0); }
    FAngelscriptModuleDesc* AssertModuleExists(FAutomationTestBase& Test, const FResult& Result, const FString& Name)
    { auto* Module = Result.FindModule(Name); Test.TestNotNull(*FString::Printf(TEXT("Module '%s' should exist"), *Name), Module); return Module; }
}

bool CompileModuleWithSummary(FRuntimeLiteralFixture* Fixture, ECompileType Type, FName Module, const FString& Path,
    const FString& Source, bool UsePreprocessor, FCompileObservation& Summary, bool)
{
    if (!Fixture || !Fixture->Test.TestEqual(TEXT("Retained initial compile request uses SoftReloadOnly"), Type, ECompileType::SoftReloadOnly)
        || !Fixture->Test.TestTrue(TEXT("Retained original requests preprocessing"), UsePreprocessor)) return false;
    return Fixture->Compile(Module, Path, Source, Summary);
}

bool ExecuteIntFunction(FRuntimeLiteralFixture* Fixture, const FString&, FName ModuleName, const FString& Declaration, int32& Out)
{
    if (!Fixture || !Fixture->CompiledOwner || !Fixture->CompiledOwner->IsReady()) return false;
    asIScriptEngine* SDK = Fixture->CompiledOwner->GetScriptEngine();
    auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
    const auto Desc = Owner ? Owner->GetModuleByModuleName(ModuleName.ToString()) : nullptr;
    if (!Owner || !Desc.IsValid() || !Desc->ScriptModule || Declaration != TEXT("int Entry()")) return false;
    asIScriptFunction* Function = nullptr;
    for (asUINT Index = 0; Index < Desc->ScriptModule->GetFunctionCount(); ++Index)
    {
        auto* Candidate = Desc->ScriptModule->GetFunctionByIndex(Index);
        if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "Entry") || Candidate->GetParamCount() != 0
            || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType()) continue;
        const char* Namespace = Candidate->GetNamespace(); if (Namespace && *Namespace) continue;
        if (Function) { Fixture->Test.AddError(TEXT("Ambiguous literal Entry")); return false; }
        Function = Candidate;
    }
    if (!Fixture->Test.TestNotNull(TEXT("Original literal int Entry() is published"), Function)) return false;
    FAngelscriptEngineScope Scope(*Owner);
    asIScriptContext* Context = SDK->CreateContext(); if (!Context) return false;
    ON_SCOPE_EXIT { Context->Release(); };
    if (Context->Prepare(Function) < 0 || Context->Execute() != asEXECUTION_FINISHED) return false;
    Out = int32(Context->GetReturnDWord());
    Fixture->Test.AddInfo(FString::Printf(TEXT("LiteralRoundTrip Module=%s Entry=%d PreprocessObserved=%d"), *ModuleName.ToString(), Out, Fixture->LastObservation.bUsedPreprocessor ? 1 : 0));
    return true;
}

TEST_CLASS_WITH_FLAGS(SourceLiterals, "Angelscript.UnitTest.Runtime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{

	TEST_METHOD(NameLiteralRoundTrip)
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		static const FName ModuleName(TEXT("Tests.Preprocessor.Literals.NameLiteralRoundTrip"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Literals/NameLiteralRoundTrip.as");
		const FString ScriptSource = TEXT(R"AS(
int Entry()
{
	FName A = n"Alpha";
	FName B = n"Alpha";
	FName C = n"Beta";
	return A == B && A != C ? 42 : 0;
}
)AS");

		FFixtureFile File(RelativeScriptPath, ScriptSource);
		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("NameLiteralRoundTrip"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.Literals.NameLiteralRoundTrip"));
		if (Module != nullptr)
		{
			const FString Code = Result.JoinedCode(*Module);
			ASSERT_THAT(IsFalse(Code.Contains(TEXT("n\"Alpha\"")), TEXT("Should remove n\"Alpha\" text")));
			ASSERT_THAT(IsFalse(Code.Contains(TEXT("n\"Beta\"")), TEXT("Should remove n\"Beta\" text")));
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("__STATIC_NAME(")), TEXT("Should contain __STATIC_NAME references")));
			ASSERT_THAT(IsTrue(
				Code.Contains(TEXT(", \"Alpha\")")),
				TEXT("Static-name lowering should carry canonical Alpha text")));
			ASSERT_THAT(IsTrue(
				Code.Contains(TEXT(", \"Beta\")")),
				TEXT("Static-name lowering should carry canonical Beta text")));

			// Count __STATIC_NAME occurrences
			TArray<int32> Indices = ExtractStaticNameIndices(Code);
			ASSERT_THAT(AreEqual(3, Indices.Num(), TEXT("Should have 3 static name refs")));
			if (Indices.Num() == 3)
			{
				ASSERT_THAT(AreEqual(Indices[1], Indices[0], TEXT("Duplicate Alpha refs share index")));
				ASSERT_THAT(IsTrue(Indices[2] != Indices[0], TEXT("Beta has different index")));
			}
		}

		// Compile and execute
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Should use preprocessor")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("No compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Should execute")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(42, EntryResult, TEXT("Name equality check → 42")));
		}

		}
	}

	TEST_METHOD(PrefixedLiteralsRequireTokenBoundary)
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		struct FBoundaryCase
		{
			const TCHAR* Label;
			const TCHAR* RelativePath;
			const TCHAR* Source;
			const TCHAR* PreservedToken;
			const TCHAR* UnexpectedRewrite;
			int32 ErrorRow;
		};

		const TArray<FBoundaryCase> Cases = {
			{
				TEXT("Name literal boundary"),
				TEXT("Tests/Preprocessor/Literals/PrefixedNameBoundary.as"),
				TEXT("void Probe()\n{\n    Actionn\"Tag\";\n}\n"),
				TEXT("Actionn\"Tag\""),
				TEXT("__STATIC_NAME("),
				3
			},
			{
				TEXT("Format string boundary"),
				TEXT("Tests/Preprocessor/Literals/PrefixedFormatBoundary.as"),
				TEXT("void Probe()\n{\n    Valuef\"{123}\";\n}\n"),
				TEXT("Valuef\"{123}\""),
				TEXT("(FString()"),
				3
			}
		};

		for (const FBoundaryCase& Case : Cases)
		{
			FFixtureFile File(Case.RelativePath, Case.Source);
			auto Result = RunPreprocess(Engine, File);
			LogProcessedCode(Result, *FString::Printf(TEXT("PrefixedBoundary_%s"), Case.Label));

			AssertPreprocessSucceeded(*TestRunner, Result);
			AssertModuleCount(*TestRunner, Result, 1);

			const FAngelscriptModuleDesc* Module = Result.Modules.Num() > 0 ? &Result.Modules[0].Get() : nullptr;
			if (Module != nullptr)
			{
				const FString Code = Result.JoinedCode(*Module);
				ASSERT_THAT(IsTrue(
					Code.Contains(Case.PreservedToken),
					FString::Printf(TEXT("%s: should preserve malformed token"), Case.Label)));
				ASSERT_THAT(IsFalse(
					Code.Contains(Case.UnexpectedRewrite),
					FString::Printf(TEXT("%s: should NOT rewrite to helper"), Case.Label)));
			}

			// Verify it fails at compile time (not preprocess)
			Engine.ResetDiagnostics();
			FCompileObservation Summary;
			FString FixtureModuleName = FPaths::ChangeExtension(FString(Case.RelativePath), TEXT(""))
				.Replace(TEXT("/"), TEXT("."));
			const bool bCompiled = CompileModuleWithSummary(
				&Engine, ECompileType::SoftReloadOnly, FName(*FixtureModuleName),
				Case.RelativePath, Case.Source, true, Summary, true);

			ASSERT_THAT(IsFalse(
				bCompiled,
				FString::Printf(TEXT("%s: should fail at compile"), Case.Label)));
			ASSERT_THAT(IsTrue(
				Summary.Diagnostics.Num() > 0,
				FString::Printf(TEXT("%s: should have compile diagnostics"), Case.Label)));

			Engine.DiscardModule(*FixtureModuleName);
		}

		}
	}

	TEST_METHOD(FormatStringExpansion)
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		static const FName ModuleName(TEXT("Tests.Preprocessor.Literals.FormatStringExpansion"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Literals/FormatStringExpansion.as");
		const FString ScriptSource = TEXT(R"AS(
FString BuildGreeting(FString Name)
{
	return f"Hello {Name}!";
}
int Entry()
{
	return BuildGreeting("World").Len();
}
)AS");

		FFixtureFile File(RelativeScriptPath, ScriptSource);
		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("FormatStringExpansion"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.Literals.FormatStringExpansion"));
		if (Module != nullptr)
		{
			const FString Code = Result.JoinedCode(*Module);
			// The f"..." syntax should be rewritten — original text removed
			ASSERT_THAT(IsFalse(Code.Contains(TEXT("f\"Hello {Name}!\"")), TEXT("Should remove f\"...\" text")));
			// Should contain string concatenation or FString construction
			ASSERT_THAT(IsTrue(
				Code.Contains(TEXT("FString()")) || Code.Contains(TEXT("\"Hello \""))
				|| Code.Contains(TEXT("Name")),
				TEXT("Should contain rewritten string code")));
		}

		// Compile and execute
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Should use preprocessor")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Should execute")));
		if (bExecuted)
		{
			// "Hello World!" = 12 chars
			ASSERT_THAT(AreEqual(12, EntryResult, TEXT("f-string should produce 'Hello World!' → Len 12")));
		}

		}
	}

private:
	static TArray<int32> ExtractStaticNameIndices(const FString& ProcessedCode)
	{
		static const FString Marker(TEXT("__STATIC_NAME("));
		TArray<int32> Indices;
		int32 SearchFrom = 0;
		while (true)
		{
			const int32 MarkerIndex = ProcessedCode.Find(Marker, ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchFrom);
			if (MarkerIndex == INDEX_NONE) break;
			const int32 NumberStart = MarkerIndex + Marker.Len();
			const int32 NumberEnd = ProcessedCode.Find(TEXT(")"), ESearchCase::CaseSensitive, ESearchDir::FromStart, NumberStart);
			if (NumberEnd == INDEX_NONE) break;
			Indices.Add(FCString::Atoi(*ProcessedCode.Mid(NumberStart, NumberEnd - NumberStart)));
			SearchFrom = NumberEnd + 1;
		}
		return Indices;
	}
};
}
#endif
