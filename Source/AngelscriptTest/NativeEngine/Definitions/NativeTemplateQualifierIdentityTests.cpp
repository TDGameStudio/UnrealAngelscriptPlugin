#include "CQTest.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "frontend/AST/as_type_context.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace NativeTemplateQualifierTests
{
struct FFixture
{
    TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext,ESPMode::ThreadSafe> Context=MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext,ESPMode::ThreadSafe>();
    TUniquePtr<asCDefinitions> Set;
    asCObjectType* Template=nullptr;
    asCObjectType* Object=nullptr;
    static bool Factory(asCDefinitions&,asCObjectType&){return true;}
    bool Initialize()
    {
        asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;Set=asCDefinitions::Create(Options);
        if(!Set || Set->SetIdentityContext(Context)!=asEDefinitionResult::Succeeded)return false;
        auto& Registry=Context->GetIdentityRegistry();AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Item;Item.StableScope=TEXT("native-template-qualifiers");Item.Name=TEXT("NativeItem");Item.Kind=AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;AS_NAMESPACE_QUALIFIER asSStableKey ItemKey;
        if(Registry.InternNominalType(Item,ItemKey)!=AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded || Set->CreateObjectType(ItemKey,"NativeItem","",asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE,Object)!=asEDefinitionResult::Succeeded)return false;
        if(Set->SetNativeLayout(*Object,sizeof(void*),alignof(void*))!=asEDefinitionResult::Succeeded)return false;
        AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Box;Box.StableScope=Item.StableScope;Box.Name=TEXT("Box");Box.Kind=AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;Box.GenericArity=1;AS_NAMESPACE_QUALIFIER asSStableKey BoxKey;
        return Registry.InternNominalType(Box,BoxKey)==AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
            && Set->CreateObjectType(BoxKey,"Box","",asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS|asOBJ_TEMPLATE,Template)==asEDefinitionResult::Succeeded
            && Set->SetTypeDeclarationFacts(*Template,AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct,1)==asEDefinitionResult::Succeeded
            && Set->SetFixedTemplateLayout(*Template,8,8)==asEDefinitionResult::Succeeded
            && Set->SetNativeTemplateFactory(*Template,&Factory)==asEDefinitionResult::Succeeded;
    }
    AS_NAMESPACE_QUALIFIER asSStableKey Key(const asCDataType& Argument)
    {
        auto& Registry=Context->GetIdentityRegistry();AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Use;
        if(auto* Info=Argument.GetTypeInfo())
        {
            if(auto* Instance=static_cast<asCObjectType*>(Info);Instance->GetTemplateDefinition())
            {if(Registry.ResolveTypeUse(Instance->GetStableKey(),Use)!=AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)return {};}
            else{Use.Kind=AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;Use.Declaration=Info->GetStableKey();}
        }
        else{Use.Kind=AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;Use.Primitive=AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32;}
        if(Argument.IsReadOnly() || Argument.IsHandleToConst())Use.Qualifiers=Use.Qualifiers|AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const;
        if(Argument.IsObjectHandle())Use.Qualifiers=Use.Qualifiers|AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Handle|AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Nullable;
        if(Argument.IsReference())Use.Qualifiers=Use.Qualifiers|AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Reference;
        AS_NAMESPACE_QUALIFIER asSStableKey ArgumentKey;if(Registry.InternTypeUse(Use,ArgumentKey)!=AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)return {};
        AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Box;Box.Kind=AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;Box.Declaration=Template->GetStableKey();Box.Arguments={ArgumentKey};AS_NAMESPACE_QUALIFIER asSStableKey Result;
        return Registry.InternTypeUse(Box,Result)==AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded?Result:AS_NAMESPACE_QUALIFIER asSStableKey{};
    }
};
TEST_CLASS_WITH_FLAGS(NativeTemplateQualifierIdentity,"Angelscript.UnitTest.NativeEngine.Definitions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    void CheckBothOrders(bool ObjectHandles)
    {
        for(bool ConstFirst:{false,true})
        {
            FFixture F;ASSERT_THAT(IsTrue(F.Initialize()));
            asCDataType Mutable=ObjectHandles?asCDataType::CreateType(F.Object,false):F.Set->Primitive(ttInt);
            if(ObjectHandles)Mutable.MakeHandle(true);
            asCDataType Const=Mutable;if(ObjectHandles)Const.MakeHandleToConst(true);else Const.MakeReadOnly(true);
            const auto MutableKey=F.Key(Mutable),ConstKey=F.Key(Const);ASSERT_THAT(IsFalse(MutableKey.IsZero()));ASSERT_THAT(IsFalse(ConstKey.IsZero()));ASSERT_THAT(IsTrue(MutableKey!=ConstKey));
            const asCDataType& First=ConstFirst?Const:Mutable;const asCDataType& Second=ConstFirst?Mutable:Const;
            const auto FirstKey=ConstFirst?ConstKey:MutableKey,SecondKey=ConstFirst?MutableKey:ConstKey;
            asCObjectType* A=nullptr;asCObjectType* B=nullptr;
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->CreateHostTemplateInstance(*F.Template,FirstKey,MakeArrayView(&First,1),A)));
            ASSERT_THAT(IsNull(F.Set->FindTemplateInstance(F.Template,MakeArrayView(&Second,1))));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->CreateHostTemplateInstance(*F.Template,SecondKey,MakeArrayView(&Second,1),B)));
            ASSERT_THAT(IsTrue(A!=B));ASSERT_THAT(IsTrue(A->GetStableKey()==FirstKey));ASSERT_THAT(IsTrue(B->GetStableKey()==SecondKey));
            ASSERT_THAT(IsTrue(F.Set->FindTemplateInstance(F.Template,MakeArrayView(&First,1))==A));ASSERT_THAT(IsTrue(F.Set->FindTemplateInstance(F.Template,MakeArrayView(&Second,1))==B));
            ASSERT_THAT(IsTrue(ObjectHandles?A->templateSubTypes[0].IsHandleToConst()==ConstFirst:A->templateSubTypes[0].IsReadOnly()==ConstFirst));
            ASSERT_THAT(IsTrue(ObjectHandles?B->templateSubTypes[0].IsHandleToConst()!=ConstFirst:B->templateSubTypes[0].IsReadOnly()!=ConstFirst));
        }
    }
