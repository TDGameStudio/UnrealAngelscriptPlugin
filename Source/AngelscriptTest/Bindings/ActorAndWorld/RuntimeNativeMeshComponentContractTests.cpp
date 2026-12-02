#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"
#include "Animation/Skeleton.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/GarbageCollection.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(NativeMeshComponentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        asIScriptModule* Module=nullptr;
        explicit FProgram(FAutomationTestBase& Test):Fixture(Test)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            const bool Ready=Fixture.Compile(TEXT("ASNativeMeshContracts"),TEXT("ASNativeMeshContracts.as"),TEXT(R"AS(
                int SetHoming(UProjectileMovementComponent Component, USceneComponent Target)
                {
                    Component.SetHomingTargetComponent(Target);
                    return Component.GetHomingTargetComponent()==Target?1:0;
                }
                int HomingMatches(UProjectileMovementComponent Component, USceneComponent Target) { return Component.GetHomingTargetComponent()==Target?1:0; }
                int SetMesh(USkeletalMeshComponent Component, USkeletalMesh Mesh)
                {
                    Component.SetSkeletalMeshAsset(Mesh);
                    return Component.GetSkeletalMeshAsset()==Mesh?1:0;
                }
                const TArray<UAnimInstance>& Linked(USkeletalMeshComponent Component) { return Component.GetLinkedAnimInstances(); }
            )AS"),Observation);
            if(!Test.TestTrue(TEXT("Native mesh contracts compile through actual disk Runtime"),Ready))return;
            Module=Fixture.CompiledOwner->GetScriptEngine()->GetModule("ASNativeMeshContracts");Test.TestNotNull(TEXT("Native mesh contract module published"),Module);
        }
        FAngelscriptEngine* Owner(){return Module?FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine()):nullptr;}
        asIScriptFunction* Find(FAutomationTestBase& Test,const ANSICHAR* Name)
        {
            if(!Module)return nullptr;asIScriptFunction* Found=nullptr;
            for(asUINT Index=0;Index<Module->GetFunctionCount();++Index)
            {
                auto* Function=Module->GetFunctionByIndex(Index);
                if(!Function || Function->GetObjectType() || *Function->GetNamespace() || FCStringAnsi::Strcmp(Function->GetName(),Name)!=0)continue;
                if(!Test.TestNull(TEXT("Native mesh function has a unique global identity"),Found))return nullptr;Found=Function;
            }
            Test.TestNotNull(UTF8_TO_TCHAR(Name),Found);return Found;
        }
    };
    struct FCall
    {
        FAutomationTestBase& Test;FProgram& Program;asIScriptContext* Context=nullptr;
        FCall(FAutomationTestBase& InTest,FProgram& InProgram):Test(InTest),Program(InProgram)
        {if(Program.Module){FAngelscriptEngineScope Scope(*Program.Owner());Context=Program.Module->GetEngine()->CreateContext();Test.TestNotNull(TEXT("Actual native mesh VM context"),Context);}}
        ~FCall(){if(Context){FAngelscriptEngineScope Scope(*Program.Owner());Context->Release();}}
        bool Prepare(const ANSICHAR* Name)
        {if(!Context)return false;FAngelscriptEngineScope Scope(*Program.Owner());auto* Function=Program.Find(Test,Name);return Function && Test.TestEqual(TEXT("Prepare actual native mesh function"),Context->Prepare(Function),int32(asSUCCESS));}
        bool Object(asUINT Index,UObject* Value){return Test.TestEqual(TEXT("Bind actual native mesh object"),Context->SetArgObject(Index,Value),int32(asSUCCESS));}
        bool Run(){FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Execute actual native mesh call"),Context->Execute(),int32(asEXECUTION_FINISHED));}
        bool Unprepare(){FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Release original native mesh arguments/return state"),Context->Unprepare(),int32(asSUCCESS));}
        int32 Result()const{return int32(Context->GetReturnDWord());}
    };
public:
    TEST_METHOD(HomingTargetSwapAndClearMatchActualNativeWeakField)
    {
        TStrongObjectPtr<UProjectileMovementComponent> Component(NewObject<UProjectileMovementComponent>());
        TStrongObjectPtr<USceneComponent> First(NewObject<USceneComponent>()),Second(NewObject<USceneComponent>());
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        for(USceneComponent* Target:{static_cast<USceneComponent*>(nullptr),First.Get(),Second.Get(),static_cast<USceneComponent*>(nullptr)})
        {
            if(!Call.Prepare("SetHoming") || !Call.Object(0,Component.Get()) || !Call.Object(1,Target) || !Call.Run())return;
            ASSERT_THAT(AreEqual(1,Call.Result()));ASSERT_THAT(IsTrue(Component->HomingTargetComponent.Get()==Target));ASSERT_THAT(IsTrue(Call.Unprepare()));
        }
    }
    TEST_METHOD(HomingWeakTargetDoesNotRootObjectAcrossNativeGarbageCollection)
    {
        TStrongObjectPtr<UProjectileMovementComponent> Component(NewObject<UProjectileMovementComponent>());
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        USceneComponent* Target=NewObject<USceneComponent>();TWeakObjectPtr<USceneComponent> Weak(Target);
        if(!Call.Prepare("SetHoming") || !Call.Object(0,Component.Get()) || !Call.Object(1,Target) || !Call.Run())return;
        ASSERT_THAT(AreEqual(1,Call.Result()));ASSERT_THAT(IsTrue(Component->HomingTargetComponent.Get()==Target));ASSERT_THAT(IsTrue(Call.Unprepare()));Target=nullptr;
        CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
        ASSERT_THAT(IsFalse(Weak.IsValid()));ASSERT_THAT(IsNull(Component->HomingTargetComponent.Get()));
        if(!Call.Prepare("HomingMatches") || !Call.Object(0,Component.Get()) || !Call.Object(1,nullptr) || !Call.Run())return;
        ASSERT_THAT(AreEqual(1,Call.Result()));
    }
    TEST_METHOD(SkeletalAssetSwapAndResetMatchActualNativeSetterResults)
    {
        TStrongObjectPtr<USkeletalMeshComponent> Native(NewObject<USkeletalMeshComponent>()),Script(NewObject<USkeletalMeshComponent>());
        TStrongObjectPtr<USkeletalMesh> First(NewObject<USkeletalMesh>()),Second(NewObject<USkeletalMesh>());
        TStrongObjectPtr<USkeleton> Skeleton(NewObject<USkeleton>());First->SetSkeleton(Skeleton.Get());Second->SetSkeleton(Skeleton.Get());
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        for(USkeletalMesh* Mesh:{static_cast<USkeletalMesh*>(nullptr),First.Get(),Second.Get(),Second.Get(),static_cast<USkeletalMesh*>(nullptr)})
        {
            Native->SetSkeletalMeshAsset(Mesh);
            if(!Call.Prepare("SetMesh") || !Call.Object(0,Script.Get()) || !Call.Object(1,Mesh) || !Call.Run())return;
            ASSERT_THAT(AreEqual(1,Call.Result()));ASSERT_THAT(IsTrue(Script->GetSkeletalMeshAsset()==Native->GetSkeletalMeshAsset()));ASSERT_THAT(IsTrue(Script->GetSkeletalMeshAsset()==Mesh));ASSERT_THAT(IsTrue(Call.Unprepare()));
        }
    }
    TEST_METHOD(LinkedAnimationInstancesBorrowExactNativeConstArrayStorage)
    {
        TStrongObjectPtr<USkeletalMeshComponent> Component(NewObject<USkeletalMeshComponent>());
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        const auto* Function=static_cast<const asCScriptFunction*>(Program.Find(*TestRunner,"Linked"));ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        ASSERT_THAT(IsTrue(Function->returnType.IsReference()));ASSERT_THAT(IsTrue(Function->returnType.IsReadOnly()));
        if(!Call.Prepare("Linked") || !Call.Object(0,Component.Get()) || !Call.Run())return;
        const TArray<UAnimInstance*>& Native=static_cast<const USkeletalMeshComponent*>(Component.Get())->GetLinkedAnimInstances();
        const auto* Returned=static_cast<const TArray<UAnimInstance*>*>(Call.Context->GetReturnAddress());
        ASSERT_THAT(IsTrue(Returned==&Native));ASSERT_THAT(IsNotNull(Returned));if(!Returned)return;
        ASSERT_THAT(AreEqual(Native.Num(),Returned->Num()));for(int32 Index=0;Index<Native.Num();++Index)ASSERT_THAT(IsTrue(Native[Index]==(*Returned)[Index]));
        ASSERT_THAT(IsTrue(Call.Unprepare()));ASSERT_THAT(AreEqual(0,static_cast<const USkeletalMeshComponent*>(Component.Get())->GetLinkedAnimInstances().Num()));
    }
    TEST_METHOD(LinkedAnimationArrayMutationIsRejectedBeforePublication)
    {
        TStrongObjectPtr<USkeletalMeshComponent> Component(NewObject<USkeletalMeshComponent>());
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        if(!Call.Prepare("Linked") || !Call.Object(0,Component.Get()) || !Call.Run())return;
        ASSERT_THAT(IsTrue(Call.Context->GetReturnAddress()==&static_cast<const USkeletalMeshComponent*>(Component.Get())->GetLinkedAnimInstances()));ASSERT_THAT(IsTrue(Call.Unprepare()));
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Rejected(*TestRunner);AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        const bool Ready=Rejected.Compile(TEXT("ASNativeLinkedArrayMutation"),TEXT("ASNativeLinkedArrayMutation.as"),TEXT("void Mutate(USkeletalMeshComponent Component){Component.GetLinkedAnimInstances().Add(nullptr);}"),Observation);
        ASSERT_THAT(IsFalse(Ready));ASSERT_THAT(IsTrue(Rejected.CompiledOwner && !Rejected.CompiledOwner->IsReady()));
        if(Rejected.CompiledOwner){ASSERT_THAT(IsTrue(Rejected.CompiledOwner->GetDiagnostic().Contains(TEXT("Add"))));ASSERT_THAT(AreEqual(0,Rejected.CompiledOwner->GetPublishedModuleCount()));}
        ASSERT_THAT(AreEqual(0,static_cast<const USkeletalMeshComponent*>(Component.Get())->GetLinkedAnimInstances().Num()));
    }
};
#endif
