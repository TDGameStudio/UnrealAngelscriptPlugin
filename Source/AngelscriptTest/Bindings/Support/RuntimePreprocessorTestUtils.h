#pragma once
#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Core/AngelscriptSourceProvider.h"
#include "frontend/Unreal/AngelscriptFrontendContext.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_module.h"
#include "as_context.h"
#include "as_builder.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/Basic/as_diagnostic_renderer.h"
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
    FAngelscriptEngine PreprocessOwner;
    TUniquePtr<FAngelscriptEngine> CompiledOwner;
    int32 CompileIndex = 0;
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
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(OwnerRoot);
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
        CompiledOwner = MakeUnique<FAngelscriptEngine>();
        const FDelegateHandle Hook = FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
        {
            if (Event.Type != EAngelscriptCompilationEventType::PreprocessPostProcessCode) return;
            const auto& Summary = Event.PreprocessorSummary;
            for (const auto& File : Summary.Files)
                if (FPaths::IsSamePath(File.AbsoluteFilename, AbsolutePath) && File.ModuleName == ModuleName.ToString()
                    && File.ProcessedCodeCharacterCount > 0 && Summary.Stage == EAngelscriptPreprocessorSummaryStage::PostProcessCode)
                { Observation.bUsedPreprocessor = true; ++Observation.ObservedFiles; }
        });
        ON_SCOPE_EXIT { FAngelscriptCompilationEvents::UnregisterListener(Hook); };
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(CompileRoot);
        Request.ScriptPackageName = FString::Printf(TEXT("/Script/ASSourceLiteral_%s_%d"), *Id, CompileIndex);
        CompiledOwner->Start(Request);
        const FString Diagnostic = CompiledOwner->GetDiagnostic();
        if (!Diagnostic.IsEmpty()) Observation.Diagnostics.Add({Diagnostic, CompiledOwner->GetState() == EAngelscriptEngineState::Failed});
        Observation.CompileResult = CompiledOwner->IsReady() ? ECompileResult::FullyHandled : ECompileResult::Error;
        if (Diagnostic.Contains(TEXT("Preprocess failed: "))
            && Diagnostic.Contains(FPaths::GetCleanFilename(RelativePath)))
        {
            Observation.bObservedPreprocessFailureStage = true;
            if (!Observation.bUsedPreprocessor
                && CompiledOwner->GetStartupFailureStage() == EAngelscriptEngineState::Preprocessing
                && CompiledOwner->GetDiscoveredSourceCount() == 1)
            {
                Observation.bUsedPreprocessor = true;
                Observation.ObservedFiles = CompiledOwner->GetDiscoveredSourceCount();
                Test.AddInfo(TEXT("LiteralPreprocessFailure Path=") + RelativePath + TEXT(" Stage=Preprocessing PreprocessObserved=1 NoPublication=1"));
            }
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
            Test.TestEqual(TEXT("Malformed literal fails Runtime compilation"), CompiledOwner->GetState(), EAngelscriptEngineState::Failed);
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
        if (!Test.TestEqual(TEXT("Compile request is soft initial compile"), Type, ECompileType::SoftReloadOnly)) return ECompileResult::Error;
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
        StopCompiled(); CompiledOwner = MakeUnique<FAngelscriptEngine>();
        int32 ObservedSourceCount = 0;
        const FDelegateHandle Hook = FAngelscriptCompilationEvents::RegisterListener([&](const FAngelscriptCompilationEvent& Event)
        {
            if (Event.Type != EAngelscriptCompilationEventType::PreprocessPostProcessCode) return;
            for (const auto& File : Event.PreprocessorSummary.Files)
                for (const auto& ExpectedPath : SourceFiles)
                    if (FPaths::IsSamePath(File.AbsoluteFilename, ExpectedPath)) ++ObservedSourceCount;
        });
        ON_SCOPE_EXIT { FAngelscriptCompilationEvents::UnregisterListener(Hook); };
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(CompileRoot);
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
        {
            FString Code;
            for (const auto& Section : Module.Code)
            {
                FString SectionText = Section.Code;
                if (SectionText.IsEmpty() && Section.PrebuiltUtf8Source.IsValid())
                {
                    const FUtf8String& Utf8 = Section.PrebuiltUtf8Source->GetSourceText();
                    SectionText = FString(UTF8_TO_TCHAR(reinterpret_cast<const char*>(*Utf8)));
                }
                if (!Code.IsEmpty() && !SectionText.IsEmpty()) Code += TEXT("\n");
                Code += SectionText;
            }
            return Code;
        }
    };

    inline bool RunSinglePassOnSources(
        FAngelscriptEngine* Owner,
        const FAngelscriptPreprocessorContext& BaseContext,
        TConstArrayView<FAngelscriptSource> Sources,
        IAngelscriptSourceProvider* SourceProvider,
        TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules,
        TArray<FAngelscriptEngine::FDiagnostic>* OutDiagnostics = nullptr,
        FString* OutError = nullptr,
        TArray<TUniquePtr<asCBuilder>>* OutBuilders = nullptr,
        bool bCompileToByteCode = false)
    {
        OutModules.Reset();
        if (OutBuilders) OutBuilders->Reset();

        FAngelscriptPreprocessorContext Context = BaseContext;
        TArray<FAngelscriptEngine::FDiagnostic> LocalDiagnostics;
        auto PreviousSink = Context.DiagnosticSink;
        Context.DiagnosticSink = [PreviousSink, &LocalDiagnostics](const FString& File, const FAngelscriptEngine::FDiagnostic& Diag)
        {
            LocalDiagnostics.Add(Diag);
            if (PreviousSink)
            {
                PreviousSink(File, Diag);
            }
        };

        TArray<FAngelscriptRawModuleBuildInput> RawInputs;
        RawInputs.Reserve(Sources.Num());
        for (const FAngelscriptSource& Source : Sources)
        {
            RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Source, false });
        }

        FString ShellError;
        if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(RawInputs, SourceProvider, OutModules, ShellError, &Context))
        {
            if (OutError) *OutError = ShellError;
            if (OutDiagnostics) OutDiagnostics->Append(LocalDiagnostics);
            return false;
        }

        const TMap<FString, bool> FlagMap = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(Context);
        asCScriptEngine* ScriptEngine = Owner ? static_cast<asCScriptEngine*>(Owner->GetScriptEngine()) : nullptr;
        const asCDefinitions* HostGraph = nullptr;
        if (ScriptEngine != nullptr)
        {
            for (const asCDefinitions* Defs : ScriptEngine->GetRegisteredDefinitions())
            {
                if (Defs != nullptr && Defs->IsFrozen()
                    && Defs->GetOptions().Kind == asETypeInfoKind::HostProcess
                    && Defs->GetIdentityContext() != nullptr)
                {
                    HostGraph = Defs;
                    break;
                }
            }
        }
        const auto HostContext = (HostGraph != nullptr) ? HostGraph->GetIdentityContext() : nullptr;
        asSTypeContextOptions TypeOpts = HostContext ? HostContext->GetOptions() : asSTypeContextOptions{};
        if (ScriptEngine != nullptr)
        {
            TypeOpts.UseCharacterLiterals = ScriptEngine->GetEngineProperty(asEP_USE_CHARACTER_LITERALS) != 0;
        }
        TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> TypeContext = HostContext
            ? MakeShared<asCTypeContext, ESPMode::ThreadSafe>(
                TypeOpts,
                MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(HostContext->GetIdentityRegistryOwner()))
            : MakeShared<asCTypeContext, ESPMode::ThreadSafe>(TypeOpts);

        TArray<TUniquePtr<asCBuilder>> LocalBuilders;
        LocalBuilders.Reserve(OutModules.Num());
        TArray<FAngelscriptSinglePassModuleUnit> Units;
        Units.Reserve(OutModules.Num());

        bool bAnyParseFailed = false;
        for (const TSharedRef<FAngelscriptModuleDesc>& Module : OutModules)
        {
            if (Module->Code.IsEmpty() || !Module->Code[0].PrebuiltUtf8Source.IsValid())
            {
                continue;
            }
            asSBuilderOptions Options;
            Options.StableScope = TEXT("test-single-pass:") + Module->ModuleName;
            Options.TypeContext = TypeContext;
            Options.PreprocessorFlags = FlagMap;
            Options.PreprocessorIfdefRequiresEnabled = true;
            Options.TagSourceValueStorage = true;
            Options.ReadOnlyValueParameters = true;
            Options.NativeCallableLayouts = {
                sizeof(FScriptDelegate), alignof(FScriptDelegate),
                sizeof(FMulticastScriptDelegate), alignof(FMulticastScriptDelegate)
            };
            if (HostGraph != nullptr)
            {
                Options.Dependencies.AddUnique(const_cast<asCDefinitions*>(HostGraph));
            }

            TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> BuilderSources;
            BuilderSources.Add(Module->Code[0].PrebuiltUtf8Source.ToSharedRef());
            TUniquePtr<asCBuilder> Builder = MakeUnique<asCBuilder>(BuilderSources, Options);
            if (!Builder->RunThrough(asEBuilderStage::DeclarationsCollected))
            {
                bAnyParseFailed = true;
                Module->bCompileError = true;
                const auto DiagResult = Builder->CaptureDiagnosticResult();
                for (const auto& Group : DiagResult->GetVisibleGroups())
                {
                    if (const auto* Desc = asFindDiagnosticCatalog(Group.Primary.DiagnosticID))
                    {
                        FAngelscriptEngine::FDiagnostic Diag;
                        Diag.Message = asCDiagnosticRenderer::Render(Desc->Format, Group.Primary);
                        Diag.bIsError = true;
                        asSPresumedLocation Loc;
                        if (Group.Primary.bHasLocation && DiagResult->GetSources().TryGetPresumedLocation(Group.Primary.PrimaryRange.Begin, Loc))
                        {
                            Diag.Row = int32(Loc.Line);
                            Diag.Column = int32(Loc.Column);
                        }
                        if (Owner)
                        {
                            Owner->ScriptCompileError(Module->Code[0].AbsoluteFilename, Diag);
                        }
                        LocalDiagnostics.Add(Diag);
                    }
                }
                if (OutError && OutError->IsEmpty())
                {
                    *OutError = TEXT("Builder failed to reach DeclarationsCollected");
                }
                LocalBuilders.Add(MoveTemp(Builder));
                continue;
            }

            FAngelscriptSinglePassModuleUnit& Unit = Units.AddDefaulted_GetRef();
            Unit.Module = &Module.Get();
            Unit.Builder = Builder.Get();
            Unit.RelativeFilename = Module->Code[0].RelativeFilename;
            Unit.AbsoluteFilename = Module->Code[0].AbsoluteFilename;
            LocalBuilders.Add(MoveTemp(Builder));
        }

        FString LowerError;
        bool bSucceeded = Units.IsEmpty()
            ? !bAnyParseFailed
            : FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(
                Context,
                Owner,
                Units,
                LowerError);
        if (bAnyParseFailed)
        {
            bSucceeded = false;
        }

        if (!bSucceeded && OutError)
        {
            *OutError = LowerError;
        }

        if (bSucceeded && bCompileToByteCode)
        {
            for (const TUniquePtr<asCBuilder>& Builder : LocalBuilders)
            {
                if (!Builder->RunThrough(asEBuilderStage::ByteCodeEmitted))
                {
                    bSucceeded = false;
                    if (OutError && OutError->IsEmpty())
                    {
                        *OutError = TEXT("Builder failed to reach ByteCodeEmitted");
                    }
                    break;
                }
            }
        }

        if (OutDiagnostics)
        {
            OutDiagnostics->Append(LocalDiagnostics);
        }
        if (OutBuilders)
        {
            *OutBuilders = MoveTemp(LocalBuilders);
        }
        return bSucceeded;
    }

    inline bool RunSinglePassOnFiles(
        FAngelscriptEngine* Owner,
        const FAngelscriptPreprocessorContext& Context,
        const TArray<TPair<FString, FString>>& RelativeAndAbsoluteFiles,
        TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules,
        TArray<FAngelscriptEngine::FDiagnostic>* OutDiagnostics = nullptr,
        FString* OutError = nullptr,
        TArray<TUniquePtr<asCBuilder>>* OutBuilders = nullptr)
    {
        FAngelscriptDiskSourceProvider DiskProvider;
        TArray<FAngelscriptSource> Sources;
        Sources.Reserve(RelativeAndAbsoluteFiles.Num());
        for (const TPair<FString, FString>& Entry : RelativeAndAbsoluteFiles)
        {
            Sources.Add(FAngelscriptSource::FromGameFile(Entry.Key, Entry.Value));
        }
        return RunSinglePassOnSources(Owner, Context, Sources, &DiskProvider, OutModules, OutDiagnostics, OutError, OutBuilders);
    }

    inline FResult RunPreprocess(FRuntimeLiteralFixture& Fixture, const TArray<FFixtureFile>& Files, const TMap<FString, bool>& Flags = {})
    {
        FResult Result; if (!Fixture.EnsurePreprocessOwner()) return Result;
        auto* Owner = Fixture.PreprocessContext(); if (!Fixture.Test.TestNotNull(TEXT("Borrowed literal preprocessor context"), Owner)) return Result;
        FAngelscriptEngineScope Scope(*Owner); Owner->ResetDiagnostics();
        FAngelscriptPreprocessorContext Ctx = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
        for (const auto& Flag : Flags) Ctx.PreprocessorFlags.Add(Flag.Key, Flag.Value);
        TArray<TPair<FString, FString>> FilePairs;
        FilePairs.Reserve(Files.Num());
        for (const auto& File : Files) FilePairs.Emplace(File.RelativePath, File.AbsolutePath);
        TArray<FAngelscriptEngine::FDiagnostic> LowerDiagnostics;
        Result.bSuccess = RunSinglePassOnFiles(Owner, Ctx, FilePairs, Result.Modules, &LowerDiagnostics);
        for (const auto& Pair : Owner->Diagnostics) Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
        if (Result.AllDiagnostics.IsEmpty()) Result.AllDiagnostics.Append(LowerDiagnostics);
        for (const auto& Diagnostic : Result.AllDiagnostics) if (Diagnostic.bIsError) ++Result.ErrorCount;
        return Result;
    }
    inline FResult RunPreprocess(FRuntimeLiteralFixture& Fixture, const FFixtureFile& File, const TMap<FString, bool>& Flags = {})
    {
        TArray<FFixtureFile> Files;
        Files.Add(File);
        return RunPreprocess(Fixture, Files, Flags);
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
        FResult Result;
        TArray<TUniquePtr<asCBuilder>> Builders;
    };
    inline FSession RunPreprocessSession(FRuntimeLiteralFixture& Fixture, const FFixtureFile& File, const TMap<FString, bool>& Flags = {})
    {
        FSession Session; if (!Fixture.EnsurePreprocessOwner()) return Session;
        auto* Owner = Fixture.PreprocessContext(); if (!Owner) return Session;
        FAngelscriptEngineScope Scope(*Owner); Owner->ResetDiagnostics();
        FAngelscriptPreprocessorContext Ctx = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
        for (const auto& Flag : Flags) Ctx.PreprocessorFlags.Add(Flag.Key, Flag.Value);
        TArray<TPair<FString, FString>> FilePairs;
        FilePairs.Emplace(File.RelativePath, File.AbsolutePath);
        TArray<FAngelscriptEngine::FDiagnostic> LowerDiagnostics;
        Session.Result.bSuccess = RunSinglePassOnFiles(Owner, Ctx, FilePairs, Session.Result.Modules, &LowerDiagnostics, nullptr, &Session.Builders);
        for (const auto& Pair : Owner->Diagnostics) Session.Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
        if (Session.Result.AllDiagnostics.IsEmpty()) Session.Result.AllDiagnostics.Append(LowerDiagnostics);
        for (const auto& Diagnostic : Session.Result.AllDiagnostics) if (Diagnostic.bIsError) ++Session.Result.ErrorCount;
        return Session;
    }
    inline bool AssertModuleNotDeclaresClass(FAutomationTestBase& Test, FAngelscriptModuleDesc& Module, const FString& Name)
    { return Test.TestFalse(TEXT("Failed preprocessing module has no declared class"), Module.GetClass(Name).IsValid()); }
    inline bool AssertModuleCodeNotContains(FAutomationTestBase& Test, const FResult& Result, const FAngelscriptModuleDesc& Module, const FString& Text)
    { return Test.TestFalse(TEXT("Processed module omits unexpected text"), Result.JoinedCode(Module).Contains(Text)); }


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
    {
        for (const auto& Module : Result.Modules)
            for (const auto& Section : Module->Code)
                if (!Section.Code.IsEmpty() || (Section.PrebuiltUtf8Source.IsValid() && !Section.PrebuiltUtf8Source->GetSourceText().IsEmpty())) return true;
        return false;
    }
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
