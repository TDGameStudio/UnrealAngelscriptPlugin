#include "Framework/RuntimeCompilationTestOwner.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

struct FAngelscriptRuntimeTestOwner::FState
{
    FAngelscriptRuntime Runtime;
    FAngelscriptEngine* Context = nullptr;
};

FAngelscriptRuntimeTestOwner::FAngelscriptRuntimeTestOwner() = default;
FAngelscriptRuntimeTestOwner::~FAngelscriptRuntimeTestOwner() = default;
FAngelscriptRuntimeTestOwner::FAngelscriptRuntimeTestOwner(FAngelscriptRuntimeTestOwner&&) noexcept = default;
FAngelscriptRuntimeTestOwner& FAngelscriptRuntimeTestOwner::operator=(FAngelscriptRuntimeTestOwner&&) noexcept = default;

FAngelscriptRuntimeTestOwner FAngelscriptRuntimeTestOwner::Create(FString& OutDiagnostic)
{
    OutDiagnostic.Reset();
    FAngelscriptRuntimeTestOwner Owner;
    Owner.State = MakeUnique<FState>();
    const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
        / TEXT("AgentTemp/ue-integration/native-compilation") / Id);
    if (!IFileManager::Get().MakeDirectory(*Root, true)
        || !FFileHelper::SaveStringToFile(TEXT("void RuntimeCompilationAnchor() {}\n"), *(Root / TEXT("RuntimeCompilationAnchor.as"))))
    {
        OutDiagnostic = TEXT("Could not write the compilation runtime's source fixture.");
        return {};
    }
    FAngelscriptRuntimeStartupRequest Request{true, true};
    Request.SourceRoots.Add(Root);
    Request.ScriptPackageName = TEXT("/Script/AngelscriptCompilationTest_") + Id;
    Owner.State->Runtime.Start(Request);
    if (!Owner.State->Runtime.IsReady())
    {
        OutDiagnostic = Owner.State->Runtime.GetDiagnostic();
        return {};
    }
    Owner.State->Context = FAngelscriptEngine::TryGetByScriptEngine(Owner.State->Runtime.GetScriptEngine());
    if (!Owner.State->Context || Owner.State->Runtime.GetNativeEngineCreateCount() != 1
        || !Owner.State->Context->GetPackageInstance())
    {
        OutDiagnostic = TEXT("The Runtime did not publish one owned SDK and a usable compilation context.");
        return {};
    }
    return Owner;
}

FAngelscriptEngine* FAngelscriptRuntimeTestOwner::Get() const
{
    return State ? State->Context : nullptr;
}

void FAngelscriptRuntimeTestOwner::Reset()
{
    State.Reset();
}
#endif
