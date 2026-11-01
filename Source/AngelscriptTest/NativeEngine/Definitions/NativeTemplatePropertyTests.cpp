#include "CQTest.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "frontend/AST/as_type_context.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace NativeTemplatePropertyTests
{
TEST_CLASS_WITH_FLAGS(NativeTemplateProperties,"Angelscript.UnitTest.NativeEngine.Definitions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(RegisteredTemplateStorageAdmitsMembersBeforeFinalization)
    {
        auto Context=MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext,ESPMode::ThreadSafe>();
        asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
        auto Set=asCDefinitions::Create(Options);
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->SetIdentityContext(Context)));
        auto& Registry=Context->GetIdentityRegistry();
        AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor OwnerDescriptor;
        OwnerDescriptor.StableScope=TEXT("native-template-property");OwnerDescriptor.Name=TEXT("Owner");OwnerDescriptor.Kind=AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
        AS_NAMESPACE_QUALIFIER asSStableKey OwnerKey;
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded,Registry.InternNominalType(OwnerDescriptor,OwnerKey)));
        asCObjectType* Owner=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->CreateObjectType(OwnerKey,"Owner","",asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS,Owner)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->SetNativeLayout(*Owner,16,8)));
        AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor TemplateDescriptor;
        TemplateDescriptor.StableScope=TEXT("native-template-property");TemplateDescriptor.Name=TEXT("Cell");TemplateDescriptor.Kind=AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;TemplateDescriptor.GenericArity=1;
        AS_NAMESPACE_QUALIFIER asSStableKey TemplateKey,IntKey,InstanceKey;
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded,Registry.InternNominalType(TemplateDescriptor,TemplateKey)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded,Context->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32,IntKey)));
        AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Use;
        Use.Kind=AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;Use.Declaration=TemplateKey;Use.Arguments={IntKey};
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded,Registry.InternTypeUse(Use,InstanceKey)));
        asCObjectType* Template=nullptr;asCObjectType* Instance=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->CreateObjectType(TemplateKey,"Cell","",asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS|asOBJ_TEMPLATE,Template)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->SetTypeDeclarationFacts(*Template,AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct,1)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->SetFixedTemplateLayout(*Template,8,8)));
        const asCDataType Argument=Set->Primitive(ttInt);
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->CreateHostTemplateInstance(*Template,InstanceKey,MakeArrayView(&Argument,1),Instance)));
        ASSERT_THAT(IsNotNull(Instance));ASSERT_THAT(AreEqual(-1,Instance->size));
        asUINT Size=0,Alignment=0;ASSERT_THAT(IsTrue(Set->TryGetNativeLayout(*Instance,Size,Alignment)));
        ASSERT_THAT(AreEqual(asUINT(8),Size));ASSERT_THAT(AreEqual(asUINT(8),Alignment));
        const asCDataType MemberType=asCDataType::CreateType(Instance,false);
        asSNativePropertyAddress Address;Address.Mode=asENativeAddressMode::Direct;Address.Offset=0;
        asCObjectProperty* Member=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->DefineNativeProperty(*Owner,"Cell",MemberType,Address,Member)));
        ASSERT_THAT(IsNotNull(Member));ASSERT_THAT(AreEqual(0,Member->byteOffset));
        asCObjectProperty* Rejected=nullptr;Address.Offset=16;
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,Set->DefineNativeProperty(*Owner,"Overflow",MemberType,Address,Rejected)));ASSERT_THAT(IsNull(Rejected));
        Address.Offset=1;ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,Set->DefineNativeProperty(*Owner,"Unaligned",MemberType,Address,Rejected)));ASSERT_THAT(IsNull(Rejected));
        Address.Offset=4;ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,Set->DefineNativeProperty(*Owner,"Overlap",Set->Primitive(ttInt),Address,Rejected)));ASSERT_THAT(IsNull(Rejected));
        Address.Offset=8;asCObjectProperty* Tail=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->DefineNativeProperty(*Owner,"Tail",Set->Primitive(ttInt),Address,Tail)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->FinalizeLayouts()));ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Set->Freeze()));
        ASSERT_THAT(AreEqual(16,Owner->size));ASSERT_THAT(AreEqual(8,Instance->size));ASSERT_THAT(AreEqual(8,Tail->byteOffset));
        Address.Offset=12;ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidState,Set->DefineNativeProperty(*Owner,"Late",Set->Primitive(ttInt),Address,Rejected)));
    }
};
}
#endif
