#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSubsystem.h"
#include "AngelscriptInclude.h"
#include "Framework/RuntimeSubsystemTestTypes.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Net/Subsystems/NetworkSubsystem.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "Blueprint/UserWidget.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Components/ActorComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/StructOnScope.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptSubsystemBindingTests
{
    struct FSubsystemFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-subsystems")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASSubsystem_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASSubsystem_")+Id)),GetTransientPackage());
            World=Instance->GetWorld();if(!World){Error=TEXT("Missing initialized World");return false;}
            FURL URL;URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){Error=TEXT("Could not set component World GameMode");return false;}
            World->InitializeActorsForPlay(URL);return World->AreActorsInitialized();
        }
        AActor* Spawn(UClass* Class)
        {return Class&&CreateWorld()?World->SpawnActor<AActor>(Class,FTransform::Identity):nullptr;}
        void BeginPlay(){if(World&&!World->HasBegunPlay())World->BeginPlay();}
        void TickWorld(float DeltaTime,int32 Count)
        {for(int32 Index=0;Index<Count;++Index){++GFrameCounter;World->Tick(LEVELTICK_All,DeltaTime);}}
        ~FSubsystemFixture()
        {
            if(!World)return;
            if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown)World->BeginTearingDown();
            if(Instance)Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World);World->DestroyWorld(false);GEngine->DestroyWorldContext(World);
        }
    };


    bool StartSource(FAutomationTestBase& Test,FSubsystemFixture& Fixture,const FString& Source,const TCHAR* Filename)
    {const bool Ready=Fixture.Load(Source,Filename);if(!Ready)Test.AddError(Fixture.Error);return Ready;}
    bool ExecuteGlobalIntWithObjects(FAutomationTestBase& Test,FAngelscriptRuntime& Runtime,const TCHAR* Declaration,TArrayView<UObject* const> Args,UObject* WorldContext,int32& Out)
    {
        auto* Engine=Runtime.GetScriptEngine();if(!Test.TestNotNull(TEXT("Owned Runtime Engine"),Engine))return false;
        FString Requested(Declaration);int32 Open=INDEX_NONE,Close=INDEX_NONE;
        if(!Requested.FindChar(TEXT('('),Open)||!Requested.FindLastChar(TEXT(')'),Close)||Close<Open){Test.AddError(TEXT("Invalid retained global declaration"));return false;}
        FString FunctionName=Requested.Left(Open).TrimStartAndEnd();
        if(!FunctionName.RemoveFromStart(TEXT("int "))){Test.AddError(TEXT("Expected original int return declaration"));return false;}
        TArray<FString> ParameterTypes;Requested.Mid(Open+1,Close-Open-1).ParseIntoArray(ParameterTypes,TEXT(","),true);
        for(FString& Name:ParameterTypes)Name.TrimStartAndEndInline();
        asIScriptFunction* Function=nullptr;
        for(asUINT ModuleIndex=0;ModuleIndex<Engine->GetModuleCount();++ModuleIndex)
        {
            asIScriptModule* Module=Engine->GetModuleByIndex(ModuleIndex);if(!Module)continue;
            for(asUINT FunctionIndex=0;FunctionIndex<Module->GetFunctionCount();++FunctionIndex)
            {
                asIScriptFunction* Candidate=Module->GetFunctionByIndex(FunctionIndex);
                if(!Candidate||Candidate->GetObjectType()!=nullptr||!FunctionName.Equals(UTF8_TO_TCHAR(Candidate->GetName()))
                    ||FCStringAnsi::Strlen(Candidate->GetNamespace())!=0||Candidate->GetReturnTypeId()!=asTYPEID_INT32
                    ||Candidate->GetParamCount()!=asUINT(ParameterTypes.Num()))continue;
                bool Matches=true;
                for(asUINT Index=0;Index<Candidate->GetParamCount();++Index)
                {
                    int TypeId=0;asDWORD Flags=0;
                    if(Candidate->GetParam(Index,&TypeId,&Flags)<0||Flags!=0){Matches=false;break;}
                    asITypeInfo* Type=Engine->GetTypeInfoById(TypeId);
                    if(!Type||!ParameterTypes[Index].Equals(UTF8_TO_TCHAR(Type->GetName()))){Matches=false;break;}
                }
                if(!Matches)continue;
                if(Function){Test.AddError(TEXT("Ambiguous exact exported function signature"));return false;}
                Function=Candidate;
            }
        }
        if(!Test.TestNotNull(TEXT("Original global script function"),Function))return false;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Engine);if(!Test.TestNotNull(TEXT("Exact Runtime context"),Owner))return false;
        FAngelscriptEngineScope Scope(*Owner,WorldContext);
        asIScriptContext* Context=Engine->CreateContext();if(!Test.TestNotNull(TEXT("Owned execution Context"),Context))return false;
        ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare original function"),Context->Prepare(Function),0)||!Test.TestEqual(TEXT("Original object argument count"),Function->GetParamCount(),asUINT(Args.Num())))return false;
        for(int32 Index=0;Index<Args.Num();++Index)if(!Test.TestEqual(TEXT("Set native object argument"),Context->SetArgObject(Index,Args[Index]),0))return false;
        const int32 State=Context->Execute();
        if(State!=asEXECUTION_FINISHED)Test.AddError(FString::Printf(TEXT("Original subsystem function failed: %s"),UTF8_TO_TCHAR(Context->GetExceptionString())));
        if(!Test.TestEqual(TEXT("Original function executed"),State,int32(asEXECUTION_FINISHED)))return false;
        Out=static_cast<int32>(Context->GetReturnDWord());return true;
    }
	struct FStandaloneLocalPlayerFixture
	{
		~FStandaloneLocalPlayerFixture()
		{
			Shutdown();
		}

		bool Initialize(FAutomationTestBase& Test)
		{
			if (!Test.TestNotNull(TEXT("Subsystem local-player fixture should have a live GEngine"), GEngine))
			{
				return false;
			}

			const FName PackageName = MakeUniqueObjectName(
				nullptr,
				UPackage::StaticClass(),
				FName(TEXT("/Angelscript_Test_SubsystemBindingsLocalPlayer")));
			Package = NewObject<UPackage>(GetTransientPackage(), PackageName, RF_Transient);
			if (!Test.TestNotNull(TEXT("Subsystem local-player fixture should create a transient world package"), Package))
			{
				return false;
			}

			GameInstance = NewObject<UGameInstance>(GEngine, UGameInstance::StaticClass());
			if (!Test.TestNotNull(TEXT("Subsystem local-player fixture should create an engine-owned game instance"), GameInstance))
			{
				return false;
			}

			GameInstance->InitializeStandalone(TEXT("AngelscriptSubsystemBindingsLocalPlayerWorld"), Package);
			World = GameInstance->GetWorld();
			WorldContext = GameInstance->GetWorldContext();
			bool bHasWorldContext = true;
			bHasWorldContext &= Test.TestNotNull(TEXT("Subsystem local-player fixture should initialize a standalone world"), World);
			bHasWorldContext &= Test.TestNotNull(TEXT("Subsystem local-player fixture should expose a world context"), WorldContext);
			if (!bHasWorldContext)
			{
				return false;
			}

			UClass* ViewportClass = GEngine->GameViewportClientClass != nullptr
				? GEngine->GameViewportClientClass.Get()
				: UGameViewportClient::StaticClass();
			GameViewport = NewObject<UGameViewportClient>(GEngine, ViewportClass);
			if (!Test.TestNotNull(TEXT("Subsystem local-player fixture should create a viewport client"), GameViewport))
			{
				return false;
			}

			GameViewport->Init(*WorldContext, GameInstance, /*bCreateNewAudioDevice*/false);
			WorldContext->GameViewport = GameViewport;
			return true;
		}

		void Shutdown()
		{
			if (GameInstance == nullptr && World == nullptr)
			{
				return;
			}

			if (World != nullptr)
			{
				World->BeginTearingDown();
			}

			if (GameInstance != nullptr)
			{
				GameInstance->Shutdown();
			}

			if (WorldContext != nullptr)
			{
				WorldContext->GameViewport = nullptr;
			}

			if (World != nullptr)
			{
				World->DestroyWorld(false);
				if (GEngine != nullptr)
				{
					GEngine->DestroyWorldContext(World);
				}
			}

			GameViewport = nullptr;
			WorldContext = nullptr;
			World = nullptr;
			GameInstance = nullptr;
			Package = nullptr;
		}

		UPackage* Package = nullptr;
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;
		FWorldContext* WorldContext = nullptr;
		UGameViewportClient* GameViewport = nullptr;
	};
