#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Bindings/Support/RuntimeAutomaticStartupProbe.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptRuntimeModule.h"
#include "Core/AngelscriptSubsystem.h"
#include "ClassGenerator/ASClass.h"
#include "DirectoryWatcherModule.h"
#include "IDirectoryWatcher.h"
#include "Editor.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptActor.h"
#include "Engine/LevelScriptBlueprint.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/Package.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#define ASTEST_AS(Source) TEXT(Source)
namespace
{
    namespace AngelscriptPIETestUtils
    {
        UWorld* FindPIEWorld()
        {
            if (GEditor && GEditor->PlayWorld) return GEditor->PlayWorld;
            if (GEngine) for (const FWorldContext& Context : GEngine->GetWorldContexts())
                if (Context.WorldType == EWorldType::PIE && Context.World()) return Context.World();
            return nullptr;
        }
        bool IsPIEWorldAlive() { return FindPIEWorld() != nullptr; }
        void EndPIE() { if (GEditor) GEditor->RequestEndPlayMap(); }
        bool HasExpectedGameMode(UWorld* World, UClass* Class)
        {
            AGameModeBase* GameMode = World ? World->GetAuthGameMode() : nullptr;
            return GameMode && Class && GameMode->GetClass()->IsChildOf(Class);
        }
        struct FScopedLevelScriptActorClassOverride
        {
            TSubclassOf<ALevelScriptActor> SavedClass;
            explicit FScopedLevelScriptActorClassOverride(UClass* Class)
            {
                SavedClass = GEngine->LevelScriptActorClass;
                GEngine->LevelScriptActorClass = Class;
            }
            ~FScopedLevelScriptActorClassOverride() { GEngine->LevelScriptActorClass = SavedClass; }
        };
    }
    struct FRuntimePIEReloadFixture
    {
        TUniquePtr<FAngelscriptEngine> OwnedRuntime;
        FAngelscriptEngine* Runtime = nullptr;
        asIScriptEngine* InitialSDK = nullptr;
        FString SourceFile;
        FString Root;
        bool bModuleOwned = false;
        bool bSourceChangedDuringPIE = false;
        bool bSourceChangedBeforePIE = false;
        bool bCleaned = false;
        double SourceNotificationTime = 0;
        int32 CompatibleRequests = 0;
        int32 StructuralRequests = 0;
        EAngelscriptSourceReloadResult LastResult = EAngelscriptSourceReloadResult::NotReady;
        IDirectoryWatcher* Watcher = nullptr;
        FDelegateHandle WatchHandle;
        TArray<TStrongObjectPtr<UObject>> Retained;
        FAngelscriptEngine* Context() const { return Runtime ? FAngelscriptEngine::TryGetByScriptEngine(Runtime->GetScriptEngine()) : nullptr; }
        bool SameOwner() const
        {
            return Runtime && Runtime->IsReady() && Runtime->GetScriptEngine() == InitialSDK
                && Runtime->GetNativeEngineCreateCount() == 1 && Runtime->GetNativeEngineReleaseCount() == 0
                && (!bModuleOwned || UAngelscriptSubsystem::GetPrimaryEngine() == Runtime);
        }
        bool Start(const FString& Filename, const FString& Source, FAutomationTestBase& Test)
        {
            GConfig->GetString(TEXT("AngelscriptTest.PIERequiredReload"), TEXT("SourceFile"), SourceFile, GEngineIni);
            bModuleOwned = !SourceFile.IsEmpty();
            if (bModuleOwned)
            {
                Runtime = UAngelscriptSubsystem::GetPrimaryEngine();
                Root = FPaths::GetPath(SourceFile);
                FString Disk;
                if (!Test.TestTrue(TEXT("The module fixture has the exact original V1 source"), FFileHelper::LoadFileToString(Disk, *SourceFile)
                    && Disk.Replace(TEXT("\r\n"), TEXT("\n")) == Source.Replace(TEXT("\r\n"), TEXT("\n")))) return false;
                const auto Observation = AngelscriptTest::GetRuntimeStartupObservation();
                if (!Test.TestTrue(TEXT("The configured script classes published through the real pre-engine startup"),
                    Observation.Runtime == Runtime && Observation.bPublishedBeforeEngineInit && Observation.bExpectedClassAvailable)) return false;
            }
            else
            {
                const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
                Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/pie-required") / Id);
                SourceFile = Root / Filename;
                if (!IFileManager::Get().MakeDirectory(*Root, true) || !FFileHelper::SaveStringToFile(Source, *SourceFile)) return false;
                OwnedRuntime = MakeUnique<FAngelscriptEngine>(); Runtime = OwnedRuntime.Get();
                FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
                Request.ScriptPackageName = TEXT("/Script/ASPIERequired_") + Id;
                Runtime->Start(Request);
            }
            if (!Test.TestTrue(TEXT("The new Runtime published the original disk source"), Runtime && Runtime->IsReady()))
            {
                if (Runtime) Test.AddError(Runtime->GetDiagnostic()); return false;
            }
            InitialSDK = Runtime->GetScriptEngine();
            if (bModuleOwned)
            {
                Watcher = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>(TEXT("DirectoryWatcher")).Get();
                if (!Watcher || !Watcher->RegisterDirectoryChangedCallback_Handle(Root,
                    IDirectoryWatcher::FDirectoryChanged::CreateLambda([this](const TArray<FFileChangeData>& Changes)
                    {
                        for (const auto& Change : Changes)
                        {
                            FString Path = FPaths::ConvertRelativePathToFull(Change.Filename); FPaths::NormalizeFilename(Path);
                            FString Expected = FPaths::ConvertRelativePathToFull(SourceFile); FPaths::NormalizeFilename(Expected);
                            if (Change.Action == FFileChangeData::FCA_Modified && Path.Equals(Expected, ESearchCase::IgnoreCase))
                            {
                                if (GEditor && GEditor->PlayWorld)
                                {
                                    bSourceChangedDuringPIE = true; SourceNotificationTime = FPlatformTime::Seconds();
                                }
                                else bSourceChangedBeforePIE = true;
                            }
                        }
                    }), WatchHandle, IDirectoryWatcher::IncludeDirectoryChanges)) return false;
            }
            Test.AddInfo(FString::Printf(TEXT("PIERequiredStartup ModuleOwner=%d SameSDK=1 Creates=1 Sources=%d Modules=%d SourceFile=%s"),
                bModuleOwned, Runtime->GetDiscoveredSourceCount(), Runtime->GetPublishedModuleCount(), *SourceFile));
            return SameOwner();
        }
        void Cleanup()
        {
            if (bCleaned) return;
            bCleaned = true;
            if (Watcher && WatchHandle.IsValid()) Watcher->UnregisterDirectoryChangedCallback_Handle(Root, WatchHandle);
            WatchHandle.Reset(); Watcher = nullptr;
            if (GEditor)
            {
                if (GEditor->PlayWorld) GEditor->EndPlayMap();
                else GEditor->CancelRequestPlaySession();
                // NewMap performs a world-GC leak check; release test pins first.
                Retained.Reset();
                FAutomationEditorCommonUtils::CreateNewMap();
            }
            Retained.Reset(); CollectGarbage(RF_NoFlags);
            if (OwnedRuntime) OwnedRuntime->Stop();
        }
        ~FRuntimePIEReloadFixture() { if (Watcher || OwnedRuntime) Cleanup(); }
    };
}

