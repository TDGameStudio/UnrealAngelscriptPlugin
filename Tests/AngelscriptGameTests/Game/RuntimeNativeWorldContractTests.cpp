#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeWorldContractTests_NativeWorldContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeWorldContracts = FBindFixture_RuntimeNativeWorldContractTests_NativeWorldContracts_0;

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

    static FString OriginalProgram()
    { return TEXT(R"AS(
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
			)AS"); }
    int32 Verify(asIScriptModule& Module,UObject* Context,UWorld* World,ULevel* Level,UGameInstance* Instance,bool IsGame,uint32 Kind,uint32 Frame)
    {
        FASGlobalFunctionInvoker Invoke(*TestRunner,Module,TEXT("int VerifyWorldBindings(UObject, UWorld, ULevel, UGameInstance, bool, uint, uint)"));
        if(!Invoke.IsValid())return INDEX_NONE;
        Invoke.AddArgObject(Context);Invoke.AddArgObject(World);Invoke.AddArgObject(Level);Invoke.AddArgObject(Instance);
        Invoke.AddArg(IsGame);Invoke.AddArg(Kind);Invoke.AddArg(Frame);
        return Invoke.CallAndReturn<int32>(INDEX_NONE);
    }
    int32 VerifyActor(asIScriptModule& Module,AActor& Actor)
    {
        UWorld* World=Actor.GetWorld();
        return Verify(Module,&Actor,World,World->PersistentLevel,World->GetGameInstance(),World->IsGameWorld(),uint32(World->WorldType),uint32(GFrameNumber));
    }
public:
    void EveryOriginalWorldMismatchBitIsIndependentlyObservable()
    {
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
        AActor& Actor=Spawner.SpawnActor<AActor>();UWorld* World=Actor.GetWorld();
        ASSERT_THAT(IsNotNull(World));ASSERT_THAT(IsNotNull(World->PersistentLevel));ASSERT_THAT(IsNotNull(World->GetGameInstance()));
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASWorldMaskControls"),OriginalProgram());ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        FAngelscriptGameThreadScopeWorldContext Scope(&Actor,Module.GetModule().GetEngine());
        ASSERT_THAT(AreEqual(0,VerifyActor(Module.GetModule(),Actor)));
        for(int32 Bit=0;Bit<7;++Bit)
        {
            const int32 Result=Verify(Module.GetModule(),Bit==0?nullptr:&Actor,Bit==1?nullptr:World,
                Bit==3?nullptr:World->PersistentLevel,Bit==4?nullptr:World->GetGameInstance(),
                Bit==2?!World->IsGameWorld():World->IsGameWorld(),uint32(World->WorldType)^(Bit==5?16u:0u),uint32(GFrameNumber)^(Bit==6?1u:0u));
            ASSERT_THAT(AreEqual(1<<Bit,Result));
        }
    }
    void MissingContextReturnsTheCompleteOriginalFailureMask()
    {
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();AActor& Actor=Spawner.SpawnActor<AActor>();UWorld* World=Actor.GetWorld();
        ASSERT_THAT(IsNotNull(World));FScopedAngelscriptModule Module(*TestRunner,TEXT("ASWorldNoContext"),OriginalProgram());ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        FAngelscriptGameThreadScopeWorldContext Scope(nullptr,Module.GetModule().GetEngine());
        ASSERT_THAT(AreEqual(127,VerifyActor(Module.GetModule(),Actor)));
        ASSERT_THAT(AreEqual(126,Verify(Module.GetModule(),nullptr,nullptr,nullptr,nullptr,false,0,uint32(GFrameNumber))));
    }
    void NestedScopesRestoreBothWorldAndContextObject()
    {
        FActorTestSpawner First,Second;First.InitializeGameSubsystems();Second.InitializeGameSubsystems();
        AActor& A=First.SpawnActor<AActor>();AActor& B=Second.SpawnActor<AActor>();
        ASSERT_THAT(IsNotNull(A.GetWorld()));ASSERT_THAT(IsNotNull(B.GetWorld()));ASSERT_THAT(IsTrue(A.GetWorld()!=B.GetWorld()));
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASWorldNestedContext"),OriginalProgram());ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Module.GetModule().GetEngine());ASSERT_THAT(IsNotNull(Owner));
        UObject* BeforeAmbient=FAngelscriptEngine::GetAmbientWorldContext();UObject* BeforeOwner=Owner->GetCurrentWorldContextObject();
        {
            FAngelscriptGameThreadScopeWorldContext Outer(&A,Module.GetModule().GetEngine());
            ASSERT_THAT(AreEqual(0,VerifyActor(Module.GetModule(),A)));
            {FAngelscriptGameThreadScopeWorldContext Inner(&B,Module.GetModule().GetEngine());ASSERT_THAT(AreEqual(0,VerifyActor(Module.GetModule(),B)));}
            ASSERT_THAT(AreEqual(0,VerifyActor(Module.GetModule(),A)));
        }
        ASSERT_THAT(IsTrue(BeforeAmbient==FAngelscriptEngine::GetAmbientWorldContext()));
        ASSERT_THAT(IsTrue(BeforeOwner==Owner->GetCurrentWorldContextObject()));
    }
    void WorldKindUsesReadonlyPublicEnumAndOneByteNativeStorage()
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASWorldKindBytes"),TEXT("uint ReadKind(UWorld Value) { return uint(Value.WorldType); }"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        auto& SDK=*Module.GetModule().GetEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);ASSERT_THAT(IsNotNull(Owner));
        auto* Info=static_cast<asCScriptEngine&>(SDK).FindType("","UWorld");ASSERT_THAT(IsNotNull(Info));ASSERT_THAT(IsTrue((Info->GetFlags()&asOBJ_REF)!=0 && Info->GetUserData()==UWorld::StaticClass()));auto* Type=static_cast<asCObjectType*>(Info);
        asCObjectProperty* Property=nullptr;for(asUINT Index=0;Index<Type->properties.GetLength();++Index){asCObjectProperty* Item=Type->properties[Index];if(Item && Item->name=="WorldType")Property=Item;}
        ASSERT_THAT(IsNotNull(Property));ASSERT_THAT(IsTrue(Property->type.IsReadOnly()));ASSERT_THAT(IsTrue(Property->type.IsEnumType()));
        ASSERT_THAT(AreEqual(asBYTE(1),Property->nativeStorageByteSize));ASSERT_THAT(AreEqual(4,Property->type.GetSizeInMemoryBytes()));
        asIScriptFunction* Function=nullptr;for(asUINT Index=0;Index<Module.GetModule().GetFunctionCount();++Index){auto* Candidate=Module.GetModule().GetFunctionByIndex(Index);if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"ReadKind")==0)Function=Candidate;}
        ASSERT_THAT(IsNotNull(Function));ASSERT_THAT(AreEqual(asUINT(1),Function->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_UINT32),Function->GetReturnTypeId()));
        int32 Id=0;asDWORD Flags=0;ASSERT_THAT(IsTrue(Function->GetParam(0,&Id,&Flags)>=0 && !(Flags&asTM_INOUTREF)));ASSERT_THAT(IsTrue(FCStringAnsi::Strcmp(SDK.GetTypeInfoById(Id)->GetName(),"UWorld")==0));
        TStrongObjectPtr<UWorld> Native(NewObject<UWorld>(GetTransientPackage()));ASSERT_THAT(IsNotNull(Native.Get()));
        const EWorldType::Type Kinds[]={EWorldType::None,EWorldType::Game,EWorldType::Editor,EWorldType::PIE,EWorldType::EditorPreview,EWorldType::GamePreview,EWorldType::GameRPC,EWorldType::Inactive};
        FAngelscriptEngineScope Scope(*Owner);asIScriptContext* Context=SDK.CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};
        for(EWorldType::Type Kind:Kinds)
        {
            Native->WorldType=Kind;
            ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(0,Native.Get())));
            ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(uint32(Kind),uint32(Context->GetReturnDWord())));
        }
    }
    void WorldKindAssignmentRemainsRejectedBeforePublication()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);FCompileObservation Observation;
        const bool Compiled=Runtime.Compile(FName(TEXT("ASWorldKindReadonly")),TEXT("ASWorldKindReadonly.as"),TEXT("void Change(UWorld Value) { Value.WorldType=EWorldType::Game; }"),Observation);
        ASSERT_THAT(IsFalse(Compiled));ASSERT_THAT(AreEqual(0,Observation.CompiledModuleCount));
        ASSERT_THAT(IsTrue(Observation.Diagnostics.ContainsByPredicate([](const FCompileDiagnosticObservation& Diagnostic)
        {return Diagnostic.bIsError && Diagnostic.Message.Contains(TEXT("assignment-requires-modifiable-lvalue"),ESearchCase::CaseSensitive);} )));
    }
};