TEST_CLASS_WITH_FLAGS(SubsystemBindings,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    static constexpr int32 LocalPlayerControllerId=0;
	TEST_METHOD(NamespaceHelpers)
	{
        FSubsystemFixture SourceFixture;

        if(!TestRunner->TestTrue(TEXT("Create native subsystem World"),SourceFixture.CreateWorld()))return;
        AActor* NativeContext=SourceFixture.World->SpawnActor<AActor>();
        if(!TestRunner->TestNotNull(TEXT("Native context Actor"),NativeContext))return;
        AActor& ContextActor=*NativeContext;
		UWorld* TestWorld = ContextActor.GetWorld();
		UGameInstance* GameInstance = TestWorld != nullptr ? TestWorld->GetGameInstance() : nullptr;
		ASSERT_THAT(IsNotNull(GEngine, TEXT("Subsystem namespace helper test should have a live GEngine")));
		ASSERT_THAT(IsNotNull(TestWorld, TEXT("Subsystem namespace helper test should create a test world")));
		ASSERT_THAT(IsNotNull(GameInstance, TEXT("Subsystem namespace helper test should expose a game instance")));

		UAngelscriptSubsystem* ExpectedEngineSubsystem = GEngine->GetEngineSubsystem<UAngelscriptSubsystem>();
		UAngelscriptTestGameInstanceSubsystem* ExpectedGameInstanceSubsystem = GameInstance->GetSubsystem<UAngelscriptTestGameInstanceSubsystem>();
		UNetworkSubsystem* ExpectedWorldSubsystem = TestWorld->GetSubsystem<UNetworkSubsystem>();
		ASSERT_THAT(IsNotNull(ExpectedEngineSubsystem, TEXT("Subsystem namespace helper test should expose the Angelscript engine subsystem")));
		ASSERT_THAT(IsNotNull(ExpectedGameInstanceSubsystem, TEXT("Subsystem namespace helper test should expose the test game-instance subsystem")));
		ASSERT_THAT(IsNotNull(ExpectedWorldSubsystem, TEXT("Subsystem namespace helper test should expose the network world subsystem")));

		const FString ScriptSource = TEXT(R"AS(
			int VerifySubsystemNamespaceHelpers(
			UAngelscriptSubsystem ExpectedEngineSubsystem,
			UObject ExpectedGameInstanceSubsystem,
			UNetworkSubsystem ExpectedWorldSubsystem,
			UClass GameInstanceSubsystemClass,
			UClass NullClass)
			{
				int MismatchMask = 0;

				if (Cast<UAngelscriptSubsystem>(USubsystemLibrary::GetEngineSubsystem(UAngelscriptSubsystem::StaticClass())) != ExpectedEngineSubsystem)
				{
					MismatchMask |= 1;
				}
				if (USubsystemLibrary::GetGameInstanceSubsystem(GameInstanceSubsystemClass) != ExpectedGameInstanceSubsystem)
				{
					MismatchMask |= 2;
				}
				if (Cast<UNetworkSubsystem>(USubsystemLibrary::GetWorldSubsystem(UNetworkSubsystem::StaticClass())) != ExpectedWorldSubsystem)
				{
					MismatchMask |= 4;
				}

				if (USubsystemLibrary::GetEngineSubsystem(NullClass) != nullptr)
				{
					MismatchMask |= 8;
				}
				if (USubsystemLibrary::GetGameInstanceSubsystem(NullClass) != nullptr)
				{
					MismatchMask |= 16;
				}
				if (USubsystemLibrary::GetWorldSubsystem(NullClass) != nullptr)
				{
					MismatchMask |= 32;
				}

				if (USubsystemLibrary::GetEngineSubsystem(AActor::StaticClass()) != nullptr)
				{
					MismatchMask |= 64;
				}
				if (USubsystemLibrary::GetEngineSubsystem(GameInstanceSubsystemClass) != nullptr)
				{
					MismatchMask |= 128;
				}
				if (USubsystemLibrary::GetGameInstanceSubsystem(UAngelscriptSubsystem::StaticClass()) != nullptr)
				{
					MismatchMask |= 256;
				}
				if (USubsystemLibrary::GetWorldSubsystem(GameInstanceSubsystemClass) != nullptr)
				{
					MismatchMask |= 512;
				}

				return MismatchMask;
			}
			)AS");

        if (!StartSource(*TestRunner,SourceFixture,ScriptSource,TEXT("ASSubsystem_NamespaceHelpers.as")))
		{
			return;
		}


		TArray<UObject*, TInlineAllocator<4>> Args;
		Args.Add(ExpectedEngineSubsystem);
		Args.Add(ExpectedGameInstanceSubsystem);
		Args.Add(ExpectedWorldSubsystem);
		Args.Add(UAngelscriptTestGameInstanceSubsystem::StaticClass());
		Args.Add(nullptr);
		int32 ResultMask = INDEX_NONE;
		if (!ExecuteGlobalIntWithObjects(
			*TestRunner,
			SourceFixture.Runtime,
			TEXT("int VerifySubsystemNamespaceHelpers(UAngelscriptSubsystem, UObject, UNetworkSubsystem, UClass, UClass)"),
			Args,
			&ContextActor,
			ResultMask))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			0,
			ResultMask,
			TEXT("Subsystem namespace helpers should return matching subsystem instances and reject null or mismatched classes")));
	}

	TEST_METHOD(NativeStaticGetAccessors)
	{
        FSubsystemFixture SourceFixture;

        if(!TestRunner->TestTrue(TEXT("Create native subsystem World"),SourceFixture.CreateWorld()))return;
        AActor* NativeContext=SourceFixture.World->SpawnActor<AActor>();
        if(!TestRunner->TestNotNull(TEXT("Native context Actor"),NativeContext))return;
        AActor& ContextActor=*NativeContext;
		UWorld* TestWorld = ContextActor.GetWorld();
		ASSERT_THAT(IsNotNull(GEngine, TEXT("Subsystem static accessor test should have a live GEngine")));
		ASSERT_THAT(IsNotNull(TestWorld, TEXT("Subsystem static accessor test should create a test world")));

		UAngelscriptSubsystem* ExpectedEngineSubsystem = GEngine->GetEngineSubsystem<UAngelscriptSubsystem>();
		UNetworkSubsystem* ExpectedWorldSubsystem = TestWorld->GetSubsystem<UNetworkSubsystem>();
		ASSERT_THAT(IsNotNull(ExpectedEngineSubsystem, TEXT("Subsystem static accessor test should expose the Angelscript engine subsystem")));
		ASSERT_THAT(IsNotNull(ExpectedWorldSubsystem, TEXT("Subsystem static accessor test should expose the network world subsystem")));

		const FString ScriptSource = TEXT(R"AS(
			int VerifyNativeSubsystemStaticGetAccessors(
			UAngelscriptSubsystem ExpectedEngineSubsystem,
			UNetworkSubsystem ExpectedWorldSubsystem)
			{
				int MismatchMask = 0;

				if (UAngelscriptSubsystem::Get() != ExpectedEngineSubsystem)
				{
					MismatchMask |= 1;
				}
				if (UNetworkSubsystem::Get() != ExpectedWorldSubsystem)
				{
					MismatchMask |= 2;
				}

				return MismatchMask;
			}
			)AS");

        if (!StartSource(*TestRunner,SourceFixture,ScriptSource,TEXT("ASSubsystem_NativeStaticGet.as")))
		{
			return;
		}


		TArray<UObject*, TInlineAllocator<2>> Args;
		Args.Add(ExpectedEngineSubsystem);
		Args.Add(ExpectedWorldSubsystem);

		int32 ResultMask = INDEX_NONE;
		if (!ExecuteGlobalIntWithObjects(
			*TestRunner,
			SourceFixture.Runtime,
			TEXT("int VerifyNativeSubsystemStaticGetAccessors(UAngelscriptSubsystem, UNetworkSubsystem)"),
			Args,
			&ContextActor,
			ResultMask))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			0,
			ResultMask,
			TEXT("Native subsystem static Get accessors should return the same instances as the C++ baselines")));
	}

	TEST_METHOD(LocalPlayerAccessors)
	{
        FSubsystemFixture SourceFixture;

		FStandaloneLocalPlayerFixture Fixture;
		if (!Fixture.Initialize(*TestRunner))
		{
			return;
		}

		UWorld* TestWorld = Fixture.World;
		UGameInstance* GameInstance = Fixture.GameInstance;
		ASSERT_THAT(IsNotNull(TestWorld, TEXT("Subsystem local-player accessor test should create a test world")));
		ASSERT_THAT(IsNotNull(GameInstance, TEXT("Subsystem local-player accessor test should expose a game instance")));

		FString OutError;
		ULocalPlayer* LocalPlayer = GameInstance->CreateLocalPlayer(
			LocalPlayerControllerId,
			OutError,
			false);
		ON_SCOPE_EXIT
		{
			if (GameInstance != nullptr && LocalPlayer != nullptr && GameInstance->GetLocalPlayers().Contains(LocalPlayer))
			{
				GameInstance->RemoveLocalPlayer(LocalPlayer);
			}
		};

		bool bLocalPlayerCreated = true;
		bLocalPlayerCreated &= this->Assert.IsNotNull(LocalPlayer, TEXT("Subsystem local-player accessor test should create a local player"));
		bLocalPlayerCreated &= this->Assert.IsTrue(OutError.IsEmpty(), TEXT("Subsystem local-player accessor test should create the local player without an error"));
		if (!bLocalPlayerCreated)
		{
			return;
		}

		APlayerController* PlayerController = TestWorld->SpawnActor<APlayerController>();
		ASSERT_THAT(IsNotNull(PlayerController, TEXT("Subsystem local-player accessor test should spawn a player controller")));

		PlayerController->SetPlayer(LocalPlayer);

		UEnhancedInputLocalPlayerSubsystem* ExpectedLocalPlayerSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
		ASSERT_THAT(IsNotNull(ExpectedLocalPlayerSubsystem, TEXT("Subsystem local-player accessor test should expose the Enhanced Input local-player subsystem")));
		ASSERT_THAT(IsTrue(PlayerController->GetLocalPlayer() == LocalPlayer, TEXT("Subsystem local-player accessor test should bind the spawned player controller to the local player")));

		const FString ScriptSource = TEXT(R"AS(
			int VerifyLocalPlayerSubsystemAccessors(
			ULocalPlayer LocalPlayer,
			APlayerController PlayerController,
			UEnhancedInputLocalPlayerSubsystem ExpectedLocalPlayerSubsystem,
			UClass NonLocalPlayerSubsystemClass,
			ULocalPlayer NullLocalPlayer,
			APlayerController NullPlayerController)
			{
				int MismatchMask = 0;

				if (Cast<UEnhancedInputLocalPlayerSubsystem>(USubsystemLibrary::GetLocalPlayerSubsystemFromLocalPlayer(LocalPlayer, UEnhancedInputLocalPlayerSubsystem::StaticClass())) != ExpectedLocalPlayerSubsystem)
				{
					MismatchMask |= 1;
				}
				if (Cast<UEnhancedInputLocalPlayerSubsystem>(USubsystemLibrary::GetLocalPlayerSubsystemFromPlayerController(PlayerController, UEnhancedInputLocalPlayerSubsystem::StaticClass())) != ExpectedLocalPlayerSubsystem)
				{
					MismatchMask |= 2;
				}
				if (UEnhancedInputLocalPlayerSubsystem::Get(LocalPlayer) != ExpectedLocalPlayerSubsystem)
				{
					MismatchMask |= 4;
				}
				if (UEnhancedInputLocalPlayerSubsystem::Get(PlayerController) != ExpectedLocalPlayerSubsystem)
				{
					MismatchMask |= 8;
				}

				if (USubsystemLibrary::GetLocalPlayerSubsystemFromLocalPlayer(NullLocalPlayer, UEnhancedInputLocalPlayerSubsystem::StaticClass()) != nullptr)
				{
					MismatchMask |= 16;
				}
				if (USubsystemLibrary::GetLocalPlayerSubsystemFromPlayerController(NullPlayerController, UEnhancedInputLocalPlayerSubsystem::StaticClass()) != nullptr)
				{
					MismatchMask |= 32;
				}
				if (USubsystemLibrary::GetLocalPlayerSubsystemFromLocalPlayer(LocalPlayer, NonLocalPlayerSubsystemClass) != nullptr)
				{
					MismatchMask |= 64;
				}
				if (USubsystemLibrary::GetLocalPlayerSubsystemFromPlayerController(PlayerController, NonLocalPlayerSubsystemClass) != nullptr)
				{
					MismatchMask |= 128;
				}

				return MismatchMask;
			}

			int VerifyAmbientLocalPlayerSubsystemAccessor(
			UEnhancedInputLocalPlayerSubsystem ExpectedLocalPlayerSubsystem,
			UClass NonLocalPlayerSubsystemClass)
			{
				int MismatchMask = 0;

				if (Cast<UEnhancedInputLocalPlayerSubsystem>(USubsystemLibrary::GetLocalPlayerSubsystem(UEnhancedInputLocalPlayerSubsystem::StaticClass())) != ExpectedLocalPlayerSubsystem)
				{
					MismatchMask |= 1;
				}
				if (USubsystemLibrary::GetLocalPlayerSubsystem(NonLocalPlayerSubsystemClass) != nullptr)
				{
					MismatchMask |= 2;
				}

				return MismatchMask;
			}
			)AS");

        if (!StartSource(*TestRunner,SourceFixture,ScriptSource,TEXT("ASSubsystem_LocalPlayer.as")))
		{
			return;
		}

		TArray<UObject*, TInlineAllocator<6>> Args;
		Args.Add(LocalPlayer);
		Args.Add(PlayerController);
		Args.Add(ExpectedLocalPlayerSubsystem);
		Args.Add(UAngelscriptTestGameInstanceSubsystem::StaticClass());
		Args.Add(nullptr);
		Args.Add(nullptr);

		int32 DirectResultMask = INDEX_NONE;
		if (!ExecuteGlobalIntWithObjects(
			*TestRunner,
			SourceFixture.Runtime,
			TEXT("int VerifyLocalPlayerSubsystemAccessors(ULocalPlayer, APlayerController, UEnhancedInputLocalPlayerSubsystem, UClass, ULocalPlayer, APlayerController)"),
			Args,
			nullptr,
			DirectResultMask))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			0,
			DirectResultMask,
			TEXT("Local-player subsystem helpers and native static accessors should resolve through explicit local-player and player-controller inputs")));

		int32 LocalPlayerAmbientResultMask = INDEX_NONE;
		{

			TArray<UObject*, TInlineAllocator<2>> AmbientArgs;
			AmbientArgs.Add(ExpectedLocalPlayerSubsystem);
			AmbientArgs.Add(UAngelscriptTestGameInstanceSubsystem::StaticClass());
			if (!ExecuteGlobalIntWithObjects(
				*TestRunner,
				SourceFixture.Runtime,
				TEXT("int VerifyAmbientLocalPlayerSubsystemAccessor(UEnhancedInputLocalPlayerSubsystem, UClass)"),
				AmbientArgs,
				LocalPlayer,
				LocalPlayerAmbientResultMask))
			{
				return;
			}
		}

		int32 PlayerControllerAmbientResultMask = INDEX_NONE;
		{

			TArray<UObject*, TInlineAllocator<2>> AmbientArgs;
			AmbientArgs.Add(ExpectedLocalPlayerSubsystem);
			AmbientArgs.Add(UAngelscriptTestGameInstanceSubsystem::StaticClass());
			if (!ExecuteGlobalIntWithObjects(
				*TestRunner,
				SourceFixture.Runtime,
				TEXT("int VerifyAmbientLocalPlayerSubsystemAccessor(UEnhancedInputLocalPlayerSubsystem, UClass)"),
				AmbientArgs,
				PlayerController,
				PlayerControllerAmbientResultMask))
			{
				return;
			}
		}

		ASSERT_THAT(AreEqual(
			0,
			LocalPlayerAmbientResultMask,
			TEXT("Ambient local-player subsystem helper should resolve when the world context object is a local player")));
		ASSERT_THAT(AreEqual(
			0,
			PlayerControllerAmbientResultMask,
			TEXT("Ambient local-player subsystem helper should resolve when the world context object is a player controller")));
	}

};
}
#endif
