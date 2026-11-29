#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/ScopedMovementUpdate.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeNativeSceneComponentContractTests_NativeSceneComponentContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeSceneComponentContracts = FBindFixture_RuntimeNativeSceneComponentContractTests_NativeSceneComponentContracts_0;

    struct FScene
    {
        FActorTestSpawner Spawner;
        AActor* Actor=nullptr;
        USceneComponent* Root=nullptr;
        USceneComponent* Child=nullptr;
        UStaticMeshComponent* Mesh=nullptr;
        UStaticMeshComponent* Grandchild=nullptr;
        FScene()
        {
            Spawner.InitializeGameSubsystems();Actor=&Spawner.SpawnActor<AActor>();
            Root=NewObject<USceneComponent>(Actor,TEXT("NativeSceneRoot"));Actor->AddInstanceComponent(Root);Actor->SetRootComponent(Root);Root->RegisterComponent();
            Child=NewObject<USceneComponent>(Actor,TEXT("NativeSceneChild"));Actor->AddInstanceComponent(Child);Child->SetupAttachment(Root);Child->RegisterComponent();
            Mesh=NewObject<UStaticMeshComponent>(Actor,TEXT("NativeSceneMesh"));Actor->AddInstanceComponent(Mesh);Mesh->SetupAttachment(Root);Mesh->RegisterComponent();
            Grandchild=NewObject<UStaticMeshComponent>(Actor,TEXT("NativeSceneGrandchild"));Actor->AddInstanceComponent(Grandchild);Grandchild->SetupAttachment(Child);Grandchild->RegisterComponent();
        }
    };
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        asIScriptModule* Module=nullptr;
        explicit FProgram(FAutomationTestBase& Test):Fixture(Test)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            const bool Ready=Fixture.Compile(TEXT("ASNativeSceneContracts"),TEXT("ASNativeSceneContracts.as"),TEXT(R"AS(
                int Count(USceneComponent Root) { return Root.GetNumChildrenComponents(); }
                UStaticMeshComponent MeshChild(USceneComponent Root) { return Root.GetChildComponentByClass(UStaticMeshComponent::StaticClass()); }
                void Query(USceneComponent Root, TArray<USceneComponent>&inout Items, bool Recursive) { Root.GetChildrenComponentsByClass(USceneComponent::StaticClass(),Recursive,Items); }
                void Good(USceneComponent Root, TArray<USceneComponent>&inout Items) { Root.GetChildrenComponentsByClass(USceneComponent::StaticClass(),false,Items); }
                void WrongPrimitive(USceneComponent Root, TArray<int>&inout Items) { Root.GetChildrenComponentsByClass(USceneComponent::StaticClass(),false,Items); }
                void WrongActor(USceneComponent Root, TArray<AActor>&inout Items) { Root.GetChildrenComponentsByClass(USceneComponent::StaticClass(),false,Items); }
                void WrongClass(USceneComponent Root, TArray<UStaticMeshComponent>&inout Items) { Root.GetChildrenComponentsByClass(USceneComponent::StaticClass(),false,Items); }
                void NullClass(USceneComponent Root, TArray<USceneComponent>&inout Items) { Root.GetChildrenComponentsByClass(nullptr,false,Items); }
                int Nested(USceneComponent Root)
                {
                    FScopedMovementUpdate Outer(Root);Root.SetRelativeLocation(FVector(2,3,4));
                    { FScopedMovementUpdate Inner(Root);Root.SetRelativeLocation(FVector(5,6,7)); }
                    Root.SetRelativeLocation(FVector(8,9,10));return 17;
                }
                int Early(USceneComponent Root) { FScopedMovementUpdate Scope(Root);Root.SetRelativeLocation(FVector(17,-2,6));return 23; }
                int Loop(USceneComponent Root)
                {
                    for(int Index=0;Index<3;++Index)
                    {
                        FScopedMovementUpdate Scope(Root);Root.SetRelativeLocation(FVector(Index+1,0,0));
                        if(Index<2)continue;break;
                    }
                    return 31;
                }
                int Fail(USceneComponent Root, int Divisor) { FScopedMovementUpdate Scope(Root);Root.SetRelativeLocation(FVector(9,1,2));return 1/Divisor; }
                int After(USceneComponent Root) { FScopedMovementUpdate Scope(Root);Root.SetRelativeLocation(FVector(13,4,5));return 47; }
                int CameraMatches(APlayerController Controller, APlayerCameraManager Expected) { return Controller.GetPlayerCameraManager()==Expected?1:0; }
            )AS"),Observation);
            if(!Test.TestTrue(TEXT("Native scene contract program reaches real Runtime Ready"),Ready))return;
            Module=Fixture.CompiledOwner->GetScriptEngine()->GetModule("ASNativeSceneContracts");Test.TestNotNull(TEXT("Native scene contract disk module published"),Module);
        }
        FAngelscriptEngine* Owner(){return Module?FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine()):nullptr;}
        asIScriptFunction* Find(FAutomationTestBase& Test,const ANSICHAR* Name)
        {
            asIScriptFunction* Found=nullptr;
            if(!Module)return nullptr;
            for(asUINT Index=0;Index<Module->GetFunctionCount();++Index)
            {
                auto* Function=Module->GetFunctionByIndex(Index);
                if(!Function || Function->GetObjectType() || *Function->GetNamespace() || FCStringAnsi::Strcmp(Function->GetName(),Name)!=0)continue;
                if(!Test.TestNull(TEXT("Native contract function has a unique global identity"),Found))return nullptr;Found=Function;
            }
            Test.TestNotNull(UTF8_TO_TCHAR(Name),Found);return Found;
        }
    };
    struct FCall
    {
        FAutomationTestBase& Test;FProgram& Program;asIScriptContext* Context=nullptr;UObject* WorldContext=nullptr;
        FCall(FAutomationTestBase& InTest,FProgram& InProgram):Test(InTest),Program(InProgram)
        {if(Program.Module){FAngelscriptEngineScope Scope(*Program.Owner());Context=Program.Module->GetEngine()->CreateContext();Test.TestNotNull(TEXT("Actual native contract VM context"),Context);}}
        ~FCall(){if(Context){FAngelscriptEngineScope Scope(*Program.Owner(),WorldContext);Context->Release();}}
        bool Prepare(const ANSICHAR* Name)
        {
            if(!Context)return false;FAngelscriptEngineScope Scope(*Program.Owner(),WorldContext);
            auto* Function=Program.Find(Test,Name);return Function && Test.TestEqual(TEXT("Prepare actual native contract function"),Context->Prepare(Function),int32(asSUCCESS));
        }
        bool Object(asUINT Index,UObject* Value)
        {if(Index==0)WorldContext=Value;return Test.TestEqual(TEXT("Bind real native object identity"),Context->SetArgObject(Index,Value),int32(asSUCCESS));}
        bool Address(asUINT Index,void* Value)
        {return Test.TestEqual(TEXT("Bind actual native mutable output array"),Context->SetArgAddress(Index,Value),int32(asSUCCESS));}
        bool Run(int32 Expected=asEXECUTION_FINISHED)
        {FAngelscriptEngineScope Scope(*Program.Owner(),WorldContext);return Test.TestEqual(TEXT("Execute actual native contract"),Context->Execute(),Expected);}
        bool Unprepare()
        {FAngelscriptEngineScope Scope(*Program.Owner(),WorldContext);return Test.TestEqual(TEXT("Unprepare native scope/exception state"),Context->Unprepare(),int32(asSUCCESS));}
        int32 Result()const{return int32(Context->GetReturnDWord());}
    };
    static void SetNative(USceneComponent* Root,const FVector& Value){Root->SetRelativeLocation(Value);Root->UpdateComponentToWorld();}
    void CheckState(const FScene& Native,const FScene& Script)
    {
        ASSERT_THAT(IsNull(Script.Root->GetCurrentScopedMovement(),TEXT("Script scope stack is empty after native destruction")));
        ASSERT_THAT(IsTrue(Script.Root->GetRelativeLocation().Equals(Native.Root->GetRelativeLocation(),0)));
        ASSERT_THAT(IsTrue(Script.Root->GetComponentTransform().Equals(Native.Root->GetComponentTransform(),0)));
        ASSERT_THAT(IsTrue(Script.Child->GetComponentTransform().Equals(Native.Child->GetComponentTransform(),0)));
        ASSERT_THAT(IsTrue(Script.Grandchild->GetComponentTransform().Equals(Native.Grandchild->GetComponentTransform(),0)));
    }