public:
    TEST_METHOD(HostObjectPointeeConstnessIsDistinctInBothCreationOrders)
    {CheckBothOrders(true);}
    TEST_METHOD(HostReadonlyPrimitiveArgumentsAreDistinctInBothCreationOrders)
    {CheckBothOrders(false);}
    TEST_METHOD(NestedQualifiedInstancesKeepInnerIdentityAndLookupDistinct)
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Initialize()));auto Mutable=F.Set->Primitive(ttInt),Const=Mutable;Const.MakeReadOnly(true);
        asCObjectType* A=nullptr;asCObjectType* B=nullptr;ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->CreateHostTemplateInstance(*F.Template,F.Key(Mutable),MakeArrayView(&Mutable,1),A)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->CreateHostTemplateInstance(*F.Template,F.Key(Const),MakeArrayView(&Const,1),B)));ASSERT_THAT(IsTrue(A!=B));
        const auto OuterA=asCDataType::CreateType(A,false),OuterB=asCDataType::CreateType(B,false);asCObjectType* AA=nullptr;asCObjectType* BB=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->CreateHostTemplateInstance(*F.Template,F.Key(OuterA),MakeArrayView(&OuterA,1),AA)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->CreateHostTemplateInstance(*F.Template,F.Key(OuterB),MakeArrayView(&OuterB,1),BB)));ASSERT_THAT(IsTrue(AA!=BB));
        ASSERT_THAT(IsTrue(AA->templateSubTypes[0].GetTypeInfo()==A));ASSERT_THAT(IsTrue(BB->templateSubTypes[0].GetTypeInfo()==B));
    }
    TEST_METHOD(FrozenMaterializationCachesRetainQualifiedRequests)
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Initialize()));auto Mutable=F.Set->Primitive(ttInt),Const=Mutable;Const.MakeReadOnly(true);const auto AKey=F.Key(Mutable),BKey=F.Key(Const);
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->FinalizeLayouts()));ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->Freeze()));
        asCDefinitionGraphLease Root=asCDefinitions::AdoptGraph(MoveTemp(F.Set));ASSERT_THAT(IsTrue(bool(Root)));
        asCDefinitionGraphLease A,B,Again;ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Root->MaterializeNativeTemplate(*F.Template,AKey,MakeArrayView(&Mutable,1),A,F.Context)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Root->MaterializeNativeTemplate(*F.Template,BKey,MakeArrayView(&Const,1),B,F.Context)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Root->MaterializeNativeTemplate(*F.Template,AKey,MakeArrayView(&Mutable,1),Again,F.Context)));
        ASSERT_THAT(IsTrue(A.Get()==Again.Get()));ASSERT_THAT(IsTrue(A.Get()!=B.Get()));
        auto* AT=A->FindTemplateInstance(F.Template,MakeArrayView(&Mutable,1));auto* BT=B->FindTemplateInstance(F.Template,MakeArrayView(&Const,1));ASSERT_THAT(IsNotNull(AT));ASSERT_THAT(IsNotNull(BT));
        ASSERT_THAT(IsNull(A->FindTemplateInstance(F.Template,MakeArrayView(&Const,1))));ASSERT_THAT(IsNull(B->FindTemplateInstance(F.Template,MakeArrayView(&Mutable,1))));
        ASSERT_THAT(IsTrue(AT->GetStableKey()==AKey));ASSERT_THAT(IsTrue(BT->GetStableKey()==BKey));
    }
};
}
#endif
