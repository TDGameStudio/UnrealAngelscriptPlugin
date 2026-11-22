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
namespace NativeLocalPlayerControlHelpers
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
TEST_CLASS_WITH_FLAGS(NativeLocalPlayerContracts, "Angelscript.UnitTest.Bindings",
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
    void Invoke(asIScriptModule& Module,TConstArrayView<UObject*> Arguments)
    {
        auto& SDK=*Module.GetEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);ASSERT_THAT(IsNotNull(Owner));
        asIScriptFunction* Function=nullptr;for(asUINT Index=0;Index<Module.GetFunctionCount();++Index){auto* Candidate=Module.GetFunctionByIndex(Index);if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"Run")==0)Function=Candidate;}
        ASSERT_THAT(IsNotNull(Function));ASSERT_THAT(AreEqual(asUINT(Arguments.Num()),Function->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_INT32),Function->GetReturnTypeId()));
        for(int32 Index=0;Index<Arguments.Num();++Index){int32 Id=0;asDWORD Flags=0;ASSERT_THAT(IsTrue(Function->GetParam(Index,&Id,&Flags)>=0 && !(Flags&asTM_INOUTREF)));auto* Info=SDK.GetTypeInfoById(Id);ASSERT_THAT(IsNotNull(Info));ASSERT_THAT(IsTrue(FCStringAnsi::Strcmp(Info->GetName(),Index%2==0?"UWorld":"UGameInstance")==0));}
        FAngelscriptEngineScope Scope(*Owner,Arguments.Num()?Arguments[0]:nullptr);asIScriptContext* Context=SDK.CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};
        ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));
        for(int32 Index=0;Index<Arguments.Num();++Index)ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(Index,Arguments[Index])));
        ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(1,int32(Context->GetReturnDWord())));
    }
    void RunSingle(const FString& Source,int32 MaxPlayers=2)
    {
        NativeLocalPlayerControlHelpers::FGameInstanceLocalPlayerFixture Fixture;ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));Fixture.GameViewport->MaxSplitscreenPlayers=MaxPlayers;
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeLocalPlayer"),Source);ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        UObject* Args[]={Fixture.World,Fixture.GameInstance};Invoke(Module.GetModule(),MakeArrayView(Args));
        ASSERT_THAT(AreEqual(0,Fixture.GameInstance->GetNumLocalPlayers()));ASSERT_THAT(IsNull(Fixture.GameInstance->GetFirstGamePlayer()));
    }