public:
    void ChildCountTypedLookupAndAppendOutputsMatchNativeDirectAndRecursiveQueries()
    {
        FScene Scene;FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;
        FCall Call(*TestRunner,Program);
        if(!Call.Prepare("Count") || !Call.Object(0,Scene.Root) || !Call.Run())return;
        ASSERT_THAT(AreEqual(Scene.Root->GetNumChildrenComponents(),Call.Result()));
        ASSERT_THAT(IsTrue(Call.Unprepare()));
        if(!Call.Prepare("MeshChild") || !Call.Object(0,Scene.Root) || !Call.Run())return;
        USceneComponent* NativeMatch=nullptr;
        for(int32 Index=0;Index<Scene.Root->GetNumChildrenComponents();++Index){auto* Child=Scene.Root->GetChildComponent(Index);if(Child && Child->IsA<UStaticMeshComponent>()){NativeMatch=Child;break;}}
        ASSERT_THAT(IsTrue(Call.Context->GetReturnObject()==NativeMatch));
        ASSERT_THAT(IsTrue(Call.Unprepare()));
        for(const bool Recursive:{false,true})
        {
            TArray<USceneComponent*> NativeChildren;Scene.Root->GetChildrenComponents(Recursive,NativeChildren);
            TArray<USceneComponent*> Actual{Scene.Root};TArray<USceneComponent*> Expected{Scene.Root};
            for(int32 Repeat=0;Repeat<2;++Repeat)
            {
                Expected.Append(NativeChildren);
                if(!Call.Prepare("Query") || !Call.Object(0,Scene.Root) || !Call.Address(1,&Actual) || !TestRunner->TestEqual(TEXT("Actual recursive query flag"),Call.Context->SetArgByte(2,Recursive?1:0),int32(asSUCCESS)) || !Call.Run())return;
                ASSERT_THAT(AreEqual(Expected.Num(),Actual.Num()));
                for(int32 Index=0;Index<FMath::Min(Expected.Num(),Actual.Num());++Index)ASSERT_THAT(IsTrue(Expected[Index]==Actual[Index]));
                ASSERT_THAT(IsTrue(Call.Unprepare()));
            }
        }
    }
    void InvalidChildOutputsAndClassContractsKeepArraysAndContextCanRetry()
    {
        FScene Scene;FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;
        FCall Call(*TestRunner,Program);TArray<int32> Integers{37,-5};TArray<AActor*> Actors{Scene.Actor};TArray<UStaticMeshComponent*> Meshes{Scene.Mesh};TArray<USceneComponent*> NullClass{Scene.Root};
        const ANSICHAR* Names[]={"WrongPrimitive","WrongActor","WrongClass","NullClass"};void* Arrays[]={&Integers,&Actors,&Meshes,&NullClass};
        for(int32 Index=0;Index<4;++Index)
        {
            if(!Call.Prepare(Names[Index]) || !Call.Object(0,Scene.Root) || !Call.Address(1,Arrays[Index]) || !Call.Run(asEXECUTION_EXCEPTION))return;
            const FString Error(UTF8_TO_TCHAR(Call.Context->GetExceptionString()));
            ASSERT_THAT(IsTrue(Error.Contains(Index<2?TEXT("must take a TArray of scene components"):Index==2?TEXT("not a child of array element class"):TEXT("Component class was null"))));
            ASSERT_THAT(AreEqual(2,Integers.Num()));ASSERT_THAT(AreEqual(37,Integers[0]));ASSERT_THAT(AreEqual(-5,Integers[1]));
            ASSERT_THAT(AreEqual(1,Actors.Num()));ASSERT_THAT(IsTrue(Actors[0]==Scene.Actor));
            ASSERT_THAT(AreEqual(1,Meshes.Num()));ASSERT_THAT(IsTrue(Meshes[0]==Scene.Mesh));
            ASSERT_THAT(AreEqual(1,NullClass.Num()));ASSERT_THAT(IsTrue(NullClass[0]==Scene.Root));
            ASSERT_THAT(IsTrue(Call.Unprepare()));TArray<USceneComponent*> Good;
            if(!Call.Prepare("Good") || !Call.Object(0,Scene.Root) || !Call.Address(1,&Good) || !Call.Run())return;
            TArray<USceneComponent*> Expected;Scene.Root->GetChildrenComponents(false,Expected);
            ASSERT_THAT(AreEqual(Expected.Num(),Good.Num()));for(int32 Item=0;Item<FMath::Min(Expected.Num(),Good.Num());++Item)ASSERT_THAT(IsTrue(Expected[Item]==Good[Item]));
            ASSERT_THAT(IsTrue(Call.Unprepare()));
        }
    }
    void NestedAndEarlyReturnMovementScopesMatchActualNativeScopeResults()
    {
        FScene Native,Script;FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        {FScopedMovementUpdate Outer(Native.Root);SetNative(Native.Root,FVector(2,3,4));{FScopedMovementUpdate Inner(Native.Root);SetNative(Native.Root,FVector(5,6,7));}SetNative(Native.Root,FVector(8,9,10));}
        if(!Call.Prepare("Nested") || !Call.Object(0,Script.Root) || !Call.Run())return;ASSERT_THAT(AreEqual(17,Call.Result()));CheckState(Native,Script);ASSERT_THAT(IsTrue(Call.Unprepare()));
        {FScopedMovementUpdate Scope(Native.Root);SetNative(Native.Root,FVector(17,-2,6));}
        if(!Call.Prepare("Early") || !Call.Object(0,Script.Root) || !Call.Run())return;ASSERT_THAT(AreEqual(23,Call.Result()));CheckState(Native,Script);
    }
    void LoopAndExceptionMovementScopeCleanupAllowsRetryOnSameContext()
    {
        FScene Native,Script;FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        for(int32 Index=0;Index<3;++Index){FScopedMovementUpdate Scope(Native.Root);SetNative(Native.Root,FVector(Index+1,0,0));if(Index<2)continue;break;}
        if(!Call.Prepare("Loop") || !Call.Object(0,Script.Root) || !Call.Run())return;ASSERT_THAT(AreEqual(31,Call.Result()));CheckState(Native,Script);ASSERT_THAT(IsTrue(Call.Unprepare()));
        if(!Call.Prepare("Fail") || !Call.Object(0,Script.Root) || !TestRunner->TestEqual(TEXT("Runtime zero divisor argument"),Call.Context->SetArgDWord(1,0),int32(asSUCCESS)) || !Call.Run(asEXECUTION_EXCEPTION))return;
        ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Call.Context->GetExceptionString())).Contains(TEXT("zero"),ESearchCase::IgnoreCase)));
        ASSERT_THAT(IsTrue(Call.Unprepare()));{FScopedMovementUpdate Scope(Native.Root);SetNative(Native.Root,FVector(9,1,2));}CheckState(Native,Script);
        {FScopedMovementUpdate Scope(Native.Root);SetNative(Native.Root,FVector(13,4,5));}
        if(!Call.Prepare("After") || !Call.Object(0,Script.Root) || !Call.Run())return;ASSERT_THAT(AreEqual(47,Call.Result()));CheckState(Native,Script);
    }
    void CameraManagerAccessorTracksNativeNonNullIdentityAndReset()
    {
        TStrongObjectPtr<APlayerController> Controller(NewObject<APlayerController>(GetTransientPackage()));
        TStrongObjectPtr<APlayerCameraManager> First(NewObject<APlayerCameraManager>(GetTransientPackage()));TStrongObjectPtr<APlayerCameraManager> Second(NewObject<APlayerCameraManager>(GetTransientPackage()));
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        for(APlayerCameraManager* Expected:{static_cast<APlayerCameraManager*>(nullptr),First.Get(),Second.Get(),static_cast<APlayerCameraManager*>(nullptr)})
        {
            Controller->PlayerCameraManager=Expected;
            if(!Call.Prepare("CameraMatches") || !Call.Object(0,Controller.Get()) || !Call.Object(1,Expected) || !Call.Run())return;
            ASSERT_THAT(AreEqual(1,Call.Result()));ASSERT_THAT(IsTrue(Call.Unprepare()));
        }
    }
};

