#include "TestHarness.h"
#include "NativeDetachedDefinitionTestSupport.h"

namespace NativeDefinitionFactTests
{
static void Empty(asIScriptGeneric*){}
namespace NativeDefinitionFactsTestHelpers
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
    CHECK(F.Context->GetIdentityRegistry().ResolveFunction(Function.GetStableKey(),Descriptor)==AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
    CHECK(Function.traits.GetTrait(asTRAIT_NODISCARD)==Expected);
    CHECK(((uint16(Descriptor.DefinitionModifiers)&uint16(AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers::NoDiscard))!=0)==Expected);
    CHECK(F.Context->GetIdentityRegistry().ValidateFunction(Function.GetStableKey(),Descriptor)==AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
}


TEST_CASE("AngelscriptCore.Definitions.NativeDefinitionFacts.BuildingFactTogglesKeepStableIdentityAndFrozenEditsAreRejected", "[Definitions][NativeDefinitionFacts]")
{
    FDetachedDefinitionFixture F;auto* Function=Create(F);REQUIRE(Function != nullptr);if(!Function)return;
    const auto Key=Function->GetStableKey();const auto Count=F.Context->GetIdentityRegistry().GetIdentityCount();
    for(bool Enabled:{true,false,true})
    {
        asSNativeFunctionFacts Facts;auto Traits=Function->traits;Traits.SetTrait(asTRAIT_NODISCARD,Enabled);Traits.SetTrait(asTRAIT_FORCE_CONST_ARGUMENT_EXPRESSIONS,true);Facts.Traits=Traits.traits;Facts.DeprecationMessage="Retained native metadata";
        CHECK(F.Set->SetNativeFunctionFacts(*Function,Facts) == asEDefinitionResult::Succeeded);AssertFact(F,*Function,Enabled);
        CHECK(Function->GetStableKey()==Key);CHECK(F.Context->GetIdentityRegistry().GetIdentityCount() == Count);CHECK(Function->traits.GetTrait(asTRAIT_FORCE_CONST_ARGUMENT_EXPRESSIONS));
    }
    CHECK(F.FinalizeAndFreeze());asSNativeFunctionFacts Rejected;CHECK(F.Set->SetNativeFunctionFacts(*Function,Rejected) == asEDefinitionResult::InvalidState);AssertFact(F,*Function,true);
}

TEST_CASE("AngelscriptCore.Definitions.NativeDefinitionFacts.DependencyFactEditsCannotChangeTheFrozenParentRecord", "[Definitions][NativeDefinitionFacts]")
{
    FDetachedDefinitionFixture F;auto* Function=Create(F);REQUIRE(Function != nullptr);if(!Function)return;asSNativeFunctionFacts Facts;auto Traits=Function->traits;Traits.SetTrait(asTRAIT_NODISCARD,true);Facts.Traits=Traits.traits;
    CHECK(F.Set->SetNativeFunctionFacts(*Function,Facts) == asEDefinitionResult::Succeeded);CHECK(F.FinalizeAndFreeze());auto Parent=asCDefinitions::AdoptGraph(F.TakeSet());CHECK(bool(Parent));
    auto Child=asCDefinitions::Create();CHECK(Child->SetIdentityContext(F.Context) == asEDefinitionResult::Succeeded);CHECK(Child->AddDependency(Parent.Get()) == asEDefinitionResult::Succeeded);
    asSNativeFunctionFacts Rejected;CHECK(Child->SetNativeFunctionFacts(*Function,Rejected) == asEDefinitionResult::ForeignOwner);AssertFact(F,*Function,true);CHECK(Parent->ValidateFrozenDefinitions());
}
}

}