TEST_CASE("AngelscriptBind.Game.NativeWorldContracts.EveryOriginalWorldMismatchBitIsIndependentlyObservable", "[Game][NativeWorldContracts]")
{
	FBindFixture_RuntimeNativeWorldContractTests_NativeWorldContracts_0 FixtureInstance;
	FixtureInstance.EveryOriginalWorldMismatchBitIsIndependentlyObservable();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldContracts.MissingContextReturnsTheCompleteOriginalFailureMask", "[Game][NativeWorldContracts]")
{
	FBindFixture_RuntimeNativeWorldContractTests_NativeWorldContracts_0 FixtureInstance;
	FixtureInstance.MissingContextReturnsTheCompleteOriginalFailureMask();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldContracts.NestedScopesRestoreBothWorldAndContextObject", "[Game][NativeWorldContracts]")
{
	FBindFixture_RuntimeNativeWorldContractTests_NativeWorldContracts_0 FixtureInstance;
	FixtureInstance.NestedScopesRestoreBothWorldAndContextObject();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldContracts.WorldKindUsesReadonlyPublicEnumAndOneByteNativeStorage", "[Game][NativeWorldContracts]")
{
	FBindFixture_RuntimeNativeWorldContractTests_NativeWorldContracts_0 FixtureInstance;
	FixtureInstance.WorldKindUsesReadonlyPublicEnumAndOneByteNativeStorage();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldContracts.WorldKindAssignmentRemainsRejectedBeforePublication", "[Game][NativeWorldContracts]")
{
	FBindFixture_RuntimeNativeWorldContractTests_NativeWorldContracts_0 FixtureInstance;
	FixtureInstance.WorldKindAssignmentRemainsRejectedBeforePublication();
}

#endif