TEST_CLASS_WITH_FLAGS(PIEStructuralReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
    TSharedRef<FRuntimePIEReloadFixture> Owner = MakeShared<FRuntimePIEReloadFixture>();
    inline static const FString DuringPIERequiredFilename = TEXT("ASHotReloadPIEDuringRequired.as");
    inline static const FName DuringPIERequiredModuleName = TEXT("ASHotReloadPIEDuringRequired");
    inline static const FName DuringPIERequiredGameModeClassName = TEXT("AHotReloadPIEDuringRequiredGameMode");
    inline static const FName DuringPIERequiredLevelScriptClassName = TEXT("AHotReloadPIEDuringRequiredLevelScript");
    inline static const FString DuringPIESoftFilename = TEXT("ASHotReloadPIEDuringSoft.as");
    inline static const FName DuringPIESoftModuleName = TEXT("ASHotReloadPIEDuringSoft");
    inline static const FName DuringPIESoftGameModeClassName = TEXT("AHotReloadPIEDuringSoftGameMode");
    inline static const FName DuringPIESoftLevelScriptClassName = TEXT("AHotReloadPIEDuringSoftLevelScript");
    TWeakObjectPtr<ALevelScriptActor> InitialBodyActor;
    TWeakObjectPtr<UWorld> InitialBodyWorld;
    inline static const FString BeforePIEFilename = TEXT("ASHotReloadPIEBefore.as");
    inline static const FName BeforePIEModuleName = TEXT("ASHotReloadPIEBefore");
    inline static const FName BeforePIEGameModeClassName = TEXT("AHotReloadPIEBeforeGameMode");
    inline static const FName BeforePIELevelScriptClassName = TEXT("AHotReloadPIEBeforeLevelScript");
    inline static const FString AfterPIEFilename = TEXT("ASHotReloadPIEAfter.as");
    inline static const FName AfterPIEModuleName = TEXT("ASHotReloadPIEAfter");
    inline static const FName AfterPIEGameModeClassName = TEXT("AHotReloadPIEAfterGameMode");
    inline static const FName AfterPIELevelScriptClassName = TEXT("AHotReloadPIEAfterLevelScript");
    inline static const FString SequenceFilename = TEXT("ASHotReloadPIESequence.as");
    inline static const FName SequenceModuleName = TEXT("ASHotReloadPIESequence");
    inline static const FName SequenceGameModeClassName = TEXT("AHotReloadPIESequenceGameMode");
    inline static const FName SequenceLevelScriptClassName = TEXT("AHotReloadPIESequenceLevelScript");
    UClass* SequenceInitialClass = nullptr;
    TWeakObjectPtr<ALevelScriptActor> SequenceSecondActor;
    TWeakObjectPtr<UWorld> SequenceSecondWorld;
    static constexpr double DefaultTimeoutSeconds = 45.0;
    struct FPIEFixture
    {
        UClass* GameModeClass = nullptr;
        UClass* LevelScriptClass = nullptr;
        UASClass* InitialLevelScriptASClass = nullptr;
        UWorld* EditorWorld = nullptr;
        ULevelScriptBlueprint* LevelBlueprint = nullptr;
        FRequestPlaySessionParams RequestParams;
    };
    class FStartAfterSourceReady final : public IAutomationLatentCommand
    {
    public:
        FStartAfterSourceReady(FAutomationTestBase* InTest, FRequestPlaySessionParams InParams, TFunction<bool()> InReady)
            : Test(InTest), Params(MoveTemp(InParams)), Ready(MoveTemp(InReady)) {}
        bool Update() override
        {
            if (Test->HasAnyErrors()) return true;
            if (!Start)
            {
                if (!Ready()) return false;
                if (Test->HasAnyErrors()) return true;
                Start = MakeUnique<FStartPIEForAutomationCommand>(Params);
            }
            return Start->Update();
        }
    private:
        FAutomationTestBase* Test;
        FRequestPlaySessionParams Params;
        TFunction<bool()> Ready;
        TUniquePtr<FStartPIEForAutomationCommand> Start;
    };
    int32 ReadClassDefaultValue(UClass* Class) const
    {
        UObject* Object = Class ? Class->GetDefaultObject() : nullptr;
        UFunction* Function = Object ? Object->FindFunction(TEXT("GetValue")) : nullptr;
        FIntProperty* Return = Function ? CastField<FIntProperty>(Function->GetReturnProperty()) : nullptr;
        FAngelscriptEngine* Context = Owner->Context();
        if (!Context || !Return || Function->NumParms != 1 || !Object->HasAnyFlags(RF_ClassDefaultObject)) return MIN_int32;
        FStructOnScope Parameters(Function);
        FAngelscriptEngineScope Scope(*Context, Object);
        Object->ProcessEvent(Function, Parameters.GetStructMemory());
        return Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
    }
    TSharedPtr<IAutomationLatentCommand> MakePrePIEStartCommand(const FPIEFixture& Fixture, const FString& OriginalV2)
    {
        return MakeShared<FStartAfterSourceReady>(TestRunner, Fixture.RequestParams,
            [this, Fixture, OriginalV2, Phase = 0, Deadline = 0.0]() mutable
            {
                if (AngelscriptPIETestUtils::IsPIEWorldAlive())
                {
                    TestRunner->AddError(TEXT("The source-readiness probe must finish before the first PIE starts.")); return true;
                }
                if (!Owner->SameOwner() || Owner->Runtime->FindScriptClass(BeforePIELevelScriptClassName.ToString()) != Fixture.LevelScriptClass)
                {
                    TestRunner->AddError(TEXT("The pre-PIE edit changed its Runtime, SDK or script class.")); return true;
                }
                if (!Owner->bModuleOwned)
                {
                    TestRunner->TestEqual(TEXT("The direct pre-PIE compatible edit executes on the class default object"), ReadClassDefaultValue(Fixture.LevelScriptClass), 22);
                    TestRunner->AddInfo(TEXT("PIEBeforeReady ModuleOwner=0 Value=22 BeforePIE=1 AutoBodyEdits=0 SameClass=1 SameSDK=1 CompatibleRequests=1 StructuralRequests=0"));
                    return true;
                }
                if (Phase == 0)
                {
                    Owner->bSourceChangedBeforePIE = false;
                    if (!FFileHelper::SaveStringToFile(OriginalV2.Replace(TEXT("return 22;"), TEXT("return 33;")), *Owner->SourceFile))
                    {
                        TestRunner->AddError(TEXT("Could not save the pre-PIE automatic body control.")); return true;
                    }
                    Deadline = FPlatformTime::Seconds() + 30.0; Phase = 1; return false;
                }
                if (FPlatformTime::Seconds() > Deadline)
                {
                    TestRunner->AddError(TEXT("The file watcher did not finish the pre-PIE body sequence.")); return true;
                }
                if (Phase == 1)
                {
                    if (!Owner->bSourceChangedBeforePIE || ReadClassDefaultValue(Fixture.LevelScriptClass) != 33) return false;
                    TestRunner->AddInfo(TEXT("PIEBeforeAutomatic Value=33 NotificationBeforePIE=1 BeforePIE=1 SameClass=1 SameSDK=1 CompatibleRequests=1 StructuralRequests=0"));
                    if (!FFileHelper::SaveStringToFile(OriginalV2, *Owner->SourceFile))
                    {
                        TestRunner->AddError(TEXT("Could not restore the exact pre-PIE V2 source.")); return true;
                    }
                    Deadline = FPlatformTime::Seconds() + 30.0; Phase = 2; return false;
                }
                if (ReadClassDefaultValue(Fixture.LevelScriptClass) != 22) return false;
                TestRunner->AddInfo(TEXT("PIEBeforeReady ModuleOwner=1 Value=22 BeforePIE=1 AutoBodyEdits=2 SameClass=1 SameSDK=1 CompatibleRequests=1 StructuralRequests=0"));
                return true;
            });
    }
    static UClass* FindGeneratedClass(FRuntimePIEReloadFixture* Engine, FName Name)
    {
        return Engine->Runtime->FindScriptClass(Name.ToString());
    }
    static bool PreparePIEFixture(FAutomationTestBase& Test, FRuntimePIEReloadFixture& Engine,
        FName Module, const FString& Filename, const FString& Source, FName GameModeName, FName LevelScriptName,
        const TCHAR* Context, FPIEFixture& Out)
    {
        FNoDiscardAsserter Assert(Test);
        if (!Test.TestEqual(TEXT("The original filename identifies its module"), FPaths::GetBaseFilename(Filename), Module.ToString())
            || !Engine.Start(Filename, Source, Test)) return false;
        Out.GameModeClass = Engine.Runtime->FindScriptClass(GameModeName.ToString());
        Out.LevelScriptClass = Engine.Runtime->FindScriptClass(LevelScriptName.ToString());
        if (!Assert.IsNotNull(Out.GameModeClass, TEXT("The original GameMode class is published"))
            || !Assert.IsTrue(Out.GameModeClass->IsChildOf(AGameModeBase::StaticClass()), TEXT("The GameMode derives from its native class"))
            || !Assert.IsNotNull(Out.LevelScriptClass, TEXT("The original LevelScriptActor parent is published"))
            || !Assert.IsTrue(Out.LevelScriptClass->IsChildOf(ALevelScriptActor::StaticClass()), TEXT("The LevelScriptActor derives from its native class"))) return false;
        Out.InitialLevelScriptASClass = Cast<UASClass>(Out.LevelScriptClass);
        if (!Assert.IsNotNull(Out.InitialLevelScriptASClass, TEXT("The LevelScriptActor parent is a real UASClass"))) return false;
        Engine.Retained.Emplace(Out.GameModeClass); Engine.Retained.Emplace(Out.LevelScriptClass);
        AngelscriptPIETestUtils::FScopedLevelScriptActorClassOverride Override(Out.LevelScriptClass);
        Out.EditorWorld = FAutomationEditorCommonUtils::CreateNewMap();
        if (!Assert.IsNotNull(Out.EditorWorld, TEXT("A real editor map exists"))
            || !Assert.AreEqual(EWorldType::Editor, Out.EditorWorld->WorldType, TEXT("The map is an editor World"))) return false;
        Engine.Retained.Emplace(Out.EditorWorld);
        ULevel* Level = Out.EditorWorld->PersistentLevel.Get();
        if (!Assert.IsNotNull(Level, TEXT("The map has a persistent level"))) return false;
        Out.LevelBlueprint = Level->GetLevelScriptBlueprint();
        if (!Assert.IsNotNull(Out.LevelBlueprint, TEXT("The original scenario creates a real Level Blueprint"))) return false;
        Engine.Retained.Emplace(Out.LevelBlueprint);
        FKismetEditorUtilities::CompileBlueprint(Out.LevelBlueprint);
        if (!Assert.AreEqual(Out.LevelScriptClass, Out.LevelBlueprint->ParentClass.Get(), TEXT("The Level Blueprint has the script parent"))
            || !Assert.IsNotNull(Out.LevelBlueprint->GeneratedClass.Get(), TEXT("The Level Blueprint has a generated class"))
            || !Assert.IsTrue(Out.LevelBlueprint->GeneratedClass->IsChildOf(Out.LevelScriptClass), TEXT("The generated class derives from the script parent"))) return false;
        if (AActor* DefaultActor = Cast<AActor>(Out.LevelBlueprint->GeneratedClass->GetDefaultObject())) DefaultActor->SetReplicates(false);
        if (ALevelScriptActor* Actor = Level->GetLevelScriptActor()) Actor->SetReplicates(false);
        auto* Settings = NewObject<ULevelEditorPlaySettings>(GetTransientPackage(), NAME_None, RF_Transient);
        Engine.Retained.Emplace(Settings);
        Settings->SetPlayNetMode(EPlayNetMode::PIE_Standalone); Settings->SetPlayNumberOfClients(1); Settings->SetRunUnderOneProcess(true);
        Out.RequestParams.WorldType = EPlaySessionWorldType::PlayInEditor;
        Out.RequestParams.EditorPlaySettings = Settings; Out.RequestParams.GameModeOverride = Out.GameModeClass;
        Out.RequestParams.bAllowOnlineSubsystem = false;
        Out.EditorWorld->GetWorldSettings()->DefaultGameMode = Out.GameModeClass;
        Out.EditorWorld->GetOutermost()->SetDirtyFlag(false);
        return true;
    }
    static ALevelScriptActor* GetPIELevelScriptActor(FAutomationTestBase& Test, UWorld* World, const TCHAR* Context)
    {
        FNoDiscardAsserter Assert(Test);
        if (!Assert.IsNotNull(World, Context) || !Assert.IsNotNull(World->PersistentLevel.Get(), Context)) return nullptr;
        ALevelScriptActor* Actor = World->PersistentLevel->GetLevelScriptActor();
        return Assert.IsNotNull(Actor, Context) ? Actor : nullptr;
    }
	static bool AssertPIEWorldUsesClasses(
		FAutomationTestBase& Test,
		UWorld* PIEWorld,
		UClass* ExpectedGameModeClass,
		UClass* ExpectedLevelScriptParentClass,
		const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(PIEWorld, *FString::Printf(TEXT("%s should expose a PIE world"), Context)))
		{
			return false;
		}

		if (!LocalAssert.AreEqual(EWorldType::PIE, PIEWorld->WorldType, *FString::Printf(TEXT("%s world type should be PIE"), Context)))
		{
			return false;
		}

		if (!LocalAssert.IsNotNull(PIEWorld->PersistentLevel.Get(), *FString::Printf(TEXT("%s PIE world should have a persistent level"), Context)))
		{
			return false;
		}

		if (!LocalAssert.IsTrue(
				AngelscriptPIETestUtils::HasExpectedGameMode(PIEWorld, ExpectedGameModeClass),
				*FString::Printf(TEXT("%s PIE world should use the expected GameMode"), Context)))
		{
			return false;
		}

		ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(Test, PIEWorld, Context);
		if (!LocalAssert.IsNotNull(LevelScriptActor, *FString::Printf(TEXT("%s PIE world should expose a LevelScriptActor"), Context)))
		{
			return false;
		}

		UASClass* ASParent = UASClass::GetFirstASClass(LevelScriptActor->GetClass());
		if (!LocalAssert.IsNotNull(ASParent, *FString::Printf(TEXT("%s PIE LevelScriptActor should resolve an AS parent"), Context)))
		{
			return false;
		}

		return LocalAssert.AreEqual(
			ExpectedLevelScriptParentClass,
			ASParent->GetMostUpToDateClass(),
			*FString::Printf(TEXT("%s PIE LevelScriptActor should resolve the expected most up-to-date AS parent"), Context));
	}
    int32 ReadLiveBodyValue() const
    {
        ALevelScriptActor* Actor = InitialBodyActor.Get();
        FAngelscriptEngine* Context = Owner->Context();
        UFunction* Function = Actor ? Actor->FindFunction(TEXT("GetValue")) : nullptr;
        FIntProperty* Return = Function ? CastField<FIntProperty>(Function->GetReturnProperty()) : nullptr;
        if (!Context || !Return || Function->NumParms != 1 || !Actor->GetWorld() || !Actor->GetWorld()->HasBegunPlay()) return MIN_int32;
        FStructOnScope Parameters(Function);
        FAngelscriptEngineScope Scope(*Context, Actor);
        Actor->ProcessEvent(Function, Parameters.GetStructMemory());
        return Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
    }
    static bool InvokeGetValue(FAutomationTestBase& Test, FRuntimePIEReloadFixture& Engine,
        UObject* Object, UClass* Class, int32 Expected, const TCHAR* Context)
    {
        FNoDiscardAsserter Assert(Test);
        if (!Assert.IsNotNull(Object, Context) || !Assert.IsNotNull(Class, Context)) return false;
        UFunction* Function = Class->FindFunctionByName(TEXT("GetValue"));
        if (!Assert.IsNotNull(Function, Context) || !Assert.IsNotNull(Engine.Context(), Context)) return false;
        FIntProperty* Return = CastField<FIntProperty>(Function->GetReturnProperty());
        if (!Assert.IsNotNull(Return, Context) || !Assert.AreEqual(uint8(1), Function->NumParms, Context)) return false;
        FStructOnScope Parameters(Function);
        FAngelscriptEngineScope Scope(*Engine.Context(), Object);
        Object->ProcessEvent(Function, Parameters.GetStructMemory());
        return Assert.AreEqual(Expected, Return->GetPropertyValue_InContainer(Parameters.GetStructMemory()), Context);
    }
    static bool CompileModuleWithResult(FRuntimePIEReloadFixture* Engine, ECompileType Type, FName Module,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if ((Type != ECompileType::SoftReloadOnly && Type != ECompileType::FullReload) || FPaths::GetBaseFilename(Filename) != Module.ToString()) return false;
        Engine->bSourceChangedDuringPIE = false; Engine->SourceNotificationTime = 0;
        if (!FFileHelper::SaveStringToFile(Source, *Engine->SourceFile)) return false;
        const bool bStructural = Type == ECompileType::FullReload;
        if (bStructural) ++Engine->StructuralRequests;
        else ++Engine->CompatibleRequests;
        Engine->LastResult = Engine->Runtime->ReloadSources(bStructural ? EAngelscriptSourceReloadMode::Structural : EAngelscriptSourceReloadMode::Compatible);
        if (Engine->LastResult == EAngelscriptSourceReloadResult::RequiresStructuralReload)
        {
            Result = ECompileResult::ErrorNeedFullReload; return false;
        }
        if (Engine->LastResult == EAngelscriptSourceReloadResult::Applied || Engine->LastResult == EAngelscriptSourceReloadResult::NoChanges)
        {
            Result = ECompileResult::FullyHandled; return true;
        }
        return false;
    }
	class FStartPIEFromRequestProvider : public IAutomationLatentCommand
	{
	public:
		explicit FStartPIEFromRequestProvider(TFunction<FRequestPlaySessionParams()> InRequestProvider)
			: RequestProvider(MoveTemp(InRequestProvider))
		{
		}

		bool Update() override
		{
			if (!StartCommand.IsValid())
			{
				FRequestPlaySessionParams RequestParams = RequestProvider();
				if (FAutomationTestBase* CurrentTest = FAutomationTestFramework::Get().GetCurrentTest())
				{
					if (CurrentTest->HasAnyErrors())
					{
						return true;
					}
				}

				StartCommand = MakeUnique<FStartPIEForAutomationCommand>(RequestParams);
			}

			return StartCommand->Update();
		}

	private:
		TFunction<FRequestPlaySessionParams()> RequestProvider;
		TUniquePtr<FStartPIEForAutomationCommand> StartCommand;
	};
	static bool LevelBlueprintParentChainResolvesTo(
		FAutomationTestBase& Test,
		UClass* LevelBlueprintClass,
		UClass* ExpectedMostUpToDateClass,
		const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		UASClass* ASParent = UASClass::GetFirstASClass(LevelBlueprintClass);
		if (!LocalAssert.IsNotNull(ASParent, *FString::Printf(TEXT("%s should resolve an AS parent through the Level Blueprint parent chain"), Context)))
		{
			return false;
		}

		return LocalAssert.AreEqual(
			ExpectedMostUpToDateClass,
			ASParent->GetMostUpToDateClass(),
			*FString::Printf(TEXT("%s should resolve the expected most up-to-date AS parent"), Context));
	}

	static bool RecompileLevelBlueprint(FAutomationTestBase& Test, ULevelScriptBlueprint* LevelBlueprint, const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(LevelBlueprint, *FString::Printf(TEXT("%s should have a Level Blueprint to compile"), Context)))
		{
			return false;
		}

		FKismetEditorUtilities::CompileBlueprint(LevelBlueprint);
		return LocalAssert.IsNotNull(LevelBlueprint->GeneratedClass.Get(), *FString::Printf(TEXT("%s should expose a generated Level Blueprint class"), Context));
	}
    static bool IsHandledReloadResult(ECompileResult Result)
    {
        return Result == ECompileResult::FullyHandled || Result == ECompileResult::PartiallyHandled;
    }
    static bool ReadIntProperty(FAutomationTestBase& Test, UObject* Object, FName Name, int32& Value, const TCHAR* Context)
    {
        FNoDiscardAsserter Assert(Test);
        if (!Assert.IsNotNull(Object, Context)) return false;
        FIntProperty* Property = FindFProperty<FIntProperty>(Object->GetClass(), Name);
        if (!Assert.IsNotNull(Property, Context)) return false;
        Value = Property->GetPropertyValue_InContainer(Object); return true;
    }
    bool RebuildStandalonePIERequest(FAutomationTestBase& Test, FRuntimePIEReloadFixture& Engine,
        FName Name, const TCHAR* Context, FRequestPlaySessionParams& Params)
    {
        FNoDiscardAsserter LocalAssert(Test);
        UClass* Class = Engine.Runtime->FindScriptClass(Name.ToString());
        if (!LocalAssert.IsNotNull(Class, Context)) return false;
        auto* Settings = NewObject<ULevelEditorPlaySettings>(GetTransientPackage(), NAME_None, RF_Transient);
        Engine.Retained.Emplace(Settings);
        Settings->SetPlayNetMode(EPlayNetMode::PIE_Standalone); Settings->SetPlayNumberOfClients(1); Settings->SetRunUnderOneProcess(true);
        Params = FRequestPlaySessionParams(); Params.WorldType = EPlaySessionWorldType::PlayInEditor;
        Params.EditorPlaySettings = Settings; Params.GameModeOverride = Class; Params.bAllowOnlineSubsystem = false;
        return true;
    }
    void QueuePIEStart(TFunction<FRequestPlaySessionParams()> Provider)
    {
        AddCommand(MakeShared<FStartPIEFromRequestProvider>(MoveTemp(Provider)));
    }
    void RegisterCleanup(FName Module, const TCHAR* Context)
    {
        TestCommandBuilder.CleanUpWith(TEXT("End the owned PIE fixture and retain the module Runtime"), [this]() { Owner->Cleanup(); });
    }
