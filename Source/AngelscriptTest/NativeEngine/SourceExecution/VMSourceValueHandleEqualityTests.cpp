#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptValueHandleEqualityTests
{
    thread_local int32 GHandleEqualityCalls=0;
    void UnexpectedHandleEquality(asIScriptGeneric* Call){++GHandleEqualityCalls;Call->SetReturnByte(0);}
    struct FEqualityHost
    {
        FDetachedDefinitionFixture Fixture;
        asCDefinitionGraphLease Graph;
        bool Initialize()
        {
            asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
            Fixture.Set=asCDefinitions::Create(Options);Fixture.Scope=TEXT("value-handle-equality");
            auto* Root=Fixture.DefineType(TEXT("Root"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
            if(!Root||Fixture.Set->SetNativeLayout(*Root,16,8)!=asEDefinitionResult::Succeeded)return false;
            asSDefinitionParameter Other;Other.Name="Other";Other.Type=asCDataType::CreateType(Root,false);Other.Type.MakeHandle(true);
            auto* Equals=Fixture.DefineFunction(TEXT("opEquals"),TEXT("Native"),asFUNC_SYSTEM,Fixture.Set->Primitive(ttBool),MakeArrayView(&Other,1),Root);
            if(!Equals||Fixture.Set->BindNativeFunction(*Equals,asFUNCTION(UnexpectedHandleEquality),asCALL_GENERIC)!=asEDefinitionResult::Succeeded||!Fixture.FinalizeAndFreeze())return false;
            Graph=asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));return bool(Graph);
        }
    };
TEST_CLASS_WITH_FLAGS(VMSourceValueHandleEquality,"Angelscript.UnitTest.NativeEngine.SourceExecution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    void VerifyRun(const TCHAR* Source,bool bNull)
    {
        GHandleEqualityCalls=0;FEqualityHost Host;ASSERT_THAT(IsTrue(Host.Initialize()));
        FSourceExecutionInput Input(Source,Host.Fixture.Context,Host.Graph.Get());asCBuilder Builder(Input.Sources,Input.Options);
        const bool Built=Builder.RunThrough();ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(Builder)));if(!Built)return;
        auto* Run=FindSourceFunction(Builder,"Run");ASSERT_THAT(IsNotNull(Run));if(!Run)return;
        auto Emitted=EmitFromSession(Builder);ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,Emitted.Status));if(!Emitted.Image)return;
        FNativeEngineOwner Engine;ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,Engine.Ptr->InjectDefinitions(*Host.Graph)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,RegisterCompiledDefinitions(*Engine.Ptr,Builder)));
        asCExecutableSnapshot* Snapshot=nullptr;ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded,asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot)));if(!Snapshot)return;
        ON_SCOPE_EXIT{Snapshot->Release();};
        auto* Context=Engine.Ptr->CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context)return;
        ON_SCOPE_EXIT{Context->Release();};
        alignas(16) uint64 Object[2]={17,29};ASSERT_THAT(AreEqual(0,Context->Prepare(Run)));ASSERT_THAT(AreEqual(0,Context->SetArgObject(0,bNull?nullptr:Object)));
        const int32 Status=Context->Execute();if(Status!=asEXECUTION_FINISHED)TestRunner->AddError(UTF8_TO_TCHAR(Context->GetExceptionString()));
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Status));ASSERT_THAT(AreEqual(42,int32(Context->GetReturnDWord())));
        ASSERT_THAT(AreEqual(0,GHandleEqualityCalls));ASSERT_THAT(AreEqual(uint64(17),Object[0]));ASSERT_THAT(AreEqual(uint64(29),Object[1]));
    }
    TEST_METHOD(ValueEqualityAcceptsNativeHandleArguments)
    {
        VerifyRun(TEXT("class Probe{bool opEquals(Native::Root Other) const{return Other==nullptr;}} int Run(Native::Root Input){Probe Value;return Value==Input?42:0;}"),true);
    }
    TEST_METHOD(ValueInequalityNegatesNativeHandleComparison)
    {
        VerifyRun(TEXT("class Probe{bool opEquals(Native::Root Other) const{return Other==nullptr;}} int Run(Native::Root Input){Probe Value;return Value!=Input?42:0;}"),false);
    }
    TEST_METHOD(ConstValueEqualityAcceptsNullArguments)
    {
        VerifyRun(TEXT("class Probe{bool opEquals(Native::Root Other) const{return Other==nullptr;}} bool Compare(const Probe&in Value){return Value==nullptr;} int Run(Native::Root Input){Probe Value;return Compare(Value)?42:0;}"),true);
    }
    TEST_METHOD(HandleEqualityRetainsIdentityWithoutCallingOverloads)
    {
        VerifyRun(TEXT("int Run(Native::Root Input){Native::Root Alias=Input;if(Input!=Alias)return 1;if(Input==nullptr)return 2;return 42;}"),false);
    }
};
}
#endif
