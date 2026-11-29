#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_generic.h"


namespace AngelscriptShortCircuitHandleTests
{
    alignas(8) uint64 Storage[2]={17,29};
    int32 FactoryCalls=0;
    void MakeReference(asIScriptGeneric* Call){++FactoryCalls;Call->SetReturnAddress(Storage);}
}
namespace VMSourceShortCircuitHandlesTestHelpers
{
void VerifyShortCircuit(bool LogicalOr)
{
    using namespace AngelscriptShortCircuitHandleTests;
    FDetachedDefinitionFixture Host;asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
    Host.Set=asCDefinitions::Create(Options);Host.Scope=TEXT("short-circuit-native-handles");
    auto* Root=Host.DefineType(TEXT("Root"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
    REQUIRE(Root != nullptr);if(!Root)return;
    CHECK(Host.Set->SetNativeLayout(*Root,16,8) == asEDefinitionResult::Succeeded);
    asCDataType Return=asCDataType::CreateType(Root,false);Return.MakeHandle(true);
    auto* Make=Host.DefineFunction(TEXT("Make"),TEXT("Host"),asFUNC_SYSTEM,Return,{});
    REQUIRE(Make != nullptr);if(!Make)return;
    CHECK(Host.Set->BindNativeFunction(*Make,asFUNCTION(MakeReference),asCALL_GENERIC) == asEDefinitionResult::Succeeded);
    CHECK(Host.FinalizeAndFreeze());
    auto Graph=asCDefinitions::AdoptGraph(MoveTemp(Host.Set));CHECK(bool(Graph));if(!Graph)return;
    FSourceExecutionInput Input(LogicalOr?TEXT("bool Run(bool Left){return Left || Host::Make()!=nullptr;}"):TEXT("bool Run(bool Left){return Left && Host::Make()!=nullptr;}"),Host.Context,Graph.Get());
    asCBuilder Builder(Input.Sources,Input.Options);const bool Built=Builder.RunThrough();{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }if(!Built)return;
    auto Emitted=EmitFromSession(Builder);CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);if(!Emitted.Image)return;
    auto* Run=FindSourceFunction(Builder,"Run");REQUIRE(Run != nullptr);if(!Run)return;
    FNativeEngineOwner Engine;CHECK(Engine.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot=nullptr;const auto Linked=asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot);
    CHECK(Linked == asEByteCodeLinkStatus::Succeeded);if(!Snapshot)return;
    auto* Context=Engine.Ptr->CreateContext();REQUIRE(Context != nullptr);if(!Context){Snapshot->Release();return;}
    for(bool Left:{false,true})
    {
        FactoryCalls=0;
        CHECK(Context->Prepare(Run) == 0);CHECK(Context->SetArgByte(0,Left?1:0) == 0);
        const int32 Status=Context->Execute();const bool Result=Context->GetReturnByte()!=0;
        if(Status!=asEXECUTION_FINISHED)FAIL_CHECK(Context->GetExceptionString());
        CHECK(Status == asEXECUTION_FINISHED);CHECK(Result==(LogicalOr?true:Left));
        CHECK(FactoryCalls == ((LogicalOr?!Left:Left)?1:0));
    }
    Context->Release();Snapshot->Release();
    CHECK(Storage[0] == uint64(17));CHECK(Storage[1] == uint64(29));
}

void VerifyConditional(bool Borrowed, bool NullFirst)
{
    using namespace AngelscriptShortCircuitHandleTests;
    FDetachedDefinitionFixture Host; asSDefinitionOptions Options; Options.Kind=asETypeInfoKind::HostProcess;
    Host.Set=asCDefinitions::Create(Options); Host.Scope=TEXT("conditional-native-handles");
    auto* Root=Host.DefineType(TEXT("Root"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
    CHECK(Root != nullptr); if(!Root)return;
    CHECK(Host.Set->SetNativeLayout(*Root,16,8) == asEDefinitionResult::Succeeded);
    auto Return=asCDataType::CreateType(Root,false); Return.MakeHandle(true);
    auto* Make=Host.DefineFunction(TEXT("Make"),TEXT("Host"),asFUNC_SYSTEM,Return,{});
    CHECK(Make != nullptr); if(!Make)return;
    CHECK(Host.Set->BindNativeFunction(*Make,asFUNCTION(MakeReference),asCALL_GENERIC) == asEDefinitionResult::Succeeded);
    CHECK(Host.FinalizeAndFreeze());
    auto Graph=asCDefinitions::AdoptGraph(MoveTemp(Host.Set)); CHECK(bool(Graph)); if(!Graph)return;
    const FString Value=Borrowed?TEXT("Input"):TEXT("Host::Make()");
    const FString Branches=NullFirst?TEXT("nullptr : ")+Value:Value+TEXT(" : nullptr");
    const FString Source=TEXT("Native::Root Choose(bool Selected")+FString(Borrowed?TEXT(", Native::Root Input"):TEXT(""))+
        TEXT("){ return Selected ? ")+Branches+TEXT("; }");
    FSourceExecutionInput Input(Source,Host.Context,Graph.Get());
    asCBuilder Builder(Input.Sources,Input.Options); const bool Built=Builder.RunThrough();
    { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(Built); } if(!Built)return;
    auto Emitted=EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded); if(!Emitted.Image)return;
    auto* Choose=FindSourceFunction(Builder,"Choose"); CHECK(Choose != nullptr); if(!Choose)return;
    FNativeEngineOwner Engine; CHECK(Engine.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot=nullptr;
    CHECK(asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot) == asEByteCodeLinkStatus::Succeeded); if(!Snapshot)return;
    auto* Context=Engine.Ptr->CreateContext(); CHECK(Context != nullptr); if(!Context){Snapshot->Release();return;}
    for(bool Selected:{false,true})
    {
        FactoryCalls=0;
        CHECK(Context->Prepare(Choose) == 0);
        CHECK(Context->SetArgByte(0,Selected?1:0) == 0);
        if(Borrowed)CHECK(Context->SetArgObject(1,Storage) == 0);
        const int32 Status=Context->Execute();
        CHECK(Status == asEXECUTION_FINISHED);
        const bool HasObject=Selected!=NullFirst;
        CHECK(reinterpret_cast<UPTRINT>(Context->GetReturnObject()) == (HasObject?reinterpret_cast<UPTRINT>(Storage):UPTRINT(0)));
        CHECK(FactoryCalls == ((!Borrowed && HasObject)?1:0));
    }
    Context->Release(); Snapshot->Release();
    CHECK(Storage[0] == uint64(17)); CHECK(Storage[1] == uint64(29));
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceShortCircuitHandles.LogicalOrReleasesRightBranchHandlesBeforeJoining", "[SourceExecution][VMSourceShortCircuitHandles]")
{
VerifyShortCircuit(true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceShortCircuitHandles.LogicalAndReleasesRightBranchHandlesBeforeJoining", "[SourceExecution][VMSourceShortCircuitHandles]")
{
VerifyShortCircuit(false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceShortCircuitHandles.ConditionalBorrowedHandlesKeepBothBranchAddresses", "[SourceExecution][VMSourceShortCircuitHandles]")
{
VerifyConditional(true,false);VerifyConditional(true,true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceShortCircuitHandles.ConditionalFactoryHandlesKeepPointerAndBranchEffects", "[SourceExecution][VMSourceShortCircuitHandles]")
{
VerifyConditional(false,false);VerifyConditional(false,true);
}
}

