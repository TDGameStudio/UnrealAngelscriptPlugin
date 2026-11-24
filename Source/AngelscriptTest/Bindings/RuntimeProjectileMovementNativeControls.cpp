#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ProjectileMovementNativeControlsPrivate
{
TEST_CLASS_WITH_FLAGS(NativeProjectileMovementContracts, "Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(PropertyStorageMatchesUEAndScriptWritesReachNativeObject)
    {
        ScriptClassCoverageUtils::FCurrentScriptClassRuntime Fixture(*TestRunner);
        auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;
        FAngelscriptEngineScope Scope(*Engine);
        auto* Type=Engine->GetScriptEngine()->GetTypeInfoByName("UProjectileMovementComponent");
        ASSERT_THAT(IsNotNull(Type));if(!Type)return;
        const ANSICHAR* Names[]={"InitialSpeed","MaxSpeed","Bounciness","ProjectileGravityScale"};
        for(const auto* Name:Names)
        {
            const auto* Native=FindFProperty<FFloatProperty>(UProjectileMovementComponent::StaticClass(),FName(UTF8_TO_TCHAR(Name)));
            ASSERT_THAT(IsNotNull(Native));if(!Native)return;
            bool Found=false;
            for(asUINT Index=0;Index<Type->GetPropertyCount();++Index)
            {
                const char* PropertyName=nullptr;int TypeId=0,Offset=INDEX_NONE;
                ASSERT_THAT(AreEqual(asSUCCESS,Type->GetProperty(Index,&PropertyName,&TypeId,nullptr,nullptr,&Offset)));
                if(!PropertyName||FCStringAnsi::Strcmp(PropertyName,Name))continue;
                ASSERT_THAT(IsFalse(Found));Found=true;
                ASSERT_THAT(AreEqual(int(asTYPEID_FLOAT),TypeId));
                ASSERT_THAT(AreEqual(int(sizeof(float)),Native->GetElementSize()));
                ASSERT_THAT(AreEqual(Native->GetOffset_ForInternal(),Offset));
            }
            ASSERT_THAT(IsTrue(Found,UTF8_TO_TCHAR(Name)));
        }
        const FString Source=TEXT(R"AS(
UCLASS()
class UProjectileMovementStorageProbe : UObject
{
    UFUNCTION()
    int Write(UProjectileMovementComponent Component)
    {
        Component.InitialSpeed=1200.0f;
        Component.MaxSpeed=2400.0f;
        Component.Bounciness=0.65f;
        Component.ProjectileGravityScale=0.25f;
        return 42;
    }
}
)AS");
        UClass* Class=ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils::CompileScriptModule(
            *TestRunner,Fixture,TEXT("ProjectileMovementStorageProbe"),TEXT("ProjectileMovementStorageProbe.as"),
            Source,TEXT("UProjectileMovementStorageProbe"));
        ASSERT_THAT(IsNotNull(Class));if(!Class)return;
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(),Class));
        TStrongObjectPtr<UProjectileMovementComponent> Component(NewObject<UProjectileMovementComponent>());
        ASSERT_THAT(IsNotNull(Probe.Get()));ASSERT_THAT(IsNotNull(Component.Get()));
        if(!Probe||!Component)return;
        auto* Function=Probe->FindFunction(TEXT("Write"));
        ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        auto* Input=FindFProperty<FObjectPropertyBase>(Function,TEXT("Component"));
        auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Input));ASSERT_THAT(IsNotNull(Return));if(!Input||!Return)return;
        ASSERT_THAT(IsTrue(Input->HasAnyPropertyFlags(CPF_Parm)));
        ASSERT_THAT(IsTrue(Input->PropertyClass==UProjectileMovementComponent::StaticClass()));
        FStructOnScope Parameters(Function);
        Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),Component.Get());
        Probe->ProcessEvent(Function,Parameters.GetStructMemory());
        ASSERT_THAT(AreEqual(42,Return->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
        ASSERT_THAT(IsNear(1200.0f,Component->InitialSpeed,0.0001f));
        ASSERT_THAT(IsNear(2400.0f,Component->MaxSpeed,0.0001f));
        ASSERT_THAT(IsNear(0.65f,Component->Bounciness,0.000001f));
        ASSERT_THAT(IsNear(0.25f,Component->ProjectileGravityScale,0.000001f));
        TestRunner->AddInfo(TEXT("ProjectileMovementNativeStorage: exactFloat32=1;UEOffsets=1;ProcessEvent42=1;nativeValuesMatch=1"));
    }
};
}
#endif
