#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/CriticalSection.h"
#include "Misc/ScopeLock.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Misc/OutputDevice.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FPrintInteropWorld
    {
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World = nullptr;
        bool Create()
        {
            if (!GEngine) return false;
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASPrintInterop_")
                + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
            World = Instance->GetWorld();
            if (!World) return false;
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if (!World->SetGameMode(URL)) return false;
            World->InitializeActorsForPlay(URL);
            return World->AreActorsInitialized();
        }
        ~FPrintInteropWorld()
        {
            if (!World) return;
            if (World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if (!World->bIsTearingDown) World->BeginTearingDown();
            if (Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World);
            World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}

struct FBindFixture_RuntimePrintInteropTests_PrintInterop_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PrintInterop = FBindFixture_RuntimePrintInteropTests_PrintInterop_0;

    void PrintPreservesColorDefaultsAndUsesTheCurrentRuntimeScope()
    {
        struct FCapture : FOutputDevice
        {
            FCriticalSection Mutex;
            TArray<FString> Lines, ScriptWarnings;
            bool CanBeUsedOnAnyThread() const override { return true; }
            bool CanBeUsedOnMultipleThreads() const override { return true; }
            void Serialize(const TCHAR* Text,ELogVerbosity::Type Verbosity,const FName& Category) override
            {
                FScopeLock Lock(&Mutex);
                if(Category==FName(TEXT("LogBlueprintUserMessages"))) Lines.Add(Text);
                if(Category==FName(TEXT("LogScript")) && Verbosity<=ELogVerbosity::Warning) ScriptWarnings.Add(Text);
            }
            bool Contains(const TCHAR* Text)
            {
                FScopeLock Lock(&Mutex);
                return Lines.ContainsByPredicate([Text](const FString& Line){return Line.Contains(Text);});
            }
            bool HasNoScriptWarnings() { FScopeLock Lock(&Mutex); return ScriptWarnings.IsEmpty(); }
        } Capture;
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/print-interop")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source=TEXT(R"AS(
class ARuntimePrintProbe : AActor
{
    UPROPERTY() FLinearColor Color=FLinearColor::LucBlue;
    UFUNCTION() void Run() { Print("runtime-default-print"); Print("runtime-explicit-print",1.0f,FLinearColor(0.25f,0.5f,0.75f,1.0f)); }
}
)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("Print.as")))));
        FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASPrint_")+Id;
        FAngelscriptRuntime Runtime; Runtime.Start(Request);
        const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimePrintProbe")); ASSERT_THAT(IsNotNull(Class));
        auto* Color=FindFProperty<FStructProperty>(Class,TEXT("Color")); ASSERT_THAT(IsNotNull(Color));
        FPrintInteropWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        TStrongObjectPtr<AActor> Object(Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity));
        ASSERT_THAT(IsNotNull(Object.Get())); ASSERT_THAT(AreEqual(Fixture.World,Object->GetWorld()));
        const auto& Value=*Color->ContainerPtrToValuePtr<FLinearColor>(Object.Get());
        ASSERT_THAT(IsTrue(Value==FLinearColor(0.f,0.66f,1.f)));
        UFunction* Run=Class->FindFunctionByName(TEXT("Run")); ASSERT_THAT(IsNotNull(Run));
        GLog->AddOutputDevice(&Capture); ON_SCOPE_EXIT { GLog->RemoveOutputDevice(&Capture); };
        Object->ProcessEvent(Run,nullptr);
        ASSERT_THAT(IsTrue(Capture.Contains(TEXT("runtime-default-print"))));
        ASSERT_THAT(IsTrue(Capture.Contains(TEXT("runtime-explicit-print"))));
        ASSERT_THAT(IsTrue(Capture.HasNoScriptWarnings()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
};

TEST_CASE("AngelscriptBind.Game.PrintInterop.PrintPreservesColorDefaultsAndUsesTheCurrentRuntimeScope", "[Game][PrintInterop]")
{
	FBindFixture_RuntimePrintInteropTests_PrintInterop_0 FixtureInstance;
	FixtureInstance.PrintPreservesColorDefaultsAndUsesTheCurrentRuntimeScope();
}

#endif
