#include "CQTest.h"
#include "NativeEngine/Definitions/NativeDetachedDefinitionTestSupport.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace NativeDefinitionFactTests
{
static void Empty(asIScriptGeneric*){}
TEST_CLASS_WITH_FLAGS(NativeDefinitionFacts,"Angelscript.UnitTest.NativeEngine.Definitions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    asCScriptFunction* Create(FDetachedDefinitionFixture& F)
    {
        if(!F.BindContext())return nullptr;
        auto* Function=F.DefineFunction(TEXT("Read"),TEXT(""),asFUNC_SYSTEM,F.Set->Primitive(ttVoid),{});
        if(!Function || F.Set->BindNativeFunction(*Function,asFUNCTION(Empty),asCALL_GENERIC,nullptr)!=asEDefinitionResult::Succeeded)return nullptr;
        return Function;
    }
    void AssertFact(FDetachedDefinitionFixture& F,asCScriptFunction& Function,bool Expected)
    {
        AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Descriptor;
        ASSERT_THAT(IsTrue(F.Context->GetIdentityRegistry().ResolveFunction(Function.GetStableKey(),Descriptor)==AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
        ASSERT_THAT(IsTrue(Function.traits.GetTrait(asTRAIT_NODISCARD)==Expected));
        ASSERT_THAT(IsTrue(((uint16(Descriptor.DefinitionModifiers)&uint16(AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers::NoDiscard))!=0)==Expected));
        ASSERT_THAT(IsTrue(F.Context->GetIdentityRegistry().ValidateFunction(Function.GetStableKey(),Descriptor)==AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
    }
public:
    TEST_METHOD(BuildingFactTogglesKeepStableIdentityAndFrozenEditsAreRejected)
    {
        FDetachedDefinitionFixture F;auto* Function=Create(F);ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        const auto Key=Function->GetStableKey();const auto Count=F.Context->GetIdentityRegistry().GetIdentityCount();
        for(bool Enabled:{true,false,true})
        {
            asSNativeFunctionFacts Facts;auto Traits=Function->traits;Traits.SetTrait(asTRAIT_NODISCARD,Enabled);Traits.SetTrait(asTRAIT_FORCE_CONST_ARGUMENT_EXPRESSIONS,true);Facts.Traits=Traits.traits;Facts.DeprecationMessage="Retained native metadata";
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->SetNativeFunctionFacts(*Function,Facts)));AssertFact(F,*Function,Enabled);
            ASSERT_THAT(IsTrue(Function->GetStableKey()==Key));ASSERT_THAT(AreEqual(Count,F.Context->GetIdentityRegistry().GetIdentityCount()));ASSERT_THAT(IsTrue(Function->traits.GetTrait(asTRAIT_FORCE_CONST_ARGUMENT_EXPRESSIONS)));
        }
        ASSERT_THAT(IsTrue(F.FinalizeAndFreeze()));asSNativeFunctionFacts Rejected;ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidState,F.Set->SetNativeFunctionFacts(*Function,Rejected)));AssertFact(F,*Function,true);
    }
    TEST_METHOD(DependencyFactEditsCannotChangeTheFrozenParentRecord)
    {
        FDetachedDefinitionFixture F;auto* Function=Create(F);ASSERT_THAT(IsNotNull(Function));if(!Function)return;asSNativeFunctionFacts Facts;auto Traits=Function->traits;Traits.SetTrait(asTRAIT_NODISCARD,true);Facts.Traits=Traits.traits;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,F.Set->SetNativeFunctionFacts(*Function,Facts)));ASSERT_THAT(IsTrue(F.FinalizeAndFreeze()));auto Parent=asCDefinitions::AdoptGraph(F.TakeSet());ASSERT_THAT(IsTrue(bool(Parent)));
        auto Child=asCDefinitions::Create();ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Child->SetIdentityContext(F.Context)));ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Child->AddDependency(Parent.Get())));
        asSNativeFunctionFacts Rejected;ASSERT_THAT(AreEqual(asEDefinitionResult::ForeignOwner,Child->SetNativeFunctionFacts(*Function,Rejected)));AssertFact(F,*Function,true);ASSERT_THAT(IsTrue(Parent->ValidateFrozenDefinitions()));
    }
};
}
#endif
