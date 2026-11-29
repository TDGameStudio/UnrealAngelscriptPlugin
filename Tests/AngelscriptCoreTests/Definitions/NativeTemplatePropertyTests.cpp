#include "TestHarness.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "frontend/AST/as_type_context.h"


namespace NativeTemplatePropertyTests
{
TEST_CASE("AngelscriptCore.Definitions.NativeTemplateProperties.RegisteredTemplateStorageAdmitsMembersBeforeFinalization", "[Definitions][NativeTemplateProperties]")
{
    auto Context=MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext,ESPMode::ThreadSafe>();
    asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
    auto Set=asCDefinitions::Create(Options);
    CHECK(Set->SetIdentityContext(Context) == asEDefinitionResult::Succeeded);
    auto& Registry=Context->GetIdentityRegistry();
    AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor OwnerDescriptor;
    OwnerDescriptor.StableScope=TEXT("native-template-property");OwnerDescriptor.Name=TEXT("Owner");OwnerDescriptor.Kind=AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
    AS_NAMESPACE_QUALIFIER asSStableKey OwnerKey;
    CHECK(Registry.InternNominalType(OwnerDescriptor,OwnerKey) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
    asCObjectType* Owner=nullptr;
    CHECK(Set->CreateObjectType(OwnerKey,"Owner","",asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS,Owner) == asEDefinitionResult::Succeeded);
    CHECK(Set->SetNativeLayout(*Owner,16,8) == asEDefinitionResult::Succeeded);
    AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor TemplateDescriptor;
    TemplateDescriptor.StableScope=TEXT("native-template-property");TemplateDescriptor.Name=TEXT("Cell");TemplateDescriptor.Kind=AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;TemplateDescriptor.GenericArity=1;
    AS_NAMESPACE_QUALIFIER asSStableKey TemplateKey,IntKey,InstanceKey;
    CHECK(Registry.InternNominalType(TemplateDescriptor,TemplateKey) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
    CHECK(Context->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32,IntKey) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
    AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Use;
    Use.Kind=AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;Use.Declaration=TemplateKey;Use.Arguments={IntKey};
    CHECK(Registry.InternTypeUse(Use,InstanceKey) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
    asCObjectType* Template=nullptr;asCObjectType* Instance=nullptr;
    CHECK(Set->CreateObjectType(TemplateKey,"Cell","",asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS|asOBJ_TEMPLATE,Template) == asEDefinitionResult::Succeeded);
    CHECK(Set->SetTypeDeclarationFacts(*Template,AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct,1) == asEDefinitionResult::Succeeded);
    CHECK(Set->SetFixedTemplateLayout(*Template,8,8) == asEDefinitionResult::Succeeded);
    const asCDataType Argument=Set->Primitive(ttInt);
    CHECK(Set->CreateHostTemplateInstance(*Template,InstanceKey,MakeArrayView(&Argument,1),Instance) == asEDefinitionResult::Succeeded);
    REQUIRE(Instance != nullptr);CHECK(Instance->size == -1);
    asUINT Size=0,Alignment=0;CHECK(Set->TryGetNativeLayout(*Instance,Size,Alignment));
    CHECK(Size == asUINT(8));CHECK(Alignment == asUINT(8));
    const asCDataType MemberType=asCDataType::CreateType(Instance,false);
    asSNativePropertyAddress Address;Address.Mode=asENativeAddressMode::Direct;Address.Offset=0;
    asCObjectProperty* Member=nullptr;
    CHECK(Set->DefineNativeProperty(*Owner,"Cell",MemberType,Address,Member) == asEDefinitionResult::Succeeded);
    REQUIRE(Member != nullptr);CHECK(Member->byteOffset == 0);
    asCObjectProperty* Rejected=nullptr;Address.Offset=16;
    CHECK(Set->DefineNativeProperty(*Owner,"Overflow",MemberType,Address,Rejected) == asEDefinitionResult::InvalidLayout);CHECK(Rejected == nullptr);
    Address.Offset=1;CHECK(Set->DefineNativeProperty(*Owner,"Unaligned",MemberType,Address,Rejected) == asEDefinitionResult::InvalidLayout);CHECK(Rejected == nullptr);
    Address.Offset=4;CHECK(Set->DefineNativeProperty(*Owner,"Overlap",Set->Primitive(ttInt),Address,Rejected) == asEDefinitionResult::InvalidLayout);CHECK(Rejected == nullptr);
    Address.Offset=8;asCObjectProperty* Tail=nullptr;
    CHECK(Set->DefineNativeProperty(*Owner,"Tail",Set->Primitive(ttInt),Address,Tail) == asEDefinitionResult::Succeeded);
    CHECK(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);CHECK(Set->Freeze() == asEDefinitionResult::Succeeded);
    CHECK(Owner->size == 16);CHECK(Instance->size == 8);CHECK(Tail->byteOffset == 8);
    Address.Offset=12;CHECK(Set->DefineNativeProperty(*Owner,"Late",Set->Primitive(ttInt),Address,Rejected) == asEDefinitionResult::InvalidState);
}

}
