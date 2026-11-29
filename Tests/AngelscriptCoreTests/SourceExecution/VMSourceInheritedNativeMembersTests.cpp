#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_generic.h"
#include "as_vm_object.h"


namespace AngelscriptInheritedNativeMemberTests
{
    alignas(8) uint64 ReceiverStorage[2]={17,29};
    int32 NativeCalls=0;
    void* ExpectedReceiver=ReceiverStorage;
    void* CastInheritedNativeReceiver(void* Object,const asCObjectType* From,const asCObjectType* To)
    {
        return Object==ReceiverStorage&&From&&To&&From->DerivesFrom(To)?Object:nullptr;
    }
    void ReadInheritedNativeReceiver(asIScriptGeneric* Call)
    {
        ++NativeCalls;
        Call->SetReturnDWord(Call->GetObject()==ExpectedReceiver?42:0);
    }
}
namespace VMSourceInheritedNativeMembersTestHelpers
{
void VerifyInheritedCall(const TCHAR* Source,bool ScriptDerived=false,bool ConstMethod=false)
{
    using namespace AngelscriptInheritedNativeMemberTests;
    NativeCalls=0;
    FDetachedDefinitionFixture Host;
    asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
    Host.Set=asCDefinitions::Create(Options);Host.Scope=TEXT("inherited-native-members");
    auto* Base=Host.DefineType(TEXT("Base"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
    auto* Derived=Host.DefineType(TEXT("Derived"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
    REQUIRE(Base != nullptr);REQUIRE(Derived != nullptr);if(!Base||!Derived)return;
    CHECK(Host.Set->SetNativeLayout(*Base,16,8) == asEDefinitionResult::Succeeded);
    CHECK(Host.Set->SetNativeLayout(*Derived,16,8) == asEDefinitionResult::Succeeded);
    CHECK(Host.Set->SetBaseType(*Derived,*Base) == asEDefinitionResult::Succeeded);
    asCScriptFunction* Read=nullptr;
    if(ConstMethod)
    {
        AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Identity;
        Identity.StableScope=Host.Scope;Identity.Owner=Base->GetStableKey();Identity.Name=TEXT("Read");
        Identity.Kind=AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
        Identity.Modifiers=AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::ConstMethod;
        CHECK(Host.Context->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32,Identity.ReturnType) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
        AS_NAMESPACE_QUALIFIER asSStableKey Key;
        CHECK(Host.Context->GetIdentityRegistry().InternFunction(Identity,Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
        CHECK(Host.Set->CreateFunction(Key,"Read","",asFUNC_SYSTEM,Read) == asEDefinitionResult::Succeeded);
        REQUIRE(Read != nullptr);if(!Read)return;
        CHECK(Host.Set->DefineFunction(*Read,Host.Set->Primitive(ttInt),{},Base) == asEDefinitionResult::Succeeded);
        CHECK(Host.Set->SetFunctionDeclarationFacts(*Read,AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method,Base) == asEDefinitionResult::Succeeded);
        Read->SetReadOnly(true);
    }
    else Read=Host.DefineFunction(TEXT("Read"),TEXT(""),asFUNC_SYSTEM,Host.Set->Primitive(ttInt),{},Base);
    REQUIRE(Read != nullptr);if(!Read)return;
    CHECK(Host.Set->BindNativeFunction(*Read,asFUNCTION(ReadInheritedNativeReceiver),asCALL_GENERIC) == asEDefinitionResult::Succeeded);
    CHECK(Host.FinalizeAndFreeze());
    auto Graph=asCDefinitions::AdoptGraph(MoveTemp(Host.Set));CHECK(bool(Graph));if(!Graph)return;
    FSourceExecutionInput Input(Source,Host.Context,Graph.Get());asCBuilder Builder(Input.Sources,Input.Options);
    const bool Built=Builder.RunThrough();{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }if(!Built)return;
    auto Emitted=EmitFromSession(Builder);CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);if(!Emitted.Image)return;
    auto* Run=FindSourceFunction(Builder,"Run");REQUIRE(Run != nullptr);if(!Run)return;
    asCObjectType* Product=ScriptDerived?static_cast<asCObjectType*>(Builder.GetDefinitions()->FindType("Product")):nullptr;
    if(ScriptDerived){ INFO("Compiled script-derived type must exist before definition transfer"); REQUIRE(Product != nullptr); }
    FNativeEngineOwner Engine;
    Engine.Ptr->SetNativeReferenceCastCallback(&CastInheritedNativeReceiver);
    CHECK(Engine.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot=nullptr;
    CHECK(asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot) == asEByteCodeLinkStatus::Succeeded);if(!Snapshot)return;
    void* Owned=nullptr;
    if(ScriptDerived)
    {
        REQUIRE(Product != nullptr);if(!Product){Snapshot->Release();return;}
        Owned=asVmAllocateObject(Product);REQUIRE(Owned != nullptr);if(!Owned){Snapshot->Release();return;}
    }
    ExpectedReceiver=ScriptDerived?Owned:static_cast<void*>(ReceiverStorage);
    auto* Context=Engine.Ptr->CreateContext();REQUIRE(Context != nullptr);if(!Context){Snapshot->Release();return;}
    CHECK(Context->Prepare(Run) == 0);
    CHECK(Context->SetArgObject(0,ExpectedReceiver) == 0);
    const int32 Status=Context->Execute();const int32 Result=static_cast<int32>(Context->GetReturnDWord());
    if(Status!=asEXECUTION_FINISHED)FAIL_CHECK(Context->GetExceptionString());
    Context->Release();if(Owned)asVmFreeObject(Owned);Snapshot->Release();
    CHECK(Status == asEXECUTION_FINISHED);CHECK(Result == 42);
    CHECK(NativeCalls == 1);CHECK(ReceiverStorage[0] == uint64(17));CHECK(ReceiverStorage[1] == uint64(29));
}
void VerifyRejectedCall(const TCHAR* Source,bool DerivedOverload=false)
{
    using namespace AngelscriptInheritedNativeMemberTests;
    NativeCalls=0;
    FDetachedDefinitionFixture Host;asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
    Host.Set=asCDefinitions::Create(Options);Host.Scope=TEXT("inherited-native-member-boundaries");
    auto* Base=Host.DefineType(TEXT("Base"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
    auto* Derived=Host.DefineType(TEXT("Derived"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
    REQUIRE(Base != nullptr);REQUIRE(Derived != nullptr);if(!Base||!Derived)return;
    CHECK(Host.Set->SetNativeLayout(*Base,16,8) == asEDefinitionResult::Succeeded);
    CHECK(Host.Set->SetNativeLayout(*Derived,16,8) == asEDefinitionResult::Succeeded);
    CHECK(Host.Set->SetBaseType(*Derived,*Base) == asEDefinitionResult::Succeeded);
    auto* Read=Host.DefineFunction(TEXT("Read"),TEXT(""),asFUNC_SYSTEM,Host.Set->Primitive(ttInt),{},Base);
    REQUIRE(Read != nullptr);if(!Read)return;
    CHECK(Host.Set->BindNativeFunction(*Read,asFUNCTION(ReadInheritedNativeReceiver),asCALL_GENERIC) == asEDefinitionResult::Succeeded);
    if(DerivedOverload)
    {
        asSDefinitionParameter Value;Value.Name="Value";Value.Type=Host.Set->Primitive(ttInt);
        auto* OwnRead=Host.DefineFunction(TEXT("Read"),TEXT(""),asFUNC_SYSTEM,Host.Set->Primitive(ttInt),MakeArrayView(&Value,1),Derived);
        REQUIRE(OwnRead != nullptr);if(!OwnRead)return;
        CHECK(Host.Set->BindNativeFunction(*OwnRead,asFUNCTION(ReadInheritedNativeReceiver),asCALL_GENERIC) == asEDefinitionResult::Succeeded);
    }
    CHECK(Host.FinalizeAndFreeze());
    auto Graph=asCDefinitions::AdoptGraph(MoveTemp(Host.Set));CHECK(bool(Graph));if(!Graph)return;
    FSourceExecutionInput Input(Source,Host.Context,Graph.Get());asCBuilder Builder(Input.Sources,Input.Options);
    CHECK_FALSE(Builder.RunThrough());
    const FString Failure=DescribeBuilderFailure(Builder);
    { INFO(TCHAR_TO_UTF8(*Failure)); CHECK(Failure.Contains(TEXT("unresolved-member-call:Read"))); }
    CHECK(NativeCalls == 0);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.ScriptDerivedImplicitReceiverInvokesTheNativeAncestorMethod", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyInheritedCall(TEXT("class Product:Native::Derived{int ReadInherited(){return Read();}} int Run(Product Value){return Value.ReadInherited();}"),true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.ConstImplicitReceiverInvokesTheConstNativeBaseMethod", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyInheritedCall(TEXT("class Product:Native::Derived{int ReadInherited() const{return Read();}} int Run(Product Value){return Value.ReadInherited();}"),true,true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.ImplicitNativeMemberTakesPrecedenceOverGlobalFunction", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyInheritedCall(TEXT("int Read(){return 7;} class Product:Native::Derived{int ReadInherited(){return Read();}} int Run(Product Value){return Value.ReadInherited();}"),true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.ConstImplicitReceiverRejectsTheMutableInheritedMethod", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyRejectedCall(TEXT("class Product:Native::Derived{int ReadInherited() const{return Read();}} int Run(Product Value){return Value.ReadInherited();}"),false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.ConstReceiverInvokesTheConstNativeBaseMethod", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyInheritedCall(TEXT("int Run(const Native::Derived Value){return Value.Read();}"),false,true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.ConstReceiverRejectsTheMutableInheritedMethod", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyRejectedCall(TEXT("int Run(const Native::Derived Value){return Value.Read();}"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.NativeDerivedDeclarationHidesBaseOverloads", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyRejectedCall(TEXT("int Run(Native::Derived Value){return Value.Read();}"),true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.ScriptDerivedDeclarationHidesNativeBaseOverloads", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyRejectedCall(TEXT("class Product:Native::Derived{int Read(int Value){return Value;}} int Run(Product Value){return Value.Read();}"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.NativeDerivedReceiverInvokesTheInheritedMethod", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyInheritedCall(TEXT("int Run(Native::Derived Value) { return Value.Read(); }"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceInheritedNativeMembers.ScriptDerivedReceiverInvokesTheNativeAncestorMethod", "[SourceExecution][VMSourceInheritedNativeMembers]")
{
    VerifyInheritedCall(TEXT("class Product : Native::Derived {} int Run(Product Value) { return Value.Read(); }"),true);
}
}

