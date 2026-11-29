#include "TestHarness.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "frontend/AST/as_type_context.h"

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
namespace NativeTemplateQualifierIdentityTestHelpers
{
void CheckBothOrders(bool ObjectHandles)
{
    for(bool ConstFirst:{false,true})
    {
        FFixture F;CHECK(F.Initialize());
        asCDataType Mutable=ObjectHandles?asCDataType::CreateType(F.Object,false):F.Set->Primitive(ttInt);
        if(ObjectHandles)Mutable.MakeHandle(true);
        asCDataType Const=Mutable;if(ObjectHandles)Const.MakeHandleToConst(true);else Const.MakeReadOnly(true);
        const auto MutableKey=F.Key(Mutable),ConstKey=F.Key(Const);CHECK_FALSE(MutableKey.IsZero());CHECK_FALSE(ConstKey.IsZero());CHECK(MutableKey!=ConstKey);
        const asCDataType& First=ConstFirst?Const:Mutable;const asCDataType& Second=ConstFirst?Mutable:Const;
        const auto FirstKey=ConstFirst?ConstKey:MutableKey,SecondKey=ConstFirst?MutableKey:ConstKey;
        asCObjectType* A=nullptr;asCObjectType* B=nullptr;
        CHECK(F.Set->CreateHostTemplateInstance(*F.Template,FirstKey,MakeArrayView(&First,1),A) == asEDefinitionResult::Succeeded);
        CHECK(F.Set->FindTemplateInstance(F.Template,MakeArrayView(&Second,1)) == nullptr);
        CHECK(F.Set->CreateHostTemplateInstance(*F.Template,SecondKey,MakeArrayView(&Second,1),B) == asEDefinitionResult::Succeeded);
        CHECK(A!=B);CHECK(A->GetStableKey()==FirstKey);CHECK(B->GetStableKey()==SecondKey);
        CHECK(F.Set->FindTemplateInstance(F.Template,MakeArrayView(&First,1))==A);CHECK(F.Set->FindTemplateInstance(F.Template,MakeArrayView(&Second,1))==B);
        CHECK((ObjectHandles?A->templateSubTypes[0].IsHandleToConst()==ConstFirst:A->templateSubTypes[0].IsReadOnly()==ConstFirst));
        CHECK((ObjectHandles?B->templateSubTypes[0].IsHandleToConst()!=ConstFirst:B->templateSubTypes[0].IsReadOnly()!=ConstFirst));
    }
}


TEST_CASE("AngelscriptCore.Definitions.NativeTemplateQualifierIdentity.HostObjectPointeeConstnessIsDistinctInBothCreationOrders", "[Definitions][NativeTemplateQualifierIdentity]")
{
CheckBothOrders(true);
}

TEST_CASE("AngelscriptCore.Definitions.NativeTemplateQualifierIdentity.HostReadonlyPrimitiveArgumentsAreDistinctInBothCreationOrders", "[Definitions][NativeTemplateQualifierIdentity]")
{
CheckBothOrders(false);
}

TEST_CASE("AngelscriptCore.Definitions.NativeTemplateQualifierIdentity.NestedQualifiedInstancesKeepInnerIdentityAndLookupDistinct", "[Definitions][NativeTemplateQualifierIdentity]")
{
    FFixture F;CHECK(F.Initialize());auto Mutable=F.Set->Primitive(ttInt),Const=Mutable;Const.MakeReadOnly(true);
    asCObjectType* A=nullptr;asCObjectType* B=nullptr;CHECK(F.Set->CreateHostTemplateInstance(*F.Template,F.Key(Mutable),MakeArrayView(&Mutable,1),A) == asEDefinitionResult::Succeeded);
    CHECK(F.Set->CreateHostTemplateInstance(*F.Template,F.Key(Const),MakeArrayView(&Const,1),B) == asEDefinitionResult::Succeeded);CHECK(A!=B);
    const auto OuterA=asCDataType::CreateType(A,false),OuterB=asCDataType::CreateType(B,false);asCObjectType* AA=nullptr;asCObjectType* BB=nullptr;
    CHECK(F.Set->CreateHostTemplateInstance(*F.Template,F.Key(OuterA),MakeArrayView(&OuterA,1),AA) == asEDefinitionResult::Succeeded);
    CHECK(F.Set->CreateHostTemplateInstance(*F.Template,F.Key(OuterB),MakeArrayView(&OuterB,1),BB) == asEDefinitionResult::Succeeded);CHECK(AA!=BB);
    CHECK(AA->templateSubTypes[0].GetTypeInfo()==A);CHECK(BB->templateSubTypes[0].GetTypeInfo()==B);
}

TEST_CASE("AngelscriptCore.Definitions.NativeTemplateQualifierIdentity.FrozenMaterializationCachesRetainQualifiedRequests", "[Definitions][NativeTemplateQualifierIdentity]")
{
    FFixture F;CHECK(F.Initialize());auto Mutable=F.Set->Primitive(ttInt),Const=Mutable;Const.MakeReadOnly(true);const auto AKey=F.Key(Mutable),BKey=F.Key(Const);
    CHECK(F.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);CHECK(F.Set->Freeze() == asEDefinitionResult::Succeeded);
    asCDefinitionGraphLease Root=asCDefinitions::AdoptGraph(MoveTemp(F.Set));CHECK(bool(Root));
    asCDefinitionGraphLease A,B,Again;CHECK(Root->MaterializeNativeTemplate(*F.Template,AKey,MakeArrayView(&Mutable,1),A,F.Context) == asEDefinitionResult::Succeeded);
    CHECK(Root->MaterializeNativeTemplate(*F.Template,BKey,MakeArrayView(&Const,1),B,F.Context) == asEDefinitionResult::Succeeded);
    CHECK(Root->MaterializeNativeTemplate(*F.Template,AKey,MakeArrayView(&Mutable,1),Again,F.Context) == asEDefinitionResult::Succeeded);
    CHECK(A.Get()==Again.Get());CHECK(A.Get()!=B.Get());
    auto* AT=A->FindTemplateInstance(F.Template,MakeArrayView(&Mutable,1));auto* BT=B->FindTemplateInstance(F.Template,MakeArrayView(&Const,1));REQUIRE(AT != nullptr);REQUIRE(BT != nullptr);
    CHECK(A->FindTemplateInstance(F.Template,MakeArrayView(&Const,1)) == nullptr);CHECK(B->FindTemplateInstance(F.Template,MakeArrayView(&Mutable,1)) == nullptr);
    CHECK(AT->GetStableKey()==AKey);CHECK(BT->GetStableKey()==BKey);
}
}

}
