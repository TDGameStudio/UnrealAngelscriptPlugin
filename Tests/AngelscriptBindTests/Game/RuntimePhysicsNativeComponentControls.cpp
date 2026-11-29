#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "Misc/Crc.h"

#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsNativeComponentControlPrivate
{
struct FBindFixture_RuntimePhysicsNativeComponentControls_NativePhysicsComponentContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativePhysicsComponentContracts = FBindFixture_RuntimePhysicsNativeComponentControls_NativePhysicsComponentContracts_0;

    void NativeStorageEnumWidthAndWeakMaterialMatchUE()
    {
        ScriptClassCoverageUtils::FCurrentScriptClassRuntime Fixture(*TestRunner);
        auto* Engine=Fixture.Start();ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;
        FAngelscriptEngineScope Scope(*Engine);
        auto* SDK=Engine->GetScriptEngine();
        const auto CheckFloat=[&](const ANSICHAR* TypeName,UClass* Class,const ANSICHAR* Name)
        {
            auto* Type=SDK->GetTypeInfoByName(TypeName);
            auto* Native=FindFProperty<FFloatProperty>(Class,FName(UTF8_TO_TCHAR(Name)));
            if(!TestRunner->TestNotNull(TEXT("Published native type"),Type)||!TestRunner->TestNotNull(TEXT("Native float property"),Native))return;
            int32 Matches=0;
            for(asUINT Index=0;Index<Type->GetPropertyCount();++Index)
            {
                const char* Field=nullptr;int Id=0,Offset=INDEX_NONE;
                Type->GetProperty(Index,&Field,&Id,nullptr,nullptr,&Offset);
                if(!Field||FCStringAnsi::Strcmp(Field,Name))continue;
                ++Matches;TestRunner->TestEqual(TEXT("Native property uses float32"),Id,int(asTYPEID_FLOAT));
                TestRunner->TestEqual(TEXT("Native property offset matches UE"),Offset,Native->GetOffset_ForInternal());
            }
            TestRunner->TestEqual(TEXT("Unique native property"),Matches,1);
        };
        for(const auto* Name:{"MaxAcceleration","BrakingDecelerationWalking","GroundFriction","AirControl"})
            CheckFloat("UCharacterMovementComponent",UCharacterMovementComponent::StaticClass(),Name);
        UClass* MaterialClass=StaticLoadClass(UObject::StaticClass(),nullptr,TEXT("/Script/PhysicsCore.PhysicalMaterial"));
        ASSERT_THAT(IsNotNull(MaterialClass));if(!MaterialClass)return;
        for(const auto* Name:{"Friction","Restitution","Density"})
            CheckFloat("UPhysicalMaterial",MaterialClass,Name);
        auto* MovementType=static_cast<asCObjectType*>(SDK->GetTypeInfoByName("UCharacterMovementComponent"));
        ASSERT_THAT(IsNotNull(MovementType));if(!MovementType)return;
        asCObjectProperty* Mode=nullptr;
        for(asUINT Index=0;Index<MovementType->properties.GetLength();++Index)
            if(auto* Property=MovementType->properties[Index];Property->name=="MovementMode")Mode=Property;
        ASSERT_THAT(IsNotNull(Mode));if(!Mode)return;
        ASSERT_THAT(AreEqual(asBYTE(1),Mode->nativeStorageByteSize));
        ASSERT_THAT(IsTrue(Mode->type.IsReadOnly()));
        const FString Source=TEXT(R"AS(
UCLASS()
class UPhysicsNativeStorageProbe : UObject
{
    UFUNCTION()
    int Run(UCharacterMovementComponent Movement,UPhysicalMaterial Material)
    {
        Movement.MaxAcceleration=3072.0f;
        Movement.BrakingDecelerationWalking=1536.0f;
        Movement.GroundFriction=6.0f;
        Movement.AirControl=0.5f;
        Movement.Velocity=FVector(120.0f,-30.0f,45.0f);
        Movement.SetMovementMode(EMovementMode::MOVE_Custom,173);
        FHitResult Hit;
        Hit.SetPhysMaterial(Material);
        bool Matched=Hit.GetPhysMaterial()==Material;
        Hit.SetPhysMaterial(nullptr);
        return Matched&&Hit.GetPhysMaterial()==nullptr
            &&Movement.MovementMode==EMovementMode::MOVE_Custom
            &&Material.Friction>0.59f&&Material.Restitution>0.39f&&Material.Density>1.19f ?42:0;
    }
}
)AS");
        UClass* Class=ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils::CompileScriptModule(
            *TestRunner,Fixture,TEXT("PhysicsNativeStorageProbe"),TEXT("PhysicsNativeStorageProbe.as"),Source,TEXT("UPhysicsNativeStorageProbe"));
        ASSERT_THAT(IsNotNull(Class));if(!Class)return;
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
        ACharacter* Character=Spawner.GetWorld().SpawnActor<ACharacter>();
        ASSERT_THAT(IsNotNull(Character));if(!Character)return;
        auto* Movement=Character->GetCharacterMovement();ASSERT_THAT(IsNotNull(Movement));if(!Movement)return;
        TStrongObjectPtr<UObject> Material(NewObject<UObject>(GetTransientPackage(),MaterialClass));
        ASSERT_THAT(IsNotNull(Material.Get()));if(!Material)return;
        const TPair<const TCHAR*,float> Values[]={{TEXT("Friction"),0.6f},{TEXT("Restitution"),0.4f},{TEXT("Density"),1.2f}};
        for(const auto& Value:Values)
        {
            auto* Property=FindFProperty<FFloatProperty>(MaterialClass,Value.Key);
            ASSERT_THAT(IsNotNull(Property));if(!Property)return;
            Property->SetPropertyValue_InContainer(Material.Get(),Value.Value);
        }
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        UFunction* Function=Object->FindFunction(TEXT("Run"));ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        FStructOnScope Parameters(Function);
        const TPair<const TCHAR*,UObject*> Inputs[]={{TEXT("Movement"),Movement},{TEXT("Material"),Material.Get()}};
        for(const auto& Input:Inputs)
        {
            auto* Property=FindFProperty<FObjectPropertyBase>(Function,Input.Key);
            ASSERT_THAT(IsNotNull(Property));if(!Property)return;
            ASSERT_THAT(IsTrue(Input.Value->IsA(Property->PropertyClass)));
            Property->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),Input.Value);
        }
        Object->ProcessEvent(Function,Parameters.GetStructMemory());
        auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());ASSERT_THAT(IsNotNull(Return));if(!Return)return;
        ASSERT_THAT(AreEqual(42,Return->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
        ASSERT_THAT(IsNear(3072.0f,Movement->MaxAcceleration,0.0001f));
        ASSERT_THAT(IsNear(1536.0f,Movement->BrakingDecelerationWalking,0.0001f));
        ASSERT_THAT(IsNear(6.0f,Movement->GroundFriction,0.0001f));
        ASSERT_THAT(IsNear(0.5f,Movement->AirControl,0.000001f));
        ASSERT_THAT(IsTrue(Movement->Velocity.Equals(FVector(120.0,-30.0,45.0),0.000001)));
        ASSERT_THAT(AreEqual(int(MOVE_Custom),int(Movement->MovementMode)));
        ASSERT_THAT(AreEqual(uint8(173),Movement->CustomMovementMode));
        TestRunner->AddInfo(TEXT("NativePhysicsStorage: float32Offsets=1;enumByteWidth=1;customMode173=1;ProcessEvent42=1;nativeVelocity=1;weakMaterialSetClear=1"));
    }
    void PhysicalMaterialBlueprintReadOnlyScalarsRejectScriptAssignment()
    {
        ScriptClassCoverageUtils::FCurrentScriptClassRuntime Fixture(*TestRunner);
        auto* Engine=Fixture.Start();ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;
        FAngelscriptEngineScope Scope(*Engine);
        auto* SDK=Engine->GetScriptEngine();
        auto* Type=static_cast<asCObjectType*>(SDK->GetTypeInfoByName("UPhysicalMaterial"));
        ASSERT_THAT(IsNotNull(Type));if(!Type)return;
        const auto Previous=SDK->GetEngineProperty(asEP_AUTOMATIC_IMPORTS);SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,0);
        TGuardValue<bool> Imports(Engine->bUseAutomaticImportMethod,false);
        ON_SCOPE_EXIT{SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,Previous);};
        for(const auto* Name:{"Friction","Restitution","Density"})
        {
            asCObjectProperty* Field=nullptr;
            for(asUINT Index=0;Index<Type->properties.GetLength();++Index)
                if(auto* Property=Type->properties[Index];Property->name==Name)Field=Property;
            ASSERT_THAT(IsNotNull(Field));if(!Field)return;
            ASSERT_THAT(IsTrue(Field->type.IsReadOnly(),UTF8_TO_TCHAR(Name)));
            Engine->ResetDiagnostics();
            auto Input=MakeShared<FAngelscriptModuleDesc>();
            Input->ModuleName=TEXT("MaterialReadOnly_")+FString(UTF8_TO_TCHAR(Name));
            auto& Section=Input->Code.AddDefaulted_GetRef();
            Section.RelativeFilename=Input->ModuleName+TEXT(".as");
            Section.AbsoluteFilename=FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration")/Section.RelativeFilename;
            Section.Code=FString::Printf(TEXT("void Mutate(UPhysicalMaterial Material){Material.%s=2.0f;}"),UTF8_TO_TCHAR(Name));
            Section.CodeHash=FCrc::StrCrc32(*Section.Code);Input->CodeHash=Section.CodeHash;
            TArray<TSharedRef<FAngelscriptModuleDesc>> Outputs;
            ECompileResult Result;
            {
                const auto Verbosity=Angelscript.GetVerbosity();UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
                ON_SCOPE_EXIT{Angelscript.SetVerbosity(Verbosity);};
                Result=Engine->CompileModules(ECompileType::SoftReloadOnly,{Input},Outputs);
            }
            ASSERT_THAT(AreEqual(ECompileResult::Error,Result));
            for(const auto& Output:Outputs)ASSERT_THAT(IsNull(Output->ScriptModule));
            bool HasConstDiagnostic=false;
            for(const auto& Pair:Engine->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)
                HasConstDiagnostic|=D.bIsError&&D.Message.Contains(TEXT("modifiable"));
            ASSERT_THAT(IsTrue(HasConstDiagnostic));
            ASSERT_THAT(IsFalse(Engine->GetModuleByModuleName(Input->ModuleName).IsValid()));
        }
        TestRunner->AddInfo(TEXT("PhysicalMaterialReadonly: Friction=1;Restitution=1;Density=1;writesRejected=3;failedModulesPublished=0"));
    }
};

TEST_CASE("AngelscriptBind.Game.NativePhysicsComponentContracts.NativeStorageEnumWidthAndWeakMaterialMatchUE", "[Game][NativePhysicsComponentContracts]")
{
	FBindFixture_RuntimePhysicsNativeComponentControls_NativePhysicsComponentContracts_0 FixtureInstance;
	FixtureInstance.NativeStorageEnumWidthAndWeakMaterialMatchUE();
}
TEST_CASE("AngelscriptBind.Game.NativePhysicsComponentContracts.PhysicalMaterialBlueprintReadOnlyScalarsRejectScriptAssignment", "[Game][NativePhysicsComponentContracts]")
{
	FBindFixture_RuntimePhysicsNativeComponentControls_NativePhysicsComponentContracts_0 FixtureInstance;
	FixtureInstance.PhysicalMaterialBlueprintReadOnlyScalarsRejectScriptAssignment();
}

}
#endif