public:
    TEST_METHOD(EmptyInstanceQueriesAndDefaultWorldArgumentMatchNativeState)
    { RunSingle(TEXT("int Run(UWorld World,UGameInstance Game) { return Game.GetNumLocalPlayers()==0 && Game.GetFirstGamePlayer()==null && Game.FindLocalPlayerFromControllerId(0)==null && Game.GetFirstLocalPlayerController()==null && Game.GetFirstLocalPlayerController(World)==null?1:0; }")); }
    TEST_METHOD(TwoPlayersKeepIndependentIdsAndReindexAfterRemoval)
    { RunSingle(TEXT("int Run(UWorld World,UGameInstance Game) { FString Error; ULocalPlayer First=Game.CreateLocalPlayer(0,Error,false); if(First==null || Error.Len()!=0) return -1; ULocalPlayer Second=Game.CreateLocalPlayer(1,Error,false); if(Second==null || Error.Len()!=0 || First==Second) return -2; if(Game.GetNumLocalPlayers()!=2 || Game.GetLocalPlayerByIndex(0)!=First || Game.GetLocalPlayerByIndex(1)!=Second || Game.FindLocalPlayerFromControllerId(0)!=First || Game.FindLocalPlayerFromControllerId(1)!=Second || First.GetControllerId()!=0 || Second.GetControllerId()!=1 || First.GetGameInstance()!=Game || Second.GetGameInstance()!=Game || First.GetWorld()!=World || Second.GetWorld()!=World) return -3; if(!Game.RemoveLocalPlayer(First) || Game.GetNumLocalPlayers()!=1 || Game.GetLocalPlayerByIndex(0)!=Second || Game.GetFirstGamePlayer()!=Second || Game.FindLocalPlayerFromControllerId(0)!=null) return -4; return Game.RemoveLocalPlayer(Second) && Game.GetNumLocalPlayers()==0 && Game.FindLocalPlayerFromControllerId(1)==null?1:0; }")); }
    TEST_METHOD(DuplicateControllerFailureMatchesNativeErrorAndPreservesThePlayer)
    {
        FString Expected;
        {
            NativeLocalPlayerControlHelpers::FGameInstanceLocalPlayerFixture Native;ASSERT_THAT(IsTrue(Native.Initialize(*TestRunner)));Native.GameViewport->MaxSplitscreenPlayers=2;
            FString Error;ULocalPlayer* First=Native.GameInstance->CreateLocalPlayer(0,Error,false);ASSERT_THAT(IsNotNull(First));
            ASSERT_THAT(IsNull(Native.GameInstance->CreateLocalPlayer(0,Expected,false)));ASSERT_THAT(IsTrue(!Expected.IsEmpty()));ASSERT_THAT(AreEqual(1,Native.GameInstance->GetNumLocalPlayers()));ASSERT_THAT(IsTrue(Native.GameInstance->RemoveLocalPlayer(First)));
        }
        FString Source=TEXT("int Run(UWorld World,UGameInstance Game) { FString Error; ULocalPlayer First=Game.CreateLocalPlayer(0,Error,false); if(First==null) return -1; ULocalPlayer Duplicate=Game.CreateLocalPlayer(0,Error,false); if(Duplicate!=null || Error!=\"__ERROR__\" || Game.GetNumLocalPlayers()!=1 || Game.GetFirstGamePlayer()!=First || Game.FindLocalPlayerFromControllerId(0)!=First) return -2; return Game.RemoveLocalPlayer(First) && Game.GetNumLocalPlayers()==0?1:0; }");
        Source.ReplaceInline(TEXT("__ERROR__"),*Expected.ReplaceCharWithEscapedChar(),ESearchCase::CaseSensitive);RunSingle(Source);
    }
    TEST_METHOD(CapacityFailureMatchesNativeErrorWithoutRegisteringAPlayer)
    {
        FString Expected;
        {
            NativeLocalPlayerControlHelpers::FGameInstanceLocalPlayerFixture Native;ASSERT_THAT(IsTrue(Native.Initialize(*TestRunner)));Native.GameViewport->MaxSplitscreenPlayers=0;
            ASSERT_THAT(IsNull(Native.GameInstance->CreateLocalPlayer(0,Expected,false)));ASSERT_THAT(IsTrue(!Expected.IsEmpty()));ASSERT_THAT(AreEqual(0,Native.GameInstance->GetNumLocalPlayers()));
        }
        FString Source=TEXT("int Run(UWorld World,UGameInstance Game) { FString Error; ULocalPlayer Player=Game.CreateLocalPlayer(0,Error,false); return Player==null && Error==\"__ERROR__\" && Game.GetNumLocalPlayers()==0 && Game.GetFirstGamePlayer()==null && Game.FindLocalPlayerFromControllerId(0)==null?1:0; }");
        Source.ReplaceInline(TEXT("__ERROR__"),*Expected.ReplaceCharWithEscapedChar(),ESearchCase::CaseSensitive);RunSingle(Source,0);
    }
    TEST_METHOD(TwoInstancesWithTheSameControllerIdRemainIndependent)
    {
        NativeLocalPlayerControlHelpers::FGameInstanceLocalPlayerFixture First,Second;ASSERT_THAT(IsTrue(First.Initialize(*TestRunner)));ASSERT_THAT(IsTrue(Second.Initialize(*TestRunner)));First.GameViewport->MaxSplitscreenPlayers=2;Second.GameViewport->MaxSplitscreenPlayers=2;
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASLocalPlayerIsolation"),TEXT("int Run(UWorld FirstWorld,UGameInstance First,UWorld SecondWorld,UGameInstance Second) { FString Error; ULocalPlayer A=First.CreateLocalPlayer(0,Error,false); ULocalPlayer B=Second.CreateLocalPlayer(0,Error,false); if(A==null || B==null || A==B || A.GetGameInstance()!=First || B.GetGameInstance()!=Second || A.GetWorld()!=FirstWorld || B.GetWorld()!=SecondWorld || First.GetNumLocalPlayers()!=1 || Second.GetNumLocalPlayers()!=1) return -1; if(!First.RemoveLocalPlayer(A) || First.GetNumLocalPlayers()!=0 || Second.FindLocalPlayerFromControllerId(0)!=B || Second.GetNumLocalPlayers()!=1) return -2; return Second.RemoveLocalPlayer(B) && Second.GetNumLocalPlayers()==0?1:0; }"));
        ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;UObject* Args[]={First.World,First.GameInstance,Second.World,Second.GameInstance};Invoke(Module.GetModule(),MakeArrayView(Args));
        ASSERT_THAT(AreEqual(0,First.GameInstance->GetNumLocalPlayers()));ASSERT_THAT(AreEqual(0,Second.GameInstance->GetNumLocalPlayers()));
    }
};
#endif
