#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "GameFramework/Actor.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeNativeDirectMemberContractTests_NativeDirectMemberContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeDirectMemberContracts = FBindFixture_RuntimeNativeDirectMemberContractTests_NativeDirectMemberContracts_0;

    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;asIScriptModule* Module=nullptr;
        explicit FProgram(FAutomationTestBase& Test):Fixture(Test)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(TEXT("ASNativeDirectMembers"),TEXT("ASNativeDirectMembers.as"),TEXT(R"AS(
                bool SetupMatches(FBodyInstance& Body,UBodySetup Expected){return Body.GetBodySetup()==Expected;}
                void CCD(FBodyInstance& Body,bool Enabled){Body.SetUseCCD(Enabled);}
                bool Weld(FBodyInstance& Body,FBodyInstance& Other,const FTransform& Transform){return Body.Weld(Other,Transform);}
                void Unweld(FBodyInstance& Body,FBodyInstance& Other){Body.UnWeld(Other);}
                void Stop(UFXSystemComponent Component){Component.DeactivateImmediate();}
                bool Dirty(UPackage Package){return Package.IsDirty();}
                void Bounds(USkeletalMeshComponent Component){Component.InvalidateCachedBounds();}
                void LOD(USkeletalMeshComponent Component){Component.UpdateLODStatus();}
            )AS"),Observation))return;
            Module=Fixture.CompiledOwner->GetScriptEngine()->GetModule("ASNativeDirectMembers");Test.TestNotNull(TEXT("Actual native direct-member module"),Module);
        }
        FAngelscriptEngine* Owner(){return Module?FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine()):nullptr;}
        asIScriptFunction* Find(const ANSICHAR* Name)
        {
            if(!Module)return nullptr;
            for(asUINT Index=0;Index<Module->GetFunctionCount();++Index){auto* F=Module->GetFunctionByIndex(Index);if(F && !F->GetObjectType() && !*F->GetNamespace() && FCStringAnsi::Strcmp(F->GetName(),Name)==0)return F;}
            return nullptr;
        }
    };
    struct FCall
    {
        FAutomationTestBase& Test;FProgram& Program;asIScriptContext* Context=nullptr;
        FCall(FAutomationTestBase& InTest,FProgram& InProgram):Test(InTest),Program(InProgram)
        {if(Program.Module){FAngelscriptEngineScope Scope(*Program.Owner());Context=Program.Module->GetEngine()->CreateContext();Test.TestNotNull(TEXT("Actual direct-member VM context"),Context);}}
        ~FCall(){if(Context){FAngelscriptEngineScope Scope(*Program.Owner());Context->Release();}}
        bool Prepare(const ANSICHAR* Name)
        {if(!Context)return false;auto* F=Program.Find(Name);if(!Test.TestNotNull(TEXT("Actual direct-member function"),F))return false;FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Prepare direct-member call"),Context->Prepare(F),int32(asSUCCESS));}
        bool Object(asUINT Index,UObject* Value){return Test.TestEqual(TEXT("Native object argument"),Context->SetArgObject(Index,Value),int32(asSUCCESS));}
        bool Ref(asUINT Index,void* Value){return Test.TestEqual(TEXT("Native reference argument"),Context->SetArgAddress(Index,Value),int32(asSUCCESS));}
        bool Run(){FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Execute actual direct-member call"),Context->Execute(),int32(asEXECUTION_FINISHED));}
        bool Finish(){FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Unprepare direct-member arguments"),Context->Unprepare(),int32(asSUCCESS));}
        bool Bool()const{return Context->GetReturnByte()!=0;}
    };
public:
    void BodySetupCcdAndUninitializedWeldMatchNativeMembers()
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        FBodyInstance Native,Script,NativeOther,ScriptOther;TStrongObjectPtr<UBodySetup> Setup(NewObject<UBodySetup>());
        for(UBodySetup* Value:{static_cast<UBodySetup*>(nullptr),Setup.Get(),static_cast<UBodySetup*>(nullptr)})
        {
            Native.BodySetup=Value;Script.BodySetup=Value;
            if(!Call.Prepare("SetupMatches") || !Call.Ref(0,&Script) || !Call.Object(1,Value) || !Call.Run())return;
            ASSERT_THAT(IsTrue(Native.GetBodySetup()==Value));ASSERT_THAT(IsTrue(Call.Bool()));ASSERT_THAT(IsTrue(Call.Finish()));
        }
        for(bool Enabled:{true,true,false,true,false})
        {
            Native.SetUseCCD(Enabled);
            if(!Call.Prepare("CCD") || !Call.Ref(0,&Script))return;
            ASSERT_THAT(AreEqual(int32(asSUCCESS),Call.Context->SetArgByte(1,Enabled?1:0)));if(!Call.Run())return;
            ASSERT_THAT(AreEqual(bool(Native.bUseCCD),bool(Script.bUseCCD)));ASSERT_THAT(AreEqual(Enabled,bool(Script.bUseCCD)));ASSERT_THAT(IsTrue(Call.Finish()));
        }
        FTransform Transform(FRotator(12,23,34),FVector(15,25,35),FVector(2,3,4));
        const bool Expected=Native.Weld(&NativeOther,Transform);ASSERT_THAT(IsFalse(Expected));
        if(!Call.Prepare("Weld") || !Call.Ref(0,&Script) || !Call.Ref(1,&ScriptOther) || !Call.Ref(2,&Transform) || !Call.Run())return;
        ASSERT_THAT(AreEqual(Expected,Call.Bool()));ASSERT_THAT(IsTrue(ScriptOther.WeldParent==NativeOther.WeldParent));ASSERT_THAT(IsTrue(Call.Finish()));
        Native.UnWeld(&NativeOther);
        if(!Call.Prepare("Unweld") || !Call.Ref(0,&Script) || !Call.Ref(1,&ScriptOther) || !Call.Run())return;
        ASSERT_THAT(IsTrue(ScriptOther.WeldParent==NativeOther.WeldParent));ASSERT_THAT(IsTrue(Call.Finish()));
    }
    void PackageDirtyTransitionsReadActualNativePackageState()
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        const FString Name=TEXT("/Temp/AngelscriptDirectMember_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
        TStrongObjectPtr<UPackage> Package(CreatePackage(*Name));ASSERT_THAT(IsNotNull(Package.Get()));if(!Package)return;
        for(bool Dirty:{false,true,true,false})
        {
            Package->SetDirtyFlag(Dirty);
            if(!Call.Prepare("Dirty") || !Call.Object(0,Package.Get()) || !Call.Run())return;
            ASSERT_THAT(AreEqual(Package->IsDirty(),Call.Bool()));ASSERT_THAT(AreEqual(Dirty,Call.Bool()));ASSERT_THAT(IsTrue(Call.Finish()));
        }
    }
    void FxImmediateDeactivationMatchesNativeActiveAndTickState()
    {
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();AActor& Owner=Spawner.SpawnActor<AActor>();
        TStrongObjectPtr<UParticleSystemComponent> Native(NewObject<UParticleSystemComponent>(&Owner)),Script(NewObject<UParticleSystemComponent>(&Owner));
        Native->bAutoDestroy=false;Script->bAutoDestroy=false;
        ASSERT_THAT(IsTrue(Native->GetWorld()==Owner.GetWorld()));ASSERT_THAT(IsTrue(Script->GetWorld()==Owner.GetWorld()));
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        for(int32 Index=0;Index<2;++Index)
        {
            Native->SetActiveFlag(true);Script->SetActiveFlag(true);Native->SetComponentTickEnabled(true);Script->SetComponentTickEnabled(true);
            ASSERT_THAT(IsTrue(Script->IsActive()));Native->DeactivateImmediate();
            if(!Call.Prepare("Stop") || !Call.Object(0,Script.Get()) || !Call.Run())return;
            ASSERT_THAT(IsFalse(Script->IsActive()));ASSERT_THAT(AreEqual(Native->IsActive(),Script->IsActive()));
            ASSERT_THAT(AreEqual(Native->IsComponentTickEnabled(),Script->IsComponentTickEnabled()));ASSERT_THAT(IsFalse(Script->IsComponentTickEnabled()));ASSERT_THAT(IsTrue(Call.Finish()));
        }
    }
    void InheritedSkeletalBoundsInvalidateChildFlagsAndLodMatchesNative()
    {
        TStrongObjectPtr<USkeletalMeshComponent> Native(NewObject<USkeletalMeshComponent>()),Script(NewObject<USkeletalMeshComponent>()),NativeChild(NewObject<USkeletalMeshComponent>()),ScriptChild(NewObject<USkeletalMeshComponent>());
        ASSERT_THAT(IsTrue(NativeChild->AttachToComponent(Native.Get(),FAttachmentTransformRules::KeepRelativeTransform)));
        ASSERT_THAT(IsTrue(ScriptChild->AttachToComponent(Script.Get(),FAttachmentTransformRules::KeepRelativeTransform)));
        ASSERT_THAT(IsTrue(Native->GetAttachChildren().Contains(NativeChild.Get())));
        ASSERT_THAT(IsTrue(Script->GetAttachChildren().Contains(ScriptChild.Get())));
        const FBoolProperty* Flags[]={FindFProperty<FBoolProperty>(USkinnedMeshComponent::StaticClass(),TEXT("bCachedLocalBoundsUpToDate")),FindFProperty<FBoolProperty>(USkinnedMeshComponent::StaticClass(),TEXT("bCachedWorldSpaceBoundsUpToDate"))};
        for(const auto* Flag:Flags){ASSERT_THAT(IsNotNull(Flag));if(!Flag)return;for(auto* Component:{Native.Get(),Script.Get(),NativeChild.Get(),ScriptChild.Get()})Flag->SetPropertyValue_InContainer(Component,true);}
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        Native->InvalidateCachedBounds();
        if(!Call.Prepare("Bounds") || !Call.Object(0,Script.Get()) || !Call.Run())return;
        for(const auto* Flag:Flags){ASSERT_THAT(IsFalse(Flag->GetPropertyValue_InContainer(Script.Get())));ASSERT_THAT(IsFalse(Flag->GetPropertyValue_InContainer(ScriptChild.Get())));ASSERT_THAT(AreEqual(Flag->GetPropertyValue_InContainer(Native.Get()),Flag->GetPropertyValue_InContainer(Script.Get())));ASSERT_THAT(AreEqual(Flag->GetPropertyValue_InContainer(NativeChild.Get()),Flag->GetPropertyValue_InContainer(ScriptChild.Get())));}
        ASSERT_THAT(IsTrue(Call.Finish()));Native->SetPredictedLODLevel(2);Script->SetPredictedLODLevel(2);Native->UpdateLODStatus();
        if(!Call.Prepare("LOD") || !Call.Object(0,Script.Get()) || !Call.Run())return;
        ASSERT_THAT(AreEqual(Native->GetPredictedLODLevel(),Script->GetPredictedLODLevel()));ASSERT_THAT(IsTrue(Call.Finish()));
    }
};

TEST_CASE("AngelscriptBind.Game.NativeDirectMemberContracts.BodySetupCcdAndUninitializedWeldMatchNativeMembers", "[Game][NativeDirectMemberContracts]")
{
	FBindFixture_RuntimeNativeDirectMemberContractTests_NativeDirectMemberContracts_0 FixtureInstance;
	FixtureInstance.BodySetupCcdAndUninitializedWeldMatchNativeMembers();
}
TEST_CASE("AngelscriptBind.Game.NativeDirectMemberContracts.PackageDirtyTransitionsReadActualNativePackageState", "[Game][NativeDirectMemberContracts]")
{
	FBindFixture_RuntimeNativeDirectMemberContractTests_NativeDirectMemberContracts_0 FixtureInstance;
	FixtureInstance.PackageDirtyTransitionsReadActualNativePackageState();
}
TEST_CASE("AngelscriptBind.Game.NativeDirectMemberContracts.FxImmediateDeactivationMatchesNativeActiveAndTickState", "[Game][NativeDirectMemberContracts]")
{
	FBindFixture_RuntimeNativeDirectMemberContractTests_NativeDirectMemberContracts_0 FixtureInstance;
	FixtureInstance.FxImmediateDeactivationMatchesNativeActiveAndTickState();
}
TEST_CASE("AngelscriptBind.Game.NativeDirectMemberContracts.InheritedSkeletalBoundsInvalidateChildFlagsAndLodMatchesNative", "[Game][NativeDirectMemberContracts]")
{
	FBindFixture_RuntimeNativeDirectMemberContractTests_NativeDirectMemberContracts_0 FixtureInstance;
	FixtureInstance.InheritedSkeletalBoundsInvalidateChildFlagsAndLodMatchesNative();
}

#endif
