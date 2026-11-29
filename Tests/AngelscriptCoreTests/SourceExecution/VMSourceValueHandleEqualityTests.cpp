#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "Misc/ScopeExit.h"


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
namespace VMSourceValueHandleEqualityTestHelpers
{
void VerifyRun(const TCHAR* Source,bool bNull)
{
    GHandleEqualityCalls=0;FEqualityHost Host;CHECK(Host.Initialize());
    FSourceExecutionInput Input(Source,Host.Fixture.Context,Host.Graph.Get());asCBuilder Builder(Input.Sources,Input.Options);
    const bool Built=Builder.RunThrough();{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }if(!Built)return;
    auto* Run=FindSourceFunction(Builder,"Run");REQUIRE(Run != nullptr);if(!Run)return;
    auto Emitted=EmitFromSession(Builder);CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);if(!Emitted.Image)return;
    FNativeEngineOwner Engine;CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot=nullptr;CHECK(asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot) == asEByteCodeLinkStatus::Succeeded);if(!Snapshot)return;
    ON_SCOPE_EXIT{Snapshot->Release();};
    auto* Context=Engine.Ptr->CreateContext();REQUIRE(Context != nullptr);if(!Context)return;
    ON_SCOPE_EXIT{Context->Release();};
    alignas(16) uint64 Object[2]={17,29};CHECK(Context->Prepare(Run) == 0);CHECK(Context->SetArgObject(0,bNull?nullptr:Object) == 0);
    const int32 Status=Context->Execute();if(Status!=asEXECUTION_FINISHED)FAIL_CHECK(Context->GetExceptionString());
    CHECK(Status == asEXECUTION_FINISHED);CHECK(int32(Context->GetReturnDWord()) == 42);
    CHECK(GHandleEqualityCalls == 0);CHECK(Object[0] == uint64(17));CHECK(Object[1] == uint64(29));
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueHandleEquality.ValueEqualityAcceptsNativeHandleArguments", "[SourceExecution][VMSourceValueHandleEquality]")
{
    VerifyRun(TEXT("class Probe{bool opEquals(Native::Root Other) const{return Other==nullptr;}} int Run(Native::Root Input){Probe Value;return Value==Input?42:0;}"),true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueHandleEquality.ValueInequalityNegatesNativeHandleComparison", "[SourceExecution][VMSourceValueHandleEquality]")
{
    VerifyRun(TEXT("class Probe{bool opEquals(Native::Root Other) const{return Other==nullptr;}} int Run(Native::Root Input){Probe Value;return Value!=Input?42:0;}"),false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueHandleEquality.ConstValueEqualityAcceptsNullArguments", "[SourceExecution][VMSourceValueHandleEquality]")
{
    VerifyRun(TEXT("class Probe{bool opEquals(Native::Root Other) const{return Other==nullptr;}} bool Compare(const Probe&in Value){return Value==nullptr;} int Run(Native::Root Input){Probe Value;return Compare(Value)?42:0;}"),true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueHandleEquality.HandleEqualityRetainsIdentityWithoutCallingOverloads", "[SourceExecution][VMSourceValueHandleEquality]")
{
    VerifyRun(TEXT("int Run(Native::Root Input){Native::Root Alias=Input;if(Input!=Alias)return 1;if(Input==nullptr)return 2;return 42;}"),false);
}
}

}
