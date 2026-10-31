#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_generic.h"
#include "as_vm_object.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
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
TEST_CLASS_WITH_FLAGS(VMSourceInheritedNativeMembers,"Angelscript.UnitTest.NativeEngine.SourceExecution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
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
        ASSERT_THAT(IsNotNull(Base));ASSERT_THAT(IsNotNull(Derived));if(!Base||!Derived)return;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->SetNativeLayout(*Base,16,8)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->SetNativeLayout(*Derived,16,8)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->SetBaseType(*Derived,*Base)));
        asCScriptFunction* Read=nullptr;
        if(ConstMethod)
        {
            AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Identity;
            Identity.StableScope=Host.Scope;Identity.Owner=Base->GetStableKey();Identity.Name=TEXT("Read");
            Identity.Kind=AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
            Identity.Modifiers=AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::ConstMethod;
            ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded,
                Host.Context->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32,Identity.ReturnType)));
            AS_NAMESPACE_QUALIFIER asSStableKey Key;
            ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded,Host.Context->GetIdentityRegistry().InternFunction(Identity,Key)));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->CreateFunction(Key,"Read","",asFUNC_SYSTEM,Read)));
            ASSERT_THAT(IsNotNull(Read));if(!Read)return;
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->DefineFunction(*Read,Host.Set->Primitive(ttInt),{},Base)));
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->SetFunctionDeclarationFacts(*Read,AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method,Base)));
            Read->SetReadOnly(true);
        }
        else Read=Host.DefineFunction(TEXT("Read"),TEXT(""),asFUNC_SYSTEM,Host.Set->Primitive(ttInt),{},Base);
        ASSERT_THAT(IsNotNull(Read));if(!Read)return;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->BindNativeFunction(*Read,asFUNCTION(ReadInheritedNativeReceiver),asCALL_GENERIC)));
        ASSERT_THAT(IsTrue(Host.FinalizeAndFreeze()));
        auto Graph=asCDefinitions::AdoptGraph(MoveTemp(Host.Set));ASSERT_THAT(IsTrue(bool(Graph)));if(!Graph)return;
        FSourceExecutionInput Input(Source,Host.Context,Graph.Get());asCBuilder Builder(Input.Sources,Input.Options);
        const bool Built=Builder.RunThrough();ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(Builder)));if(!Built)return;
        auto Emitted=EmitFromSession(Builder);ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,Emitted.Status));if(!Emitted.Image)return;
        auto* Run=FindSourceFunction(Builder,"Run");ASSERT_THAT(IsNotNull(Run));if(!Run)return;
        asCObjectType* Product=ScriptDerived?static_cast<asCObjectType*>(Builder.GetDefinitions()->FindType("Product")):nullptr;
        if(ScriptDerived&&!TestRunner->TestNotNull(TEXT("Compiled script-derived type must exist before definition transfer"),Product))return;
        FNativeEngineOwner Engine;
        Engine.Ptr->SetNativeReferenceCastCallback(&CastInheritedNativeReceiver);
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,Engine.Ptr->InjectDefinitions(*Graph)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,RegisterCompiledDefinitions(*Engine.Ptr,Builder)));
        asCExecutableSnapshot* Snapshot=nullptr;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded,asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot)));if(!Snapshot)return;
        void* Owned=nullptr;
        if(ScriptDerived)
        {
            ASSERT_THAT(IsNotNull(Product));if(!Product){Snapshot->Release();return;}
            Owned=asVmAllocateObject(Product);ASSERT_THAT(IsNotNull(Owned));if(!Owned){Snapshot->Release();return;}
        }
        ExpectedReceiver=ScriptDerived?Owned:static_cast<void*>(ReceiverStorage);
        auto* Context=Engine.Ptr->CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context){Snapshot->Release();return;}
        ASSERT_THAT(AreEqual(0,Context->Prepare(Run)));
        ASSERT_THAT(AreEqual(0,Context->SetArgObject(0,ExpectedReceiver)));
        const int32 Status=Context->Execute();const int32 Result=static_cast<int32>(Context->GetReturnDWord());
        if(Status!=asEXECUTION_FINISHED)TestRunner->AddError(UTF8_TO_TCHAR(Context->GetExceptionString()));
        Context->Release();if(Owned)asVmFreeObject(Owned);Snapshot->Release();
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Status));ASSERT_THAT(AreEqual(42,Result));
        ASSERT_THAT(AreEqual(1,NativeCalls));ASSERT_THAT(AreEqual(uint64(17),ReceiverStorage[0]));ASSERT_THAT(AreEqual(uint64(29),ReceiverStorage[1]));
    }
    void VerifyRejectedCall(const TCHAR* Source,bool DerivedOverload=false)
    {
        using namespace AngelscriptInheritedNativeMemberTests;
        NativeCalls=0;
        FDetachedDefinitionFixture Host;asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
        Host.Set=asCDefinitions::Create(Options);Host.Scope=TEXT("inherited-native-member-boundaries");
        auto* Base=Host.DefineType(TEXT("Base"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
        auto* Derived=Host.DefineType(TEXT("Derived"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
        ASSERT_THAT(IsNotNull(Base));ASSERT_THAT(IsNotNull(Derived));if(!Base||!Derived)return;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->SetNativeLayout(*Base,16,8)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->SetNativeLayout(*Derived,16,8)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->SetBaseType(*Derived,*Base)));
        auto* Read=Host.DefineFunction(TEXT("Read"),TEXT(""),asFUNC_SYSTEM,Host.Set->Primitive(ttInt),{},Base);
        ASSERT_THAT(IsNotNull(Read));if(!Read)return;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->BindNativeFunction(*Read,asFUNCTION(ReadInheritedNativeReceiver),asCALL_GENERIC)));
        if(DerivedOverload)
        {
            asSDefinitionParameter Value;Value.Name="Value";Value.Type=Host.Set->Primitive(ttInt);
            auto* OwnRead=Host.DefineFunction(TEXT("Read"),TEXT(""),asFUNC_SYSTEM,Host.Set->Primitive(ttInt),MakeArrayView(&Value,1),Derived);
            ASSERT_THAT(IsNotNull(OwnRead));if(!OwnRead)return;
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->BindNativeFunction(*OwnRead,asFUNCTION(ReadInheritedNativeReceiver),asCALL_GENERIC)));
        }
        ASSERT_THAT(IsTrue(Host.FinalizeAndFreeze()));
        auto Graph=asCDefinitions::AdoptGraph(MoveTemp(Host.Set));ASSERT_THAT(IsTrue(bool(Graph)));if(!Graph)return;
        FSourceExecutionInput Input(Source,Host.Context,Graph.Get());asCBuilder Builder(Input.Sources,Input.Options);
        ASSERT_THAT(IsFalse(Builder.RunThrough()));
        const FString Failure=DescribeBuilderFailure(Builder);
        ASSERT_THAT(IsTrue(Failure.Contains(TEXT("unresolved-member-call:Read")),*Failure));
        ASSERT_THAT(AreEqual(0,NativeCalls));
    }
    TEST_METHOD(ScriptDerivedImplicitReceiverInvokesTheNativeAncestorMethod)
    {
        VerifyInheritedCall(TEXT("class Product:Native::Derived{int ReadInherited(){return Read();}} int Run(Product Value){return Value.ReadInherited();}"),true);
    }
    TEST_METHOD(ConstImplicitReceiverInvokesTheConstNativeBaseMethod)
    {
        VerifyInheritedCall(TEXT("class Product:Native::Derived{int ReadInherited() const{return Read();}} int Run(Product Value){return Value.ReadInherited();}"),true,true);
    }
    TEST_METHOD(ImplicitNativeMemberTakesPrecedenceOverGlobalFunction)
    {
        VerifyInheritedCall(TEXT("int Read(){return 7;} class Product:Native::Derived{int ReadInherited(){return Read();}} int Run(Product Value){return Value.ReadInherited();}"),true);
    }
    TEST_METHOD(ConstImplicitReceiverRejectsTheMutableInheritedMethod)
    {
        VerifyRejectedCall(TEXT("class Product:Native::Derived{int ReadInherited() const{return Read();}} int Run(Product Value){return Value.ReadInherited();}"),false);
    }
    TEST_METHOD(ConstReceiverInvokesTheConstNativeBaseMethod)
    {
        VerifyInheritedCall(TEXT("int Run(const Native::Derived Value){return Value.Read();}"),false,true);
    }
    TEST_METHOD(ConstReceiverRejectsTheMutableInheritedMethod)
    {
        VerifyRejectedCall(TEXT("int Run(const Native::Derived Value){return Value.Read();}"));
    }
    TEST_METHOD(NativeDerivedDeclarationHidesBaseOverloads)
    {
        VerifyRejectedCall(TEXT("int Run(Native::Derived Value){return Value.Read();}"),true);
    }
    TEST_METHOD(ScriptDerivedDeclarationHidesNativeBaseOverloads)
    {
        VerifyRejectedCall(TEXT("class Product:Native::Derived{int Read(int Value){return Value;}} int Run(Product Value){return Value.Read();}"));
    }
    TEST_METHOD(NativeDerivedReceiverInvokesTheInheritedMethod)
    {
        VerifyInheritedCall(TEXT("int Run(Native::Derived Value) { return Value.Read(); }"));
    }
    TEST_METHOD(ScriptDerivedReceiverInvokesTheNativeAncestorMethod)
    {
        VerifyInheritedCall(TEXT("class Product : Native::Derived {} int Run(Product Value) { return Value.Read(); }"),true);
    }
};
#endif