public:
	TEST_METHOD(RequiredFullReloadDuringPIEKeepsOldCodeActive)
	{
		ASSERT_THAT(IsFalse(
			AngelscriptPIETestUtils::IsPIEWorldAlive(),
			TEXT("HotReload PIE required test must start with no active PIE session")));

		RegisterCleanup(DuringPIERequiredModuleName, TEXT("HotReload PIE required"));

		FRuntimePIEReloadFixture& Engine = *Owner;

		const FString ScriptV1 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIEDuringRequiredGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIEDuringRequiredLevelScript : ALevelScriptActor
			{
				AHotReloadPIEDuringRequiredLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 31;
				}
			}
			)AS");

		const FString ScriptV2 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIEDuringRequiredGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIEDuringRequiredLevelScript : ALevelScriptActor
			{
				AHotReloadPIEDuringRequiredLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue(int Extra)
				{
					return 99 + Extra;
				}
			}
			)AS");

		FPIEFixture Fixture;
		ASSERT_THAT(IsTrue(PreparePIEFixture(
			*TestRunner,
			Engine,
			DuringPIERequiredModuleName,
			DuringPIERequiredFilename,
			ScriptV1,
			DuringPIERequiredGameModeClassName,
			DuringPIERequiredLevelScriptClassName,
			TEXT("HotReload PIE required"),
			Fixture)));

		if (TestRunner->HasAnyErrors())
		{
			return;
		}

		AddCommand(new FStartPIEForAutomationCommand(Fixture.RequestParams));
		TestCommandBuilder
			.Until(TEXT("Wait for HotReload PIE required world"), []()
			{
				return AngelscriptPIETestUtils::FindPIEWorld() != nullptr;
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Assert HotReload PIE required baseline"), [this, Fixture]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				UWorld* PIEWorld = AngelscriptPIETestUtils::FindPIEWorld();
				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, PIEWorld, TEXT("HotReload PIE required baseline"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE required baseline should expose a LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(
					*TestRunner,
					Engine,
					LevelScriptActor,
					Fixture.LevelScriptClass,
					31,
					TEXT("HotReload PIE required baseline"))));
			})
			.Then(TEXT("Reject required full reload while PIE is running"), [this, Fixture, ScriptV2]()
			{
				TestRunner->AddExpectedErrorPlain(
					TEXT("Full Reload is required due to UPROPERTY() or UFUNCTION() changes"),
					EAutomationExpectedErrorFlags::Contains,
					0);

				FRuntimePIEReloadFixture& Engine = *Owner;
				ECompileResult ReloadResult = ECompileResult::FullyHandled;
				ASSERT_THAT(IsFalse(
					CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, DuringPIERequiredModuleName, DuringPIERequiredFilename, ScriptV2, ReloadResult),
					TEXT("HotReload PIE required should reject required full reload while PIE is running")));
				ASSERT_THAT(AreEqual(ECompileResult::ErrorNeedFullReload, ReloadResult, TEXT("HotReload PIE required should report ErrorNeedFullReload during PIE")));

				UClass* ClassAfterRejectedReload = FindGeneratedClass(&Engine, DuringPIERequiredLevelScriptClassName);
				ASSERT_THAT(IsNotNull(ClassAfterRejectedReload, TEXT("HotReload PIE required should keep the old LevelScript class published")));
				ASSERT_THAT(AreEqual(Fixture.LevelScriptClass, ClassAfterRejectedReload, TEXT("HotReload PIE required should keep old LevelScript UClass identity after rejected reload")));

				UWorld* PIEWorld = AngelscriptPIETestUtils::FindPIEWorld();
				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, PIEWorld, TEXT("HotReload PIE required after rejected reload"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE required after rejected reload should keep the live LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(
					*TestRunner,
					Engine,
					LevelScriptActor,
					ClassAfterRejectedReload,
					31,
					TEXT("HotReload PIE required after rejected reload"))));
			})
			.Until(TEXT("Observe the real source notification during PIE"), [this]()
			{
				return !Owner->bModuleOwned || Owner->bSourceChangedDuringPIE;
			}, FTimespan::FromSeconds(20.0))
			.Until(TEXT("Allow the runtime watcher to process the PIE edit"), [this]()
			{
				return !Owner->bModuleOwned || FPlatformTime::Seconds() > Owner->SourceNotificationTime + 0.75;
			}, FTimespan::FromSeconds(20.0))
			.Then(TEXT("Keep the live signature after the real notification"), [this, Fixture]()
			{
				TestRunner->TestEqual(TEXT("The actual compatible request requires structural reload"), Owner->LastResult, EAngelscriptSourceReloadResult::RequiresStructuralReload);
				TestRunner->TestTrue(TEXT("The live Runtime and SDK survive the deferred source change"), Owner->SameOwner());
				TestRunner->TestEqual(TEXT("PIE retains the published class after the watcher debounce"), Owner->Runtime->FindScriptClass(DuringPIERequiredLevelScriptClassName.ToString()), Fixture.LevelScriptClass);
				TestRunner->TestTrue(TEXT("The live LevelScriptActor still executes its original body"), InvokeGetValue(*TestRunner, *Owner,
					GetPIELevelScriptActor(*TestRunner, AngelscriptPIETestUtils::FindPIEWorld(), TEXT("PIE deferred watcher")), Fixture.LevelScriptClass, 31, TEXT("PIE deferred watcher")));
				TestRunner->AddInfo(FString::Printf(TEXT("PIERequiredDeferred ModuleOwner=%d NotificationDuringPIE=%d SameSDK=1 Value=31 CompatibleRequests=%d StructuralRequests=%d"),
					Owner->bModuleOwned, Owner->bSourceChangedDuringPIE, Owner->CompatibleRequests, Owner->StructuralRequests));
			})
			.Then(TEXT("End HotReload PIE required session"), []()
			{
				AngelscriptPIETestUtils::EndPIE();
			})
			.Until(TEXT("Wait for HotReload PIE required shutdown"), []()
			{
				return !AngelscriptPIETestUtils::IsPIEWorldAlive();
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds));

		TestCommandBuilder.Then(TEXT("Apply an explicitly owned fixture after PIE when no startup fixture was supplied"), [this]()
		{
			if (!Owner->bModuleOwned)
			{
				++Owner->StructuralRequests;
				TestRunner->TestEqual(TEXT("An isolated fixture may reload structurally after PIE ends"), Owner->Runtime->ReloadSources(EAngelscriptSourceReloadMode::Structural), EAngelscriptSourceReloadResult::Applied);
			}
		})
		.Until(TEXT("Wait for the current structural generation after PIE"), [this, Fixture]()
		{
			UClass* Current = Owner->Runtime->FindScriptClass(DuringPIERequiredLevelScriptClassName.ToString());
			UFunction* Function = Current ? Current->FindFunctionByName(TEXT("GetValue")) : nullptr;
			return Current && Current != Fixture.LevelScriptClass && Function && FindFProperty<FIntProperty>(Function, TEXT("Extra"));
		}, FTimespan::FromSeconds(30.0))
		.Then(TEXT("Verify the Level Blueprint and actor use the current signature"), [this, Fixture]()
		{
			UClass* Current = Owner->Runtime->FindScriptClass(DuringPIERequiredLevelScriptClassName.ToString());
			TestRunner->TestTrue(TEXT("The completed edit keeps its Runtime and SDK"), Owner->SameOwner());
			TestRunner->TestTrue(TEXT("The Level Blueprint follows the replacement script parent"), Fixture.LevelBlueprint->GeneratedClass && Fixture.LevelBlueprint->GeneratedClass->IsChildOf(Current));
			ALevelScriptActor* Actor = Fixture.EditorWorld->PersistentLevel->GetLevelScriptActor();
			TestRunner->TestTrue(TEXT("The editor LevelScriptActor follows the replacement script parent"), Actor && Actor->IsA(Current));
		})
		.Then(TEXT("Start the next real PIE session with the current generation"), [this, Fixture]()
		{
			FRequestPlaySessionParams Params = Fixture.RequestParams;
			Params.GameModeOverride = Owner->Runtime->FindScriptClass(DuringPIERequiredGameModeClassName.ToString());
			GEditor->RequestPlaySession(Params);
			GEditor->StartQueuedPlaySessionRequest();
		})
		.Until(TEXT("Wait for the next PIE world to begin play"), []()
		{
			UWorld* World = AngelscriptPIETestUtils::FindPIEWorld();
			return World && World->HasBegunPlay();
		}, FTimespan::FromSeconds(45.0))
		.Then(TEXT("Execute the changed signature in the next PIE session"), [this]()
		{
			UWorld* World = AngelscriptPIETestUtils::FindPIEWorld();
			ALevelScriptActor* Actor = GetPIELevelScriptActor(*TestRunner, World, TEXT("PIE current signature"));
			UClass* Current = Owner->Runtime->FindScriptClass(DuringPIERequiredLevelScriptClassName.ToString());
			if (!TestRunner->TestTrue(TEXT("The next PIE actor derives from the current script parent"), Actor && Actor->IsA(Current))) return;
			UFunction* Function = Actor->FindFunction(TEXT("GetValue"));
			FIntProperty* Extra = Function ? FindFProperty<FIntProperty>(Function, TEXT("Extra")) : nullptr;
			FIntProperty* Return = Function ? CastField<FIntProperty>(Function->GetReturnProperty()) : nullptr;
			if (!TestRunner->TestTrue(TEXT("The replacement reflected signature contains input and return properties"), Extra && Return)) return;
			FStructOnScope Parameters(Function);
			Extra->SetPropertyValue_InContainer(Parameters.GetStructMemory(), 10);
			Actor->ProcessEvent(Function, Parameters.GetStructMemory());
			if (!TestRunner->TestEqual(TEXT("The current GetValue(int) body executes in the next PIE session"), Return->GetPropertyValue_InContainer(Parameters.GetStructMemory()), 109)) return;
			if (Owner->bModuleOwned)
			{
				TestRunner->TestEqual(TEXT("The watcher applied the structural edit without a manual structural request"), Owner->StructuralRequests, 0);
				TestRunner->TestTrue(TEXT("The startup observer retains the same completed module owner"), AngelscriptTest::MarkRuntimeAutomaticPIEComplete(Owner->Runtime));
			}
			TestRunner->AddInfo(FString::Printf(TEXT("PIERequiredApplied ModuleOwner=%d SameRuntime=1 SameSDK=1 Creates=1 Releases=0 Value=109 CompatibleRequests=%d StructuralRequests=%d"),
				Owner->bModuleOwned, Owner->CompatibleRequests, Owner->StructuralRequests));
		})
		.Then(TEXT("End the current-generation PIE session"), []() { AngelscriptPIETestUtils::EndPIE(); })
		.Until(TEXT("Wait for the current-generation PIE session to end"), []() { return !AngelscriptPIETestUtils::IsPIEWorldAlive(); }, FTimespan::FromSeconds(45.0));

	}
	TEST_METHOD(SoftReloadDuringPIEUpdatesLiveLevelScriptBody)
	{
		ASSERT_THAT(IsFalse(
			AngelscriptPIETestUtils::IsPIEWorldAlive(),
			TEXT("HotReload PIE soft test must start with no active PIE session")));

		RegisterCleanup(DuringPIESoftModuleName, TEXT("HotReload PIE soft"));

		FRuntimePIEReloadFixture& Engine = *Owner;

		const FString ScriptV1 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIEDuringSoftGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIEDuringSoftLevelScript : ALevelScriptActor
			{
				AHotReloadPIEDuringSoftLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 10;
				}
			}
			)AS");

		const FString ScriptV2 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIEDuringSoftGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIEDuringSoftLevelScript : ALevelScriptActor
			{
				AHotReloadPIEDuringSoftLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 20;
				}
			}
			)AS");

		FPIEFixture Fixture;
		ASSERT_THAT(IsTrue(PreparePIEFixture(
			*TestRunner,
			Engine,
			DuringPIESoftModuleName,
			DuringPIESoftFilename,
			ScriptV1,
			DuringPIESoftGameModeClassName,
			DuringPIESoftLevelScriptClassName,
			TEXT("HotReload PIE soft"),
			Fixture)));

		if (TestRunner->HasAnyErrors())
		{
			return;
		}

		AddCommand(new FStartPIEForAutomationCommand(Fixture.RequestParams));
		TestCommandBuilder
			.Until(TEXT("Wait for HotReload PIE soft world"), []()
			{
				return AngelscriptPIETestUtils::FindPIEWorld() != nullptr;
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Assert HotReload PIE soft baseline"), [this, Fixture]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				UWorld* PIEWorld = AngelscriptPIETestUtils::FindPIEWorld();
				ASSERT_THAT(IsTrue(AssertPIEWorldUsesClasses(
					*TestRunner,
					PIEWorld,
					Fixture.GameModeClass,
					Fixture.LevelScriptClass,
					TEXT("HotReload PIE soft baseline"))));

				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, PIEWorld, TEXT("HotReload PIE soft baseline"));
				InitialBodyActor = LevelScriptActor; InitialBodyWorld = PIEWorld;
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE soft baseline should expose a LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(
					*TestRunner,
					Engine,
					LevelScriptActor,
					Fixture.LevelScriptClass,
					10,
					TEXT("HotReload PIE soft baseline"))));
			})
			.Then(TEXT("Soft reload HotReload PIE body while PIE is running"), [this, Fixture, ScriptV2]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				ECompileResult ReloadResult = ECompileResult::Error;
				ASSERT_THAT(IsTrue(
					CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, DuringPIESoftModuleName, DuringPIESoftFilename, ScriptV2, ReloadResult),
					TEXT("HotReload PIE soft should compile the body-only reload during PIE")));
				ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, ReloadResult, TEXT("HotReload PIE soft should stay on the pure soft reload path during PIE")));

				UClass* ReloadedLevelScriptClass = FindGeneratedClass(&Engine, DuringPIESoftLevelScriptClassName);
				ASSERT_THAT(IsNotNull(ReloadedLevelScriptClass, TEXT("HotReload PIE soft should resolve LevelScript class after reload")));
				ASSERT_THAT(AreEqual(Fixture.LevelScriptClass, ReloadedLevelScriptClass, TEXT("HotReload PIE soft should keep LevelScript UClass identity")));

				UWorld* PIEWorld = AngelscriptPIETestUtils::FindPIEWorld();
				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, PIEWorld, TEXT("HotReload PIE soft after reload"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE soft after reload should keep the live LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(
					*TestRunner,
					Engine,
					LevelScriptActor,
					ReloadedLevelScriptClass,
					20,
					TEXT("HotReload PIE soft after reload"))));
			})
			.Then(TEXT("Validate direct body reload and request an automatic edit"), [this, Fixture, ScriptV2]()
			{
				if (!TestRunner->TestTrue(TEXT("Body-only reload retains the same initialized PIE actor and World"),
					InitialBodyActor.IsValid() && InitialBodyWorld.Get() == AngelscriptPIETestUtils::FindPIEWorld()
					&& InitialBodyActor.Get() == GetPIELevelScriptActor(*TestRunner, InitialBodyWorld.Get(), TEXT("PIE body identity"))
					&& InitialBodyActor->GetClass()->IsChildOf(Fixture.LevelScriptClass) && Owner->SameOwner())) return;
				TestRunner->TestEqual(TEXT("The actual body-only request applies compatibly"), Owner->LastResult, EAngelscriptSourceReloadResult::Applied);
				TestRunner->AddInfo(FString::Printf(TEXT("PIEBodyDirect ModuleOwner=%d Value=20 SameActor=1 SameClass=1 SameWorld=1 SameSDK=1 CompatibleRequests=1 StructuralRequests=0"), Owner->bModuleOwned));
				if (!Owner->bModuleOwned) return;
				Owner->bSourceChangedDuringPIE = false; Owner->SourceNotificationTime = 0;
				TestRunner->TestTrue(TEXT("Save an additional body-only control without requesting reload"),
					FFileHelper::SaveStringToFile(ScriptV2.Replace(TEXT("return 20;"), TEXT("return 30;")), *Owner->SourceFile));
			})
			.Until(TEXT("Wait for a real PIE file notification and watcher-applied body"), [this]()
			{
				return !Owner->bModuleOwned || (Owner->bSourceChangedDuringPIE && ReadLiveBodyValue() == 30);
			}, FTimespan::FromSeconds(30.0))
			.Then(TEXT("Verify automatic body dispatch and restore the original V2"), [this, Fixture, ScriptV2]()
			{
				if (!Owner->bModuleOwned) return;
				if (!TestRunner->TestTrue(TEXT("The actual watcher preserves actor, class, World and SDK"), Owner->SameOwner()
					&& InitialBodyWorld.Get() == AngelscriptPIETestUtils::FindPIEWorld()
					&& InitialBodyActor.Get() == GetPIELevelScriptActor(*TestRunner, InitialBodyWorld.Get(), TEXT("PIE body automatic"))
					&& Owner->Runtime->FindScriptClass(DuringPIESoftLevelScriptClassName.ToString()) == Fixture.LevelScriptClass)) return;
				TestRunner->TestEqual(TEXT("Automatic body dispatch observes the edited file"), ReadLiveBodyValue(), 30);
				TestRunner->AddInfo(TEXT("PIEBodyAutomatic Value=30 NotificationDuringPIE=1 SameActor=1 SameClass=1 SameWorld=1 SameSDK=1 CompatibleRequests=1 StructuralRequests=0"));
				TestRunner->TestTrue(TEXT("Restore the exact original V2 without a manual reload"), FFileHelper::SaveStringToFile(ScriptV2, *Owner->SourceFile));
			})
			.Until(TEXT("Wait for the watcher to restore original V2 dispatch"), [this]()
			{
				return !Owner->bModuleOwned || ReadLiveBodyValue() == 20;
			}, FTimespan::FromSeconds(30.0))
			.Then(TEXT("Validate the completed live PIE body sequence"), [this]()
			{
				if (!TestRunner->TestTrue(TEXT("The final body executes on the same live actor and Runtime"),
					Owner->SameOwner() && InitialBodyWorld.Get() == AngelscriptPIETestUtils::FindPIEWorld() && ReadLiveBodyValue() == 20)) return;
				TestRunner->TestEqual(TEXT("Only the original compatible request was manual"), Owner->CompatibleRequests, 1);
				TestRunner->TestEqual(TEXT("A live body update makes no structural request"), Owner->StructuralRequests, 0);
				if (Owner->bModuleOwned) TestRunner->TestTrue(TEXT("The completed module owner remains available for normal shutdown"), AngelscriptTest::MarkRuntimeAutomaticPIEComplete(Owner->Runtime));
				TestRunner->AddInfo(FString::Printf(TEXT("PIEBodyComplete ModuleOwner=%d Value=20 SameActor=1 SameWorld=1 SameSDK=1 AutoBodyEdits=%d Creates=1 Releases=0 CompatibleRequests=1 StructuralRequests=0"),
					Owner->bModuleOwned, Owner->bModuleOwned ? 2 : 0));
			})
			.Then(TEXT("End HotReload PIE soft session"), []()
			{
				AngelscriptPIETestUtils::EndPIE();
			})
			.Until(TEXT("Wait for HotReload PIE soft shutdown"), []()
			{
				return !AngelscriptPIETestUtils::IsPIEWorldAlive();
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds));
	}
	TEST_METHOD(ReloadBeforePIEStartsUsesReloadedScriptInPIE)
	{
		ASSERT_THAT(IsFalse(
			AngelscriptPIETestUtils::IsPIEWorldAlive(),
			TEXT("HotReload PIE before-start test must start with no active PIE session")));

		RegisterCleanup(BeforePIEModuleName, TEXT("HotReload PIE before-start"));

		FRuntimePIEReloadFixture& Engine = *Owner;

		const FString ScriptV1 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIEBeforeGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIEBeforeLevelScript : ALevelScriptActor
			{
				AHotReloadPIEBeforeLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 11;
				}
			}
			)AS");

		const FString ScriptV2 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIEBeforeGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIEBeforeLevelScript : ALevelScriptActor
			{
				AHotReloadPIEBeforeLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 22;
				}
			}
			)AS");

		FPIEFixture Fixture;
		ASSERT_THAT(IsTrue(PreparePIEFixture(
			*TestRunner,
			Engine,
			BeforePIEModuleName,
			BeforePIEFilename,
			ScriptV1,
			BeforePIEGameModeClassName,
			BeforePIELevelScriptClassName,
			TEXT("HotReload PIE before-start"),
			Fixture)));

		TestRunner->TestEqual(TEXT("The original V1 default object executes before the edit"), ReadClassDefaultValue(Fixture.LevelScriptClass), 11);
		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, BeforePIEModuleName, BeforePIEFilename, ScriptV2, ReloadResult),
			TEXT("HotReload PIE before-start should compile the pre-PIE body-only reload")));
		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, ReloadResult, TEXT("HotReload PIE before-start should stay on the pure soft reload path")));

		UClass* ReloadedLevelScriptClass = FindGeneratedClass(&Engine, BeforePIELevelScriptClassName);
		ASSERT_THAT(IsNotNull(ReloadedLevelScriptClass, TEXT("HotReload PIE before-start should resolve the reloaded LevelScript class")));
		ASSERT_THAT(AreEqual(Fixture.LevelScriptClass, ReloadedLevelScriptClass, TEXT("HotReload PIE before-start soft reload should keep LevelScript UClass identity")));

		if (TestRunner->HasAnyErrors())
		{
			return;
		}

		AddCommand(MakePrePIEStartCommand(Fixture, ScriptV2));
		TestCommandBuilder
			.Until(TEXT("Wait for HotReload PIE before-start world"), []()
			{
				return AngelscriptPIETestUtils::FindPIEWorld() != nullptr;
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Assert HotReload PIE before-start reload result"), [this, Fixture, ReloadedLevelScriptClass]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				UWorld* PIEWorld = AngelscriptPIETestUtils::FindPIEWorld();
				ASSERT_THAT(IsTrue(AssertPIEWorldUsesClasses(
					*TestRunner,
					PIEWorld,
					Fixture.GameModeClass,
					ReloadedLevelScriptClass,
					TEXT("HotReload PIE before-start"))));

				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, PIEWorld, TEXT("HotReload PIE before-start"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE before-start should expose a LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(
					*TestRunner,
					Engine,
					LevelScriptActor,
					ReloadedLevelScriptClass,
					22,
					TEXT("HotReload PIE before-start"))));
			})
			.Then(TEXT("Validate the first PIE uses the completed pre-PIE generation"), [this, Fixture]()
			{
				if (!TestRunner->TestTrue(TEXT("The first PIE retains its original script class and SDK"), Owner->SameOwner()
					&& Owner->Runtime->FindScriptClass(BeforePIELevelScriptClassName.ToString()) == Fixture.LevelScriptClass
					&& AngelscriptPIETestUtils::FindPIEWorld() && AngelscriptPIETestUtils::FindPIEWorld()->HasBegunPlay())) return;
				TestRunner->TestEqual(TEXT("Only the original compatible request was manual"), Owner->CompatibleRequests, 1);
				TestRunner->TestEqual(TEXT("The pre-PIE body sequence needs no structural request"), Owner->StructuralRequests, 0);
				if (Owner->bModuleOwned) TestRunner->TestTrue(TEXT("The completed pre-PIE module Runtime remains owned by the module"), AngelscriptTest::MarkRuntimeAutomaticPIEComplete(Owner->Runtime));
				TestRunner->AddInfo(FString::Printf(TEXT("PIEBeforeComplete ModuleOwner=%d Value=22 EnteredPIE=1 SameClass=1 SameSDK=1 Creates=1 Releases=0 CompatibleRequests=1 StructuralRequests=0"), Owner->bModuleOwned));
			})
			.Then(TEXT("End HotReload PIE before-start session"), []()
			{
				AngelscriptPIETestUtils::EndPIE();
			})
			.Until(TEXT("Wait for HotReload PIE before-start shutdown"), []()
			{
				return !AngelscriptPIETestUtils::IsPIEWorldAlive();
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds));
	}
	TEST_METHOD(ReloadAfterPIEEndsAppliesToNextPIESession)
	{
		ASSERT_THAT(IsFalse(
			AngelscriptPIETestUtils::IsPIEWorldAlive(),
			TEXT("HotReload PIE after-end test must start with no active PIE session")));

		RegisterCleanup(AfterPIEModuleName, TEXT("HotReload PIE after-end"));

		FRuntimePIEReloadFixture& Engine = *Owner;

		const FString ScriptV1 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIEAfterGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIEAfterLevelScript : ALevelScriptActor
			{
				AHotReloadPIEAfterLevelScript()
				{
					SetReplicates(false);
				}

				UPROPERTY()
				int ExistingValue = 12;

				UFUNCTION()
				int GetValue()
				{
					return ExistingValue;
				}
			}
			)AS");

		const FString ScriptV2 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIEAfterGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIEAfterLevelScript : ALevelScriptActor
			{
				AHotReloadPIEAfterLevelScript()
				{
					SetReplicates(false);
				}

				UPROPERTY()
				int ExistingValue = 12;

				UPROPERTY()
				int AddedValue = 30;

				UFUNCTION()
				int GetValue()
				{
					return ExistingValue + AddedValue;
				}
			}
			)AS");

		TSharedRef<FPIEFixture> Fixture = MakeShared<FPIEFixture>();
		ASSERT_THAT(IsTrue(PreparePIEFixture(
			*TestRunner,
			Engine,
			AfterPIEModuleName,
			AfterPIEFilename,
			ScriptV1,
			AfterPIEGameModeClassName,
			AfterPIELevelScriptClassName,
			TEXT("HotReload PIE after-end"),
			Fixture.Get())));

		if (TestRunner->HasAnyErrors())
		{
			return;
		}

		AddCommand(new FStartPIEForAutomationCommand(Fixture->RequestParams));
		TestCommandBuilder
			.Until(TEXT("Wait for HotReload PIE after-end first world"), []()
			{
				return AngelscriptPIETestUtils::FindPIEWorld() != nullptr;
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Assert HotReload PIE after-end first session"), [this, Fixture]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				UWorld* PIEWorld = AngelscriptPIETestUtils::FindPIEWorld();
				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, PIEWorld, TEXT("HotReload PIE after-end first session"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE after-end first session should expose a LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(
					*TestRunner,
					Engine,
					LevelScriptActor,
					Fixture->LevelScriptClass,
					12,
					TEXT("HotReload PIE after-end first session"))));
			})
			.Then(TEXT("Retain the first completed PIE observation"), [this]()
			{
				if (!TestRunner->TestTrue(TEXT("The first session uses one ready Runtime and SDK"), Owner->SameOwner())) return;
				TestRunner->AddInfo(FString::Printf(TEXT("PIEAfterFirst ModuleOwner=%d Value=12 SameSDK=1 StructuralRequests=0"), Owner->bModuleOwned));
			})
			.Then(TEXT("End HotReload PIE after-end first session"), []()
			{
				AngelscriptPIETestUtils::EndPIE();
			})
			.Until(TEXT("Wait for HotReload PIE after-end first shutdown"), []()
			{
				return !AngelscriptPIETestUtils::IsPIEWorldAlive();
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Record structural reload is requested outside PIE"), [this]()
			{
				TestRunner->TestFalse(TEXT("The structural edit begins after the first PIE has ended"), AngelscriptPIETestUtils::IsPIEWorldAlive());
				TestRunner->AddInfo(TEXT("PIEAfterStructuralRequest OutsidePIE=1"));
			})
			.Then(TEXT("Full reload HotReload PIE after-end after PIE shutdown"), [this, Fixture, ScriptV2]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				ECompileResult ReloadResult = ECompileResult::Error;
				ASSERT_THAT(IsTrue(
					CompileModuleWithResult(&Engine, ECompileType::FullReload, AfterPIEModuleName, AfterPIEFilename, ScriptV2, ReloadResult),
					TEXT("HotReload PIE after-end should compile a structural reload after PIE ends")));
				ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("HotReload PIE after-end full reload after PIE should be handled")));

				UClass* ReloadedLevelScriptClass = FindGeneratedClass(&Engine, AfterPIELevelScriptClassName);
				ASSERT_THAT(IsNotNull(ReloadedLevelScriptClass, TEXT("HotReload PIE after-end should resolve LevelScript after full reload")));
				ASSERT_THAT(IsTrue(ReloadedLevelScriptClass != Fixture->LevelScriptClass, TEXT("HotReload PIE after-end structural reload should replace LevelScript UClass")));
				ASSERT_THAT(AreEqual(ReloadedLevelScriptClass, Fixture->InitialLevelScriptASClass->GetMostUpToDateClass(), TEXT("HotReload PIE after-end should chain initial LevelScript to current class")));
				Fixture->LevelScriptClass = ReloadedLevelScriptClass;

				ASSERT_THAT(IsTrue(RecompileLevelBlueprint(*TestRunner, Fixture->LevelBlueprint, TEXT("HotReload PIE after-end after full reload"))));
				ASSERT_THAT(IsTrue(LevelBlueprintParentChainResolvesTo(
					*TestRunner,
					Fixture->LevelBlueprint->GeneratedClass.Get(),
					ReloadedLevelScriptClass,
					TEXT("HotReload PIE after-end after full reload"))));

				ASSERT_THAT(IsTrue(RebuildStandalonePIERequest(
					*TestRunner,
					Engine,
					AfterPIEGameModeClassName,
					TEXT("HotReload PIE after-end after full reload"),
					Fixture->RequestParams)));
			})
			;
		QueuePIEStart([Fixture]()
		{
			return Fixture->RequestParams;
		});
		TestCommandBuilder
			.Until(TEXT("Wait for HotReload PIE after-end second world"), []()
			{
				return AngelscriptPIETestUtils::FindPIEWorld() != nullptr;
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Assert HotReload PIE after-end second session"), [this, Fixture]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				UWorld* PIEWorld = AngelscriptPIETestUtils::FindPIEWorld();
				ASSERT_THAT(IsTrue(AssertPIEWorldUsesClasses(
					*TestRunner,
					PIEWorld,
					FindGeneratedClass(&Engine, AfterPIEGameModeClassName),
					Fixture->LevelScriptClass,
					TEXT("HotReload PIE after-end second session"))));

				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, PIEWorld, TEXT("HotReload PIE after-end second session"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE after-end second session should expose a LevelScriptActor")));

				int32 AddedValue = 0;
				ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, LevelScriptActor, TEXT("AddedValue"), AddedValue, TEXT("HotReload PIE after-end second session"))));
				ASSERT_THAT(AreEqual(30, AddedValue, TEXT("HotReload PIE after-end second session should expose the added AS property")));
				ASSERT_THAT(IsTrue(InvokeGetValue(
					*TestRunner,
					Engine,
					LevelScriptActor,
					Fixture->LevelScriptClass,
					42,
					TEXT("HotReload PIE after-end second session"))));
			})
			.Then(TEXT("Validate the completed post-PIE structural generation"), [this, Fixture]()
			{
				if (!TestRunner->TestTrue(TEXT("Both sessions share the same Runtime and SDK"), Owner->SameOwner())) return;
				TestRunner->TestEqual(TEXT("The actual structural request applied"), Owner->LastResult, EAngelscriptSourceReloadResult::Applied);
				TestRunner->TestEqual(TEXT("The original case makes one structural request"), Owner->StructuralRequests, 1);
				TestRunner->TestEqual(TEXT("The original case needs no manual compatible request"), Owner->CompatibleRequests, 0);
				if (Owner->bModuleOwned) TestRunner->TestTrue(TEXT("The completed module Runtime remains available for normal shutdown"), AngelscriptTest::MarkRuntimeAutomaticPIEComplete(Owner->Runtime));
				TestRunner->AddInfo(FString::Printf(TEXT("PIEAfterComplete ModuleOwner=%d Value=42 AddedValue=30 ClassReplaced=1 VersionChain=1 SameRuntime=1 SameSDK=1 Creates=1 Releases=0 CompatibleRequests=0 StructuralRequests=1"), Owner->bModuleOwned));
			})
			.Then(TEXT("End HotReload PIE after-end second session"), []()
			{
				AngelscriptPIETestUtils::EndPIE();
			})
			.Until(TEXT("Wait for HotReload PIE after-end second shutdown"), []()
			{
				return !AngelscriptPIETestUtils::IsPIEWorldAlive();
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds));
	}
	TEST_METHOD(MultiplePIESessionsAndReloadsStayConsistent)
	{
		ASSERT_THAT(IsFalse(
			AngelscriptPIETestUtils::IsPIEWorldAlive(),
			TEXT("HotReload PIE sequence test must start with no active PIE session")));

		RegisterCleanup(SequenceModuleName, TEXT("HotReload PIE sequence"));

		FRuntimePIEReloadFixture& Engine = *Owner;

		const FString ScriptV1 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIESequenceGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIESequenceLevelScript : ALevelScriptActor
			{
				AHotReloadPIESequenceLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 1;
				}
			}
			)AS");

		const FString ScriptV2 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIESequenceGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIESequenceLevelScript : ALevelScriptActor
			{
				AHotReloadPIESequenceLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 2;
				}
			}
			)AS");

		const FString ScriptV3 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIESequenceGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIESequenceLevelScript : ALevelScriptActor
			{
				AHotReloadPIESequenceLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 3;
				}
			}
			)AS");

		const FString ScriptV4 = ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class AHotReloadPIESequenceGameMode : AGameModeBase
			{
			}

			UCLASS(Blueprintable, NotPlaceable)
			class AHotReloadPIESequenceLevelScript : ALevelScriptActor
			{
				AHotReloadPIESequenceLevelScript()
				{
					SetReplicates(false);
				}

				UFUNCTION()
				int GetValue()
				{
					return 4;
				}
			}
			)AS");

		TSharedRef<FPIEFixture> Fixture = MakeShared<FPIEFixture>();
		ASSERT_THAT(IsTrue(PreparePIEFixture(
			*TestRunner,
			Engine,
			SequenceModuleName,
			SequenceFilename,
			ScriptV1,
			SequenceGameModeClassName,
			SequenceLevelScriptClassName,
			TEXT("HotReload PIE sequence"),
			Fixture.Get())));

		if (TestRunner->HasAnyErrors())
		{
			return;
		}

		SequenceInitialClass = Fixture->LevelScriptClass;
		AddCommand(new FStartPIEForAutomationCommand(Fixture->RequestParams));
		TestCommandBuilder
			.Until(TEXT("Wait for HotReload PIE sequence first world"), []()
			{
				return AngelscriptPIETestUtils::FindPIEWorld() != nullptr;
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Assert HotReload PIE sequence V1"), [this, Fixture]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, AngelscriptPIETestUtils::FindPIEWorld(), TEXT("HotReload PIE sequence V1"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE sequence V1 should expose a LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(*TestRunner, Engine, LevelScriptActor, Fixture->LevelScriptClass, 1, TEXT("HotReload PIE sequence V1"))));
			})
			.Then(TEXT("Retain the first sequence-stage identity"), [this]()
			{
				if (!TestRunner->TestTrue(TEXT("The first PIE uses the initial class and SDK"), Owner->SameOwner()
					&& Owner->Runtime->FindScriptClass(SequenceLevelScriptClassName.ToString()) == SequenceInitialClass)) return;
				TestRunner->AddInfo(FString::Printf(TEXT("PIESequenceStage1 ModuleOwner=%d Value=1 Session=1 SameClass=1 SameSDK=1 CompatibleRequests=0 StructuralRequests=0"), Owner->bModuleOwned));
			})
			.Then(TEXT("End HotReload PIE sequence first session"), []()
			{
				AngelscriptPIETestUtils::EndPIE();
			})
			.Until(TEXT("Wait for HotReload PIE sequence first shutdown"), []()
			{
				return !AngelscriptPIETestUtils::IsPIEWorldAlive();
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Reload HotReload PIE sequence V2 after first session"), [this, Fixture, ScriptV2]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				ECompileResult ReloadResult = ECompileResult::Error;
				ASSERT_THAT(IsTrue(
					CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, SequenceModuleName, SequenceFilename, ScriptV2, ReloadResult),
					TEXT("HotReload PIE sequence V2 should compile after first PIE session")));
				ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, ReloadResult, TEXT("HotReload PIE sequence V2 should be a pure soft reload")));
				Fixture->LevelScriptClass = FindGeneratedClass(&Engine, SequenceLevelScriptClassName);
				ASSERT_THAT(IsNotNull(Fixture->LevelScriptClass, TEXT("HotReload PIE sequence should resolve LevelScript V2")));
				ASSERT_THAT(IsTrue(RebuildStandalonePIERequest(
					*TestRunner,
					Engine,
					SequenceGameModeClassName,
					TEXT("HotReload PIE sequence V2"),
					Fixture->RequestParams)));
			})
			;
		QueuePIEStart([Fixture]()
		{
			return Fixture->RequestParams;
		});
		TestCommandBuilder
			.Until(TEXT("Wait for HotReload PIE sequence second world"), []()
			{
				return AngelscriptPIETestUtils::FindPIEWorld() != nullptr;
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Assert HotReload PIE sequence V2"), [this, Fixture]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, AngelscriptPIETestUtils::FindPIEWorld(), TEXT("HotReload PIE sequence V2"));
				SequenceSecondActor = LevelScriptActor; SequenceSecondWorld = AngelscriptPIETestUtils::FindPIEWorld();
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE sequence V2 should expose a LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(*TestRunner, Engine, LevelScriptActor, Fixture->LevelScriptClass, 2, TEXT("HotReload PIE sequence V2"))));
			})
			.Then(TEXT("Retain the second sequence-stage identity"), [this]()
			{
				if (!TestRunner->TestTrue(TEXT("The second PIE retains its class and SDK"), Owner->SameOwner() && SequenceSecondActor.IsValid()
					&& Owner->Runtime->FindScriptClass(SequenceLevelScriptClassName.ToString()) == SequenceInitialClass)) return;
				TestRunner->AddInfo(FString::Printf(TEXT("PIESequenceStage2 ModuleOwner=%d Value=2 Session=2 SameClass=1 SameSDK=1 CompatibleRequests=1 StructuralRequests=0"), Owner->bModuleOwned));
			})
			.Then(TEXT("Soft reload HotReload PIE sequence V3 during second session"), [this, Fixture, ScriptV3]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				ECompileResult ReloadResult = ECompileResult::Error;
				ASSERT_THAT(IsTrue(
					CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, SequenceModuleName, SequenceFilename, ScriptV3, ReloadResult),
					TEXT("HotReload PIE sequence V3 should compile during second PIE session")));
				ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, ReloadResult, TEXT("HotReload PIE sequence V3 should be a pure soft reload")));
				Fixture->LevelScriptClass = FindGeneratedClass(&Engine, SequenceLevelScriptClassName);
				ASSERT_THAT(IsNotNull(Fixture->LevelScriptClass, TEXT("HotReload PIE sequence should resolve LevelScript V3")));

				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, AngelscriptPIETestUtils::FindPIEWorld(), TEXT("HotReload PIE sequence V3"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE sequence V3 should expose a LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(*TestRunner, Engine, LevelScriptActor, Fixture->LevelScriptClass, 3, TEXT("HotReload PIE sequence V3"))));
			})
			.Then(TEXT("Validate the live second-session body update"), [this]()
			{
				if (!TestRunner->TestTrue(TEXT("The running update preserves the actual second-session actor, World, class and SDK"), Owner->SameOwner()
					&& SequenceSecondWorld.Get() == AngelscriptPIETestUtils::FindPIEWorld()
					&& SequenceSecondActor.Get() == GetPIELevelScriptActor(*TestRunner, SequenceSecondWorld.Get(), TEXT("PIE sequence live identity"))
					&& Owner->Runtime->FindScriptClass(SequenceLevelScriptClassName.ToString()) == SequenceInitialClass)) return;
				TestRunner->TestEqual(TEXT("The actual live body request applied compatibly"), Owner->LastResult, EAngelscriptSourceReloadResult::Applied);
				TestRunner->AddInfo(FString::Printf(TEXT("PIESequenceStage3 ModuleOwner=%d Value=3 Session=2 SameActor=1 SameWorld=1 SameClass=1 SameSDK=1 CompatibleRequests=2 StructuralRequests=0"), Owner->bModuleOwned));
			})
			.Then(TEXT("End HotReload PIE sequence second session"), []()
			{
				AngelscriptPIETestUtils::EndPIE();
			})
			.Until(TEXT("Wait for HotReload PIE sequence second shutdown"), []()
			{
				return !AngelscriptPIETestUtils::IsPIEWorldAlive();
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Reload HotReload PIE sequence V4 after second session"), [this, Fixture, ScriptV4]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				ECompileResult ReloadResult = ECompileResult::Error;
				ASSERT_THAT(IsTrue(
					CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, SequenceModuleName, SequenceFilename, ScriptV4, ReloadResult),
					TEXT("HotReload PIE sequence V4 should compile after second PIE session")));
				ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, ReloadResult, TEXT("HotReload PIE sequence V4 should be a pure soft reload")));
				Fixture->LevelScriptClass = FindGeneratedClass(&Engine, SequenceLevelScriptClassName);
				ASSERT_THAT(IsNotNull(Fixture->LevelScriptClass, TEXT("HotReload PIE sequence should resolve LevelScript V4")));
				ASSERT_THAT(IsTrue(RebuildStandalonePIERequest(
					*TestRunner,
					Engine,
					SequenceGameModeClassName,
					TEXT("HotReload PIE sequence V4"),
					Fixture->RequestParams)));
			})
			;
		QueuePIEStart([Fixture]()
		{
			return Fixture->RequestParams;
		});
		TestCommandBuilder
			.Until(TEXT("Wait for HotReload PIE sequence third world"), []()
			{
				return AngelscriptPIETestUtils::FindPIEWorld() != nullptr;
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds))
			.Then(TEXT("Assert HotReload PIE sequence V4"), [this, Fixture]()
			{
				FRuntimePIEReloadFixture& Engine = *Owner;
				ALevelScriptActor* LevelScriptActor = GetPIELevelScriptActor(*TestRunner, AngelscriptPIETestUtils::FindPIEWorld(), TEXT("HotReload PIE sequence V4"));
				ASSERT_THAT(IsNotNull(LevelScriptActor, TEXT("HotReload PIE sequence V4 should expose a LevelScriptActor")));
				ASSERT_THAT(IsTrue(InvokeGetValue(*TestRunner, Engine, LevelScriptActor, Fixture->LevelScriptClass, 4, TEXT("HotReload PIE sequence V4"))));
			})
			.Then(TEXT("Validate the completed three-session reload sequence"), [this]()
			{
				if (!TestRunner->TestTrue(TEXT("All three PIE sessions retain their Runtime, class and SDK"), Owner->SameOwner()
					&& Owner->Runtime->FindScriptClass(SequenceLevelScriptClassName.ToString()) == SequenceInitialClass)) return;
				TestRunner->TestEqual(TEXT("The original sequence makes three compatible requests"), Owner->CompatibleRequests, 3);
				TestRunner->TestEqual(TEXT("No body-only sequence request is structural"), Owner->StructuralRequests, 0);
				if (Owner->bModuleOwned) TestRunner->TestTrue(TEXT("The completed repeated-PIE module owner remains available for normal shutdown"), AngelscriptTest::MarkRuntimeAutomaticPIEComplete(Owner->Runtime));
				TestRunner->AddInfo(FString::Printf(TEXT("PIESequenceComplete ModuleOwner=%d Value=4 Sessions=3 SameRuntime=1 SameClass=1 SameSDK=1 Creates=1 Releases=0 CompatibleRequests=3 StructuralRequests=0"), Owner->bModuleOwned));
			})
			.Then(TEXT("End HotReload PIE sequence third session"), []()
			{
				AngelscriptPIETestUtils::EndPIE();
			})
			.Until(TEXT("Wait for HotReload PIE sequence third shutdown"), []()
			{
				return !AngelscriptPIETestUtils::IsPIEWorldAlive();
			}, FTimespan::FromSeconds(DefaultTimeoutSeconds));
	}
};
#undef ASTEST_AS
#endif
