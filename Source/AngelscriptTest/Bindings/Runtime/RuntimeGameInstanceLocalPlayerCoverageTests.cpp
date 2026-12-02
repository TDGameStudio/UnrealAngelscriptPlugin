#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
using namespace AngelscriptPreprocessorTestUtils;
namespace GameInstanceLocalPlayerTestHelpers
{
	static constexpr int32 LocalPlayerControllerId = 7;

	bool SetArgObjectChecked(
		FAutomationTestBase& Test,
		asIScriptContext& Context,
		asUINT ArgumentIndex,
		void* Object,
		const TCHAR* ContextLabel)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.AreEqual(
			static_cast<int32>(asSUCCESS),
			Context.SetArgObject(ArgumentIndex, Object),
			*FString::Printf(TEXT("%s should bind object argument %u"), ContextLabel, static_cast<uint32>(ArgumentIndex)));
	}

	struct FGameInstanceLocalPlayerFixture
	{
		~FGameInstanceLocalPlayerFixture()
		{
			Shutdown();
		}

		bool Initialize(FAutomationTestBase& Test)
		{
			FNoDiscardAsserter LocalAssert(Test);
			if (!LocalAssert.IsNotNull(GEngine, TEXT("GameInstance local-player bindings test should have a live GEngine")))
			{
				return false;
			}

			const FName PackageName = MakeUniqueObjectName(
				nullptr,
				UPackage::StaticClass(),
				FName(TEXT("/Angelscript_Test_GameInstanceLocalPlayer")));
			Package = NewObject<UPackage>(GetTransientPackage(), PackageName, RF_Transient);
			if (!LocalAssert.IsNotNull(Package, TEXT("GameInstance local-player bindings test should create a transient world package")))
			{
				return false;
			}

			GameInstance = NewObject<UGameInstance>(GEngine, UGameInstance::StaticClass());
			if (!LocalAssert.IsNotNull(GameInstance, TEXT("GameInstance local-player bindings test should create a standalone game instance")))
			{
				return false;
			}

			GameInstance->InitializeStandalone(TEXT("AngelscriptGameInstanceLocalPlayerWorld"), Package);
			World = GameInstance->GetWorld();
			WorldContext = GameInstance->GetWorldContext();
			if (!LocalAssert.IsNotNull(World, TEXT("GameInstance local-player bindings test should initialize a standalone world"))
				|| !LocalAssert.IsNotNull(WorldContext, TEXT("GameInstance local-player bindings test should expose a world context")))
			{
				return false;
			}

			UClass* ViewportClass = GEngine->GameViewportClientClass != nullptr
				? GEngine->GameViewportClientClass.Get()
				: UGameViewportClient::StaticClass();
			GameViewport = NewObject<UGameViewportClient>(GEngine, ViewportClass);
			if (!LocalAssert.IsNotNull(GameViewport, TEXT("GameInstance local-player bindings test should create a viewport client")))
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
}
TEST_CLASS_WITH_FLAGS(GameInstanceLocalPlayerCoverage, "Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }
    static asIScriptFunction* GetFunctionByDecl(FAutomationTestBase& Test,asIScriptModule& Module,const TCHAR* Declaration)
    {
        asIScriptFunction* Function=nullptr;
        for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
        {
            asIScriptFunction* Candidate=Module.GetFunctionByIndex(Index);
            if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"VerifyGameInstanceLocalPlayerCompat")==0)
            {
                if(!Test.TestNull(TEXT("Original local-player entry is unique"),Function))return nullptr;
                Function=Candidate;
            }
        }
        if(!Test.TestNotNull(Declaration,Function)
            || !Test.TestEqual(TEXT("Original local-player input count"),Function->GetParamCount(),asUINT(2))
            || !Test.TestEqual(TEXT("Original local-player mismatch return"),Function->GetReturnTypeId(),int32(asTYPEID_INT32)))return nullptr;
        const char* Names[]={"UWorld","UGameInstance"};
        for(asUINT Index=0;Index<2;++Index)
        {
            int32 Id=0;asDWORD Flags=0;
            if(!Test.TestTrue(TEXT("Original local-player object input metadata"),Function->GetParam(Index,&Id,&Flags)>=0 && !(Flags&asTM_INOUTREF)))return nullptr;
            auto* Info=Module.GetEngine()->GetTypeInfoById(Id);
            if(!Test.TestTrue(TEXT("Original local-player exact object types"),Info && FCStringAnsi::Strcmp(Info->GetName(),Names[Index])==0))return nullptr;
        }
        return Function;
    }

