#pragma once
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"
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
namespace AngelscriptPreprocessorTestUtils
{
struct FCompileDiagnosticObservation
{
    FString Message;
    bool bIsError = false;
};
struct FCompileObservation
{
    bool bUsedPreprocessor = false;
    int32 ObservedFiles = 0;
    int32 CompiledModuleCount = 0;
    ECompileResult CompileResult = ECompileResult::Error;
    bool bObservedPreprocessFailureStage = false;
    TArray<FCompileDiagnosticObservation> Diagnostics;
};

inline FString TrimLeadingNewline(FString Source)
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
    bool bUseAutomaticImportMethod = GetDefault<UAngelscriptSettings>()->bAutomaticImports;
    bool bUseCompiledOwnerForPreprocess = false;
    FCompileObservation LastObservation;
    explicit FRuntimeLiteralFixture(FAutomationTestBase& InTest) : Test(InTest) {}
    bool EnsurePreprocessOwner()
    {
        if (bUseCompiledOwnerForPreprocess)
            return Test.TestTrue(TEXT("Warm preprocessing keeps the published seed Runtime"), CompiledOwner && CompiledOwner->IsReady());
        if (PreprocessOwner.IsReady()) return true;
        const FString OwnerRoot = Root / TEXT("PreprocessOwner");
        if (!Test.TestTrue(TEXT("Preprocess owner root exists"), IFileManager::Get().MakeDirectory(*OwnerRoot, true))
            || !Test.TestTrue(TEXT("Preprocess owner bootstrap reaches disk"), FFileHelper::SaveStringToFile(TEXT("class ULiteralPreprocessOwner : UObject {}"), *(OwnerRoot / TEXT("Owner.as"))))) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(OwnerRoot);
        Request.ScriptPackageName = TEXT("/Script/ASLiteralPreprocess_") + Id;
        PreprocessOwner.Start(Request);
        return Test.TestTrue(TEXT("New Runtime owns preprocessor context"), PreprocessOwner.IsReady());
    }
    FAngelscriptEngine* PreprocessContext() const
    {
        if (bUseCompiledOwnerForPreprocess)
            return CompiledOwner && CompiledOwner->IsReady() ? FAngelscriptEngine::TryGetByScriptEngine(CompiledOwner->GetScriptEngine()) : nullptr;
        return FAngelscriptEngine::TryGetByScriptEngine(PreprocessOwner.GetScriptEngine());
    }
    bool ShouldUseAutomaticImportMethod()
    { return EnsurePreprocessOwner() && PreprocessContext()->ShouldUseAutomaticImportMethod(); }
    asIScriptEngine* GetScriptEngine()
    { return CompiledOwner && CompiledOwner->IsReady() ? CompiledOwner->GetScriptEngine() : (EnsurePreprocessOwner() ? PreprocessContext()->GetScriptEngine() : nullptr); }
    TSharedPtr<FAngelscriptModuleDesc> GetModule(const FString& Name) const
    {
        auto* Owner = CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(CompiledOwner->GetScriptEngine()) : nullptr;
        return Owner ? Owner->GetModuleByModuleName(Name) : nullptr;
    }
    void ResetDiagnostics() { if (auto* Owner = PreprocessContext()) Owner->ResetDiagnostics(); }
    void ClearEmittedDiagnostics() { if (auto* Owner = PreprocessContext()) Owner->LastEmittedDiagnostics.Empty(); }
    TArray<TSharedRef<FAngelscriptModuleDesc>> GetActiveModules() const
    {
        auto* Owner = CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(CompiledOwner->GetScriptEngine()) : nullptr;
        return Owner ? Owner->GetActiveModules() : TArray<TSharedRef<FAngelscriptModuleDesc>>();
    }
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
        FAngelscriptEngine* const IncomingContext = FAngelscriptEngine::TryGetCurrentEngine();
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
        if (!Diagnostic.IsEmpty()) Observation.Diagnostics.Add({Diagnostic, CompiledOwner->GetState() == EAngelscriptRuntimeState::Failed});
        Observation.CompileResult = CompiledOwner->IsReady() ? ECompileResult::FullyHandled : ECompileResult::Error;
        if (!Observation.bUsedPreprocessor
            && CompiledOwner->GetStartupFailureStage() == EAngelscriptRuntimeState::Preprocessing
            && CompiledOwner->GetDiscoveredSourceCount() == 1
            && Diagnostic.StartsWith(TEXT("Preprocess failed: "))
            && Diagnostic.Contains(FPaths::GetCleanFilename(RelativePath)))
        {
            Observation.bUsedPreprocessor = true;
            Observation.bObservedPreprocessFailureStage = true;
            Observation.ObservedFiles = CompiledOwner->GetDiscoveredSourceCount();
            Test.AddInfo(TEXT("LiteralPreprocessFailure Path=") + RelativePath + TEXT(" Stage=Preprocessing PreprocessObserved=1 NoPublication=1"));
        }
        Observation.CompiledModuleCount = CompiledOwner->GetPublishedModuleCount();
        LastObservation = Observation;
        Test.TestTrue(TEXT("Compilation observed actual preprocessing for the original file"), Observation.bUsedPreprocessor);
        Test.TestEqual(TEXT("Compilation observed the target file exactly once"), Observation.ObservedFiles, 1);
        Test.TestEqual(TEXT("Compilation restores the incoming engine context"), FAngelscriptEngine::TryGetCurrentEngine(), IncomingContext);
        if (CompiledOwner->IsReady())
            Test.TestNotEqual(TEXT("Compiled Runtime owns a separate SDK from preprocessing"), CompiledOwner->GetScriptEngine(), PreprocessOwner.GetScriptEngine());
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
    ECompileResult CompileModules(ECompileType Type, const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules, TArray<TSharedRef<FAngelscriptModuleDesc>>& Out)
    {
        Out.Reset();
        if (!Test.TestEqual(TEXT("Original import compile request is soft initial compile"), Type, ECompileType::SoftReloadOnly)
            || !Test.TestFalse(TEXT("Explicit module compile disables automatic preprocessing"), bUseAutomaticImportMethod)) return ECompileResult::Error;
        const FString CompileRoot = Root / FString::Printf(TEXT("ImportCompile-%d"), ++CompileIndex);
        TSet<FString> SourceFiles;
        for (const auto& Module : Modules)
            for (const auto& Section : Module->Code)
            {
                const FString Destination = FPaths::ConvertRelativePathToFull(CompileRoot / Section.RelativeFilename);
                FString Source;
                if (!Test.TestTrue(TEXT("Original imported source path remains under Runtime root"), FPaths::IsUnderDirectory(Destination, CompileRoot))
                    || !Test.TestTrue(TEXT("Original imported raw source is readable"), FFileHelper::LoadFileToString(Source, *Section.AbsoluteFilename))
                    || !Test.TestTrue(TEXT("Imported source output directory exists"), IFileManager::Get().MakeDirectory(*FPaths::GetPath(Destination), true))
                    || !Test.TestTrue(TEXT("Original imported raw source reaches disk Runtime"), FFileHelper::SaveStringToFile(Source, *Destination))) return ECompileResult::Error;
                SourceFiles.Add(Destination);
            }
        if (!Test.TestTrue(TEXT("Import compilation has actual source files"), SourceFiles.Num() > 0)) return ECompileResult::Error;
        StopCompiled(); CompiledOwner = MakeUnique<FAngelscriptRuntime>();
        UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
        TGuardValue<bool> RuntimeImportMode(Settings->bAutomaticImports, false);
        int32 ObservedSourceCount = 0;
        const FDelegateHandle Hook = FAngelscriptPreprocessor::OnPostProcessCode.AddLambda([&](FAngelscriptPreprocessor& Processor)
        {
            for (const auto& File : Processor.GetSummary().Files)
                for (const auto& ExpectedPath : SourceFiles)
                    if (FPaths::IsSamePath(File.AbsoluteFilename, ExpectedPath)) ++ObservedSourceCount;
            Test.TestEqual(TEXT("New compiled SDK uses explicit imports"), CompiledOwner->GetScriptEngine()->GetEngineProperty(asEP_AUTOMATIC_IMPORTS), asPWORD(0));
        });
        ON_SCOPE_EXIT { FAngelscriptPreprocessor::OnPostProcessCode.Remove(Hook); };
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(CompileRoot);
        Request.ScriptPackageName = FString::Printf(TEXT("/Script/ASImportCompile_%s_%d"), *Id, CompileIndex);
        CompiledOwner->Start(Request);
        if (!CompiledOwner->IsReady()) Test.AddInfo(TEXT("ImportRuntimeStartupFailure: ") + CompiledOwner->GetDiagnostic());
        if (!Test.TestTrue(TEXT("Original import graph reaches Runtime Ready"), CompiledOwner->IsReady())) return ECompileResult::Error;
        Test.TestEqual(TEXT("Every original imported source preprocesses"), ObservedSourceCount, SourceFiles.Num());
        Test.TestEqual(TEXT("All original imported modules publish"), CompiledOwner->GetPublishedModuleCount(), Modules.Num());
        for (const auto& Input : Modules)
        {
            const auto Published = GetModule(Input->ModuleName);
            if (!Test.TestTrue(TEXT("Original module has an actual published descriptor"), Published.IsValid() && Published->ScriptModule)) return ECompileResult::Error;
            Out.Add(Published.ToSharedRef());
        }
        Test.AddInfo(FString::Printf(TEXT("ImportRuntimeCompiled Modules=%d OriginalFiles=%d ExplicitSDKImports=1"), Out.Num(), SourceFiles.Num()));
        return ECompileResult::FullyHandled;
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
        int32 ErrorCount = 0;
        TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
        TArray<FAngelscriptEngine::FDiagnostic> AllDiagnostics;
        FAngelscriptModuleDesc* FindModule(const FString& Name) const
        { for (const auto& Module : Modules) if (Module->ModuleName == Name) return &Module.Get(); return nullptr; }
        FString ModuleOrder() const
        { return FString::JoinBy(Modules, TEXT(" -> "), [](const auto& Module) { return Module->ModuleName; }); }
        FString JoinedCode(const FAngelscriptModuleDesc& Module) const
        { FString Code; for (const auto& Section : Module.Code) { if (!Code.IsEmpty()) Code += TEXT("\n"); Code += Section.Code; } return Code; }
    };
    inline FResult RunPreprocess(FRuntimeLiteralFixture& Fixture, const FFixtureFile& File, const TMap<FString, bool>& Flags = {})
    {
        FResult Result; if (!Fixture.EnsurePreprocessOwner()) return Result;
        auto* Owner = Fixture.PreprocessContext(); if (!Fixture.Test.TestNotNull(TEXT("Borrowed literal preprocessor context"), Owner)) return Result;
        FAngelscriptEngineScope Scope(*Owner); Owner->ResetDiagnostics();
        TGuardValue<bool> AutomaticImports(Owner->bUseAutomaticImportMethod, false);
        FAngelscriptPreprocessor Processor(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
        for (const auto& Flag : Flags) Processor.PreprocessorFlags.Add(Flag.Key, Flag.Value);
        Processor.AddFile(File.RelativePath, File.AbsolutePath);
        Result.bSuccess = Processor.Preprocess(); Result.Modules = Processor.GetModulesToCompile();
        for (const auto& Pair : Owner->Diagnostics) Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
        for (const auto& Diagnostic : Result.AllDiagnostics) if (Diagnostic.bIsError) ++Result.ErrorCount;
        return Result;
    }
    inline void LogProcessedCode(const FResult& Result, const FString& Label)
    {
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/source-literal-output") / FGuid::NewGuid().ToString(EGuidFormats::Digits));
        IFileManager::Get().MakeDirectory(*Root, true);
        for (int32 Index = 0; Index < Result.Modules.Num(); ++Index)
            FFileHelper::SaveStringToFile(Result.JoinedCode(Result.Modules[Index].Get()), *(Root / FString::Printf(TEXT("%s-%d.as"), *Label, Index)));
    }
    inline bool AssertPreprocessSucceeded(FAutomationTestBase& Test, const FResult& Result) { return Test.TestTrue(TEXT("Preprocessing should succeed"), Result.bSuccess); }
    inline bool AssertModuleCount(FAutomationTestBase& Test, const FResult& Result, int32 Count) { return Test.TestEqual(TEXT("Module count should match expected"), Result.Modules.Num(), Count); }
    inline bool AssertErrorCount(FAutomationTestBase& Test, const FResult& Result, int32 Expected)
    {
        int32 Count = 0;
        for (const auto& Diagnostic : Result.AllDiagnostics) if (Diagnostic.bIsError) ++Count;
        return Test.TestEqual(TEXT("Error diagnostic count should match expected"), Count, Expected);
    }
    inline bool AssertNoDiagnostics(FAutomationTestBase& Test, const FResult& Result) { return Test.TestEqual(TEXT("Should emit no diagnostics"), Result.AllDiagnostics.Num(), 0); }
    inline FAngelscriptModuleDesc* AssertModuleExists(FAutomationTestBase& Test, const FResult& Result, const FString& Name)
    { auto* Module = Result.FindModule(Name); Test.TestNotNull(*FString::Printf(TEXT("Module '%s' should exist"), *Name), Module); return Module; }

    struct FSession
    {
        TUniquePtr<FAngelscriptPreprocessor> Preprocessor;
        FResult Result;
        const TArray<FAngelscriptPreprocessor::FFile>& GetFiles() const
        { check(Preprocessor); return Preprocessor->Files; }
        const FAngelscriptPreprocessor::FChunk* FindFirstChunkOfType(FAngelscriptPreprocessor::EChunkType Type) const
        {
            for (const auto& File : GetFiles())
                for (const auto& Chunk : File.ChunkedCode) if (Chunk.Type == Type) return &Chunk;
            return nullptr;
        }
        TArray<const FAngelscriptPreprocessor::FMacro*> GatherMacros() const
        {
            TArray<const FAngelscriptPreprocessor::FMacro*> Macros;
            if (Preprocessor)
                for (const auto& File : Preprocessor->Files)
                    for (const auto& Chunk : File.ChunkedCode)
                        for (const auto& Macro : Chunk.Macros) Macros.Add(&Macro);
            return Macros;
        }
    };
    inline FSession RunPreprocessSession(FRuntimeLiteralFixture& Fixture, const FFixtureFile& File)
    {
        FSession Session; if (!Fixture.EnsurePreprocessOwner()) return Session;
        auto* Owner = Fixture.PreprocessContext(); if (!Owner) return Session;
        FAngelscriptEngineScope Scope(*Owner); Owner->ResetDiagnostics();
        TGuardValue<bool> Imports(Owner->bUseAutomaticImportMethod, false);
        Session.Preprocessor = MakeUnique<FAngelscriptPreprocessor>(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
        Session.Preprocessor->AddFile(File.RelativePath, File.AbsolutePath);
        Session.Result.bSuccess = Session.Preprocessor->Preprocess();
        Session.Result.Modules = Session.Preprocessor->GetModulesToCompile();
        for (const auto& Pair : Owner->Diagnostics) Session.Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
        for (const auto& Diagnostic : Session.Result.AllDiagnostics) if (Diagnostic.bIsError) ++Session.Result.ErrorCount;
        return Session;
    }
    inline FResult RunPreprocess(FRuntimeLiteralFixture& Fixture, const TArray<FFixtureFile>& Files, const TMap<FString, bool>& Flags = {}, bool bDisableAutomaticImports = true)
    {
        FResult Result; if (!Fixture.EnsurePreprocessOwner()) return Result;
        auto* Owner = Fixture.PreprocessContext(); if (!Owner) return Result;
        FAngelscriptEngineScope Scope(*Owner); Owner->ResetDiagnostics();
        TGuardValue<bool> Imports(Owner->bUseAutomaticImportMethod, bDisableAutomaticImports ? false : Fixture.bUseAutomaticImportMethod);
        FAngelscriptPreprocessor Processor(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
        for (const auto& Flag : Flags) Processor.PreprocessorFlags.Add(Flag.Key, Flag.Value);
        for (const auto& File : Files) Processor.AddFile(File.RelativePath, File.AbsolutePath);
        Result.bSuccess = Processor.Preprocess(); Result.Modules = Processor.GetModulesToCompile();
        for (const auto& Pair : Owner->Diagnostics) Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
        for (const auto& Diagnostic : Result.AllDiagnostics) if (Diagnostic.bIsError) ++Result.ErrorCount;
        return Result;
    }
    inline bool AssertImportCount(FAutomationTestBase& Test, const FAngelscriptModuleDesc& Module, int32 Expected)
    { return Test.TestEqual(TEXT("Original imported-module count"), Module.ImportedModules.Num(), Expected); }
    inline bool AssertModuleNotDeclaresClass(FAutomationTestBase& Test, FAngelscriptModuleDesc& Module, const FString& Name)
    { return Test.TestFalse(TEXT("Failed preprocessing module has no declared class"), Module.GetClass(Name).IsValid()); }
    inline bool AssertModuleImports(FAutomationTestBase& Test, const FAngelscriptModuleDesc& Module, const FString& Name)
    { return Test.TestTrue(TEXT("Module retains the original imported module"), Module.ImportedModules.Contains(Name)); }
    inline bool AssertModuleCodeNotContains(FAutomationTestBase& Test, const FResult& Result, const FAngelscriptModuleDesc& Module, const FString& Text)
    { return Test.TestFalse(TEXT("Module code strips the original import declaration"), Result.JoinedCode(Module).Contains(Text)); }


    inline bool AssertPreprocessFailed(FAutomationTestBase& Test, const FResult& Result)
    { return Test.TestFalse(TEXT("Preprocessing should fail"), Result.bSuccess); }
    inline bool AssertModuleCodeContains(FAutomationTestBase& Test, const FResult& Result, const FAngelscriptModuleDesc& Module, const FString& Text)
    { return Test.TestTrue(TEXT("Processed module retains the expected code"), Result.JoinedCode(Module).Contains(Text)); }
    inline bool AssertDiagnosticContains(FAutomationTestBase& Test, const FResult& Result, const FString& Text)
    { return Test.TestTrue(TEXT("Actual preprocessing diagnostic contains expected message"), Result.AllDiagnostics.ContainsByPredicate([&](const auto& D) { return D.Message.Contains(Text); })); }
    inline bool AssertDiagnosticNotContains(FAutomationTestBase& Test, const FResult& Result, const FString& Text)
    { return Test.TestFalse(TEXT("Actual preprocessing diagnostic excludes unexpected message"), Result.AllDiagnostics.ContainsByPredicate([&](const auto& D) { return D.Message.Contains(Text); })); }
    inline bool AssertDiagnosticAt(FAutomationTestBase& Test, const FResult& Result, const FString& Text, int32 Row, int32 Column = 1)
    {
        const auto* Found = Result.AllDiagnostics.FindByPredicate([&](const auto& D) { return D.Message.Contains(Text); });
        if (!Test.TestNotNull(TEXT("Actual preprocessing diagnostic exists"), Found)) return false;
        bool Good = Test.TestEqual(TEXT("Original diagnostic row"), Found->Row, Row);
        Good &= Test.TestEqual(TEXT("Original diagnostic column"), Found->Column, Column);
        return Good;
    }
    inline bool ContainsCompilableCode(const FResult& Result)
    { for (const auto& Module : Result.Modules) for (const auto& Section : Module->Code) if (!Section.Code.IsEmpty()) return true; return false; }
    inline bool AssertNoCompilableCode(FAutomationTestBase& Test, const FResult& Result)
    { return Test.TestFalse(TEXT("Failed preprocessing leaves no compilable code"), ContainsCompilableCode(Result)); }

}

inline bool CompileModuleWithSummary(FRuntimeLiteralFixture* Fixture, ECompileType Type, FName Module, const FString& Path,
    const FString& Source, bool UsePreprocessor, FCompileObservation& Summary, bool = false)
{
    if (!Fixture || !Fixture->Test.TestTrue(TEXT("Retained initial compile request is full or soft"), Type == ECompileType::SoftReloadOnly || Type == ECompileType::FullReload)
        || !Fixture->Test.TestTrue(TEXT("Retained original requests preprocessing"), UsePreprocessor)) return false;
    return Fixture->Compile(Module, Path, Source, Summary);
}

inline bool ExecuteIntFunction(FRuntimeLiteralFixture* Fixture, const FString&, FName ModuleName, const FString& Declaration, int32& Out)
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


}
#endif