TEST_CASE("AngelscriptBind.Game.NativeSceneComponentContracts.ChildCountTypedLookupAndAppendOutputsMatchNativeDirectAndRecursiveQueries", "[Game][NativeSceneComponentContracts]")
{
	FBindFixture_RuntimeNativeSceneComponentContractTests_NativeSceneComponentContracts_0 FixtureInstance;
	FixtureInstance.ChildCountTypedLookupAndAppendOutputsMatchNativeDirectAndRecursiveQueries();
}
TEST_CASE("AngelscriptBind.Game.NativeSceneComponentContracts.InvalidChildOutputsAndClassContractsKeepArraysAndContextCanRetry", "[Game][NativeSceneComponentContracts]")
{
	FBindFixture_RuntimeNativeSceneComponentContractTests_NativeSceneComponentContracts_0 FixtureInstance;
	FixtureInstance.InvalidChildOutputsAndClassContractsKeepArraysAndContextCanRetry();
}
TEST_CASE("AngelscriptBind.Game.NativeSceneComponentContracts.NestedAndEarlyReturnMovementScopesMatchActualNativeScopeResults", "[Game][NativeSceneComponentContracts]")
{
	FBindFixture_RuntimeNativeSceneComponentContractTests_NativeSceneComponentContracts_0 FixtureInstance;
	FixtureInstance.NestedAndEarlyReturnMovementScopesMatchActualNativeScopeResults();
}
TEST_CASE("AngelscriptBind.Game.NativeSceneComponentContracts.LoopAndExceptionMovementScopeCleanupAllowsRetryOnSameContext", "[Game][NativeSceneComponentContracts]")
{
	FBindFixture_RuntimeNativeSceneComponentContractTests_NativeSceneComponentContracts_0 FixtureInstance;
	FixtureInstance.LoopAndExceptionMovementScopeCleanupAllowsRetryOnSameContext();
}
TEST_CASE("AngelscriptBind.Game.NativeSceneComponentContracts.CameraManagerAccessorTracksNativeNonNullIdentityAndReset", "[Game][NativeSceneComponentContracts]")
{
	FBindFixture_RuntimeNativeSceneComponentContractTests_NativeSceneComponentContracts_0 FixtureInstance;
	FixtureInstance.CameraManagerAccessorTracksNativeNonNullIdentityAndReset();
}

#endif
