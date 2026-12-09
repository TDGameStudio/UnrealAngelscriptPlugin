#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeWorldBindingsCoverageTests_WorldBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using WorldBindingsCoverage = FBindFixture_RuntimeWorldBindingsCoverageTests_WorldBindingsCoverage_0;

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
    class FASGlobalFunctionInvoker
    {
        FAutomationTestBase& Test;
        asIScriptEngine& SDK;
        FAngelscriptEngine* Owner=nullptr;
        asIScriptFunction* Function=nullptr;
        asIScriptContext* Context=nullptr;
        asUINT Next=0;
        bool Valid=false;
    public:
        FASGlobalFunctionInvoker(FAutomationTestBase& InTest,asIScriptModule& Module,const TCHAR* Declaration)
            :Test(InTest),SDK(*Module.GetEngine()),Owner(FAngelscriptEngine::TryGetByScriptEngine(&SDK))
        {
            for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
            {
                asIScriptFunction* Candidate=Module.GetFunctionByIndex(Index);
                if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"VerifyWorldBindings")==0)
                {
                    if(!Test.TestNull(TEXT("Original world entry has a unique name"),Function))return;
                    Function=Candidate;
                }
            }
            if(!Test.TestNotNull(Declaration,Function)||!Test.TestNotNull(TEXT("World call uses its owning Runtime"),Owner))return;
            FAngelscriptEngineScope Scope(*Owner);
            Context=SDK.CreateContext();
            Valid=Test.TestNotNull(TEXT("World call context"),Context)
                && Test.TestEqual(TEXT("Original world function has all seven parameters"),Function->GetParamCount(),asUINT(7))
                && Test.TestEqual(TEXT("Prepare original world function"),Context->Prepare(Function),int32(asSUCCESS));
        }
        ~FASGlobalFunctionInvoker(){if(Context){FAngelscriptEngineScope Scope(*Owner);Context->Release();}}
        FASGlobalFunctionInvoker(const FASGlobalFunctionInvoker&)=delete;
        FASGlobalFunctionInvoker& operator=(const FASGlobalFunctionInvoker&)=delete;
        bool IsValid() const{return Valid;}
        void AddArgObject(UObject* Value)
        {
            if(!Valid)return;
            const char* Names[]={"UObject","UWorld","ULevel","UGameInstance"};
            UClass* Classes[]={UObject::StaticClass(),UWorld::StaticClass(),ULevel::StaticClass(),UGameInstance::StaticClass()};
            int32 Id=0;asDWORD Flags=0;
            Valid=Test.TestTrue(TEXT("Original world object input metadata"),Next<4 && Function->GetParam(Next,&Id,&Flags)>=0 && !(Flags&asTM_INOUTREF));
            auto* Type=Valid?SDK.GetTypeInfoById(Id):nullptr;
            Valid=Valid && Test.TestTrue(TEXT("Original world argument keeps its exact object type"),Type && FCStringAnsi::Strcmp(Type->GetName(),Names[Next])==0 && (!Value||Value->IsA(Classes[Next])));
            if(!Valid)return;
            FAngelscriptEngineScope Scope(*Owner);
            Valid=Test.TestEqual(TEXT("Pass original world object"),Context->SetArgObject(Next++,Value),int32(asSUCCESS));
        }
        void AddArg(bool Value)
        {
            if(!Valid)return;
            int32 Id=0;asDWORD Flags=0;
            Valid=Test.TestTrue(TEXT("Original world boolean metadata"),Next==4 && Function->GetParam(Next,&Id,&Flags)>=0 && Id==asTYPEID_BOOL && !(Flags&asTM_INOUTREF));
            if(!Valid)return;
            FAngelscriptEngineScope Scope(*Owner);Valid=Test.TestEqual(TEXT("Pass original game-world boolean"),Context->SetArgByte(Next++,Value?1:0),int32(asSUCCESS));
        }
        void AddArg(uint32 Value)
        {
            if(!Valid)return;
            int32 Id=0;asDWORD Flags=0;
            Valid=Test.TestTrue(TEXT("Original world uint metadata"),(Next==5||Next==6) && Function->GetParam(Next,&Id,&Flags)>=0 && Id==asTYPEID_UINT32 && !(Flags&asTM_INOUTREF));
            if(!Valid)return;
            FAngelscriptEngineScope Scope(*Owner);Valid=Test.TestEqual(TEXT("Pass original world/frame uint"),Context->SetArgDWord(Next++,Value),int32(asSUCCESS));
        }
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T,int32>);
            if(!Valid || !Test.TestEqual(TEXT("Supply all original world arguments"),Next,asUINT(7))
                || !Test.TestEqual(TEXT("Original world mismatch mask return type"),Function->GetReturnTypeId(),int32(asTYPEID_INT32)))return Fallback;
            FAngelscriptEngineScope Scope(*Owner);
            if(!Test.TestEqual(TEXT("Execute whole original world verification"),Context->Execute(),int32(asEXECUTION_FINISHED)))return Fallback;
            return static_cast<int32>(Context->GetReturnDWord());
        }
    };