public:
	TEST_METHOD(GameInstanceAndLocalPlayer)
	{

		GameInstanceLocalPlayerTestHelpers::FGameInstanceLocalPlayerFixture Fixture;
		if (!Fixture.Initialize(*TestRunner)) return;

		UWorld* TestWorld = Fixture.World;
		UGameInstance* GameInstance = Fixture.GameInstance;
		ASSERT_THAT(IsNotNull(TestWorld));
		ASSERT_THAT(IsNotNull(GameInstance));

		const int32 InitialLocalPlayerCount = GameInstance->GetNumLocalPlayers();
		if (!this->Assert.AreEqual(
			0,
			InitialLocalPlayerCount,
			TEXT("GameInstance local-player bindings test should start from a world without pre-existing local players")))
		{
			return;
		}

		if (!this->Assert.IsTrue(
			GameInstance->FindLocalPlayerFromControllerId(GameInstanceLocalPlayerTestHelpers::LocalPlayerControllerId) == nullptr,
			TEXT("GameInstance local-player bindings test should reserve controller id 7 before script execution")))
		{
			return;
		}

		FString LocalPlayerCompatSource = TEXT(R"AS(
			int VerifyGameInstanceLocalPlayerCompat(UWorld ExpectedWorld, UGameInstance GameInstance)
			{
				int MismatchMask = 0;

				if (ExpectedWorld == null)
				{
					MismatchMask |= 1;
				}
				if (GameInstance == null)
				{
					MismatchMask |= 2;
				}
				if (MismatchMask != 0)
				{
					return MismatchMask;
				}

				if (GameInstance.GetNumLocalPlayers() != $INITIAL_COUNT$)
				{
					MismatchMask |= 4;
				}

				FString OutError;
				ULocalPlayer Created = GameInstance.CreateLocalPlayer($CONTROLLER_ID$, OutError, false);
				if (Created == null)
				{
					return MismatchMask | 8;
				}

				if (OutError.Len() != 0)
				{
					MismatchMask |= 16;
				}
				if (GameInstance.GetNumLocalPlayers() != ($INITIAL_COUNT$ + 1))
				{
					MismatchMask |= 32;
				}
				if (GameInstance.GetLocalPlayerByIndex($INITIAL_COUNT$) != Created)
				{
					MismatchMask |= 64;
				}
				if (GameInstance.FindLocalPlayerFromControllerId($CONTROLLER_ID$) != Created)
				{
					MismatchMask |= 128;
				}
				if (GameInstance.GetFirstGamePlayer() != Created)
				{
					MismatchMask |= 256;
				}
				if (Created.GetGameInstance() != GameInstance)
				{
					MismatchMask |= 512;
				}
				if (Created.GetWorld() != ExpectedWorld)
				{
					MismatchMask |= 1024;
				}
				if (Created.GetControllerId() != $CONTROLLER_ID$)
				{
					MismatchMask |= 2048;
				}
				if (GameInstance.GetFirstLocalPlayerController(ExpectedWorld) != null)
				{
					MismatchMask |= 4096;
				}

				if (!GameInstance.RemoveLocalPlayer(Created))
				{
					return MismatchMask | 8192;
				}

				if (GameInstance.GetNumLocalPlayers() != $INITIAL_COUNT$)
				{
					MismatchMask |= 16384;
				}
				if (GameInstance.FindLocalPlayerFromControllerId($CONTROLLER_ID$) != null)
				{
					MismatchMask |= 32768;
				}

				return MismatchMask;
			}
			)AS");
		LocalPlayerCompatSource.ReplaceInline(TEXT("$INITIAL_COUNT$"), *LexToString(InitialLocalPlayerCount));
		LocalPlayerCompatSource.ReplaceInline(TEXT("$CONTROLLER_ID$"), *LexToString(GameInstanceLocalPlayerTestHelpers::LocalPlayerControllerId));

		FScopedAngelscriptModule ModuleOwner(*TestRunner, TEXT("ASGameInstanceLocalPlayerCompat"), LocalPlayerCompatSource);
		asIScriptModule* Module = ModuleOwner.IsValid() ? &ModuleOwner.GetModule() : nullptr;
		if (Module == nullptr) return;

		FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine());
		ASSERT_THAT(IsNotNull(Owner));
		FAngelscriptEngineScope RuntimeScope(*Owner, TestWorld);

		asIScriptFunction* EntryFunction = GetFunctionByDecl(
			*TestRunner,
			*Module,
			TEXT("int VerifyGameInstanceLocalPlayerCompat(UWorld, UGameInstance)"));
		if (EntryFunction == nullptr) return;

		asIScriptContext* Context = Module->GetEngine()->CreateContext();
		ASSERT_THAT(IsNotNull(Context));

		ON_SCOPE_EXIT
		{
			if (Context != nullptr)
			{
				Context->Release();
			}
		};

		const int PrepareResult = Context->Prepare(EntryFunction);
		if (!this->Assert.AreEqual(
			static_cast<int32>(asSUCCESS),
			PrepareResult,
			TEXT("GameInstance local-player bindings test should prepare the verification function")))
		{
			return;
		}

		if (!GameInstanceLocalPlayerTestHelpers::SetArgObjectChecked(*TestRunner, *Context, 0, TestWorld, TEXT("VerifyGameInstanceLocalPlayerCompat"))
			|| !GameInstanceLocalPlayerTestHelpers::SetArgObjectChecked(*TestRunner, *Context, 1, GameInstance, TEXT("VerifyGameInstanceLocalPlayerCompat")))
		{
			return;
		}

		const int ExecuteResult = Context->Execute();
		if (!this->Assert.AreEqual(
			static_cast<int32>(asEXECUTION_FINISHED),
			ExecuteResult,
			TEXT("GameInstance local-player bindings test should execute the verification function")))
		{
			return;
		}

		const int32 ResultMask = static_cast<int32>(Context->GetReturnDWord());

		ASSERT_THAT(AreEqual(
			0,
			ResultMask,
			TEXT("GameInstance local-player bindings should preserve create, lookup, world/game-instance linkage and remove semantics")));
		ASSERT_THAT(AreEqual(
			InitialLocalPlayerCount,
			GameInstance->GetNumLocalPlayers(),
			TEXT("GameInstance local-player bindings test should restore the native local-player count after script removal")));
		ASSERT_THAT(IsTrue(
			GameInstance->FindLocalPlayerFromControllerId(GameInstanceLocalPlayerTestHelpers::LocalPlayerControllerId) == nullptr,
			TEXT("GameInstance local-player bindings test should remove the created controller-id lookup after script cleanup")));
		ASSERT_THAT(IsTrue(
			GameInstance->GetFirstLocalPlayerController(TestWorld) == nullptr,
			TEXT("GameInstance local-player bindings test should keep GetFirstLocalPlayerController native baseline at null when no controller is spawned")));
	}
};
#endif