public:
	void ContextAndGlobals()
	{

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();

		AActor& ContextActor = Spawner.SpawnActor<AActor>();
		UWorld* TestWorld = ContextActor.GetWorld();
		ASSERT_THAT(IsNotNull(TestWorld, TEXT("World context bindings test should access the spawned test world")));

		ULevel* PersistentLevel = TestWorld->PersistentLevel;
		UGameInstance* GameInstance = TestWorld->GetGameInstance();
		ASSERT_THAT(IsNotNull(PersistentLevel, TEXT("World context bindings test should expose a persistent level")));
		ASSERT_THAT(IsNotNull(GameInstance, TEXT("World context bindings test should expose a game instance")));

		const FString ScriptSource = TEXT(R"AS(
			int VerifyWorldBindings(
			UObject ExpectedContext,
			UWorld ExpectedWorld,
			ULevel ExpectedPersistentLevel,
			UGameInstance ExpectedGameInstance,
			bool bExpectedIsGameWorld,
			uint ExpectedWorldType,
			uint ExpectedFrameNumber)
			{
				int MismatchMask = 0;

				if (__WorldContext() != ExpectedContext)
				{
					MismatchMask |= 1;
				}

				UWorld CurrentWorld = GetCurrentWorld();
				if (CurrentWorld == nullptr)
				{
					return MismatchMask | 2 | 4 | 8 | 16 | 32 | 64;
				}

				if (CurrentWorld != ExpectedWorld)
				{
					MismatchMask |= 2;
				}
				if (CurrentWorld.IsGameWorld() != bExpectedIsGameWorld)
				{
					MismatchMask |= 4;
				}
				if (CurrentWorld.GetPersistentLevel() != ExpectedPersistentLevel)
				{
					MismatchMask |= 8;
				}
				if (CurrentWorld.GetGameInstance() != ExpectedGameInstance)
				{
					MismatchMask |= 16;
				}
				if (uint(CurrentWorld.WorldType) != ExpectedWorldType)
				{
					MismatchMask |= 32;
				}
				if (GFrameNumber != ExpectedFrameNumber)
				{
					MismatchMask |= 64;
				}

				return MismatchMask;
			}
			)AS");

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASWorld_ContextGlobals"), ScriptSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		FAngelscriptGameThreadScopeWorldContext WorldContextScope(&ContextActor, M.GetEngine());

		const bool bExpectedIsGameWorld = TestWorld->IsGameWorld();
		const uint32 ExpectedWorldType = static_cast<uint32>(TestWorld->WorldType);
		const uint32 ExpectedFrameNumber = static_cast<uint32>(GFrameNumber);

		FASGlobalFunctionInvoker Invoker(*TestRunner, M,
			TEXT("int VerifyWorldBindings(UObject, UWorld, ULevel, UGameInstance, bool, uint, uint)"));
		if (!Invoker.IsValid()) return;
		Invoker.AddArgObject(&ContextActor);
		Invoker.AddArgObject(TestWorld);
		Invoker.AddArgObject(PersistentLevel);
		Invoker.AddArgObject(GameInstance);
		Invoker.AddArg(bExpectedIsGameWorld);
		Invoker.AddArg(ExpectedWorldType);
		Invoker.AddArg(ExpectedFrameNumber);

		const int32 ResultMask = Invoker.CallAndReturn<int32>(INDEX_NONE);

		ASSERT_THAT(AreEqual(
			0,
			ResultMask,
			TEXT("World context bindings should preserve world context, world globals, persistent level, game instance, world type and frame number")));
		ASSERT_THAT(IsTrue(
			bExpectedIsGameWorld,
			TEXT("World context bindings test should observe a game world in the spawned test case world")));
		ASSERT_THAT(AreEqual(
			static_cast<uint32>(TestWorld->WorldType),
			ExpectedWorldType,
			TEXT("World context bindings test should use the native world type baseline")));
		ASSERT_THAT(AreEqual(
			static_cast<uint32>(GFrameNumber),
			ExpectedFrameNumber,
			TEXT("World context bindings test should capture the current frame number baseline")));
	}
};

TEST_CASE("AngelscriptBind.Game.WorldBindingsCoverage.ContextAndGlobals", "[Game][WorldBindingsCoverage]")
{
	FBindFixture_RuntimeWorldBindingsCoverageTests_WorldBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ContextAndGlobals();
}

#endif
