#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_generic.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptShortCircuitHandleTests
{
    alignas(8) uint64 Storage[2]={17,29};
    int32 FactoryCalls=0;
    void MakeReference(asIScriptGeneric* Call){++FactoryCalls;Call->SetReturnAddress(Storage);}
}
TEST_CLASS_WITH_FLAGS(VMSourceShortCircuitHandles,"Angelscript.UnitTest.NativeEngine.SourceExecution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    void VerifyShortCircuit(bool LogicalOr)
    {
        using namespace AngelscriptShortCircuitHandleTests;
        FDetachedDefinitionFixture Host;asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
        Host.Set=asCDefinitions::Create(Options);Host.Scope=TEXT("short-circuit-native-handles");
        auto* Root=Host.DefineType(TEXT("Root"),TEXT("Native"),asOBJ_REF|asOBJ_NOCOUNT|asOBJ_IMPLICIT_HANDLE);
        ASSERT_THAT(IsNotNull(Root));if(!Root)return;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->SetNativeLayout(*Root,16,8)));
        asCDataType Return=asCDataType::CreateType(Root,false);Return.MakeHandle(true);
        auto* Make=Host.DefineFunction(TEXT("Make"),TEXT("Host"),asFUNC_SYSTEM,Return,{});
        ASSERT_THAT(IsNotNull(Make));if(!Make)return;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Host.Set->BindNativeFunction(*Make,asFUNCTION(MakeReference),asCALL_GENERIC)));
        ASSERT_THAT(IsTrue(Host.FinalizeAndFreeze()));
        auto Graph=asCDefinitions::AdoptGraph(MoveTemp(Host.Set));ASSERT_THAT(IsTrue(bool(Graph)));if(!Graph)return;
        FSourceExecutionInput Input(LogicalOr?TEXT("bool Run(bool Left){return Left || Host::Make()!=nullptr;}"):TEXT("bool Run(bool Left){return Left && Host::Make()!=nullptr;}"),Host.Context,Graph.Get());
        asCBuilder Builder(Input.Sources,Input.Options);const bool Built=Builder.RunThrough();ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(Builder)));if(!Built)return;
        auto Emitted=EmitFromSession(Builder);ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,Emitted.Status));if(!Emitted.Image)return;
        auto* Run=FindSourceFunction(Builder,"Run");ASSERT_THAT(IsNotNull(Run));if(!Run)return;
        FNativeEngineOwner Engine;ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,Engine.Ptr->InjectDefinitions(*Graph)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,RegisterCompiledDefinitions(*Engine.Ptr,Builder)));
        asCExecutableSnapshot* Snapshot=nullptr;const auto Linked=asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot);
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded,Linked));if(!Snapshot)return;
        auto* Context=Engine.Ptr->CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context){Snapshot->Release();return;}
        for(bool Left:{false,true})
        {
            FactoryCalls=0;
            ASSERT_THAT(AreEqual(0,Context->Prepare(Run)));ASSERT_THAT(AreEqual(0,Context->SetArgByte(0,Left?1:0)));
            const int32 Status=Context->Execute();const bool Result=Context->GetReturnByte()!=0;
            if(Status!=asEXECUTION_FINISHED)TestRunner->AddError(UTF8_TO_TCHAR(Context->GetExceptionString()));
            ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Status));ASSERT_THAT(IsTrue(Result==(LogicalOr?true:Left)));
            ASSERT_THAT(AreEqual((LogicalOr?!Left:Left)?1:0,FactoryCalls));
        }
        Context->Release();Snapshot->Release();
        ASSERT_THAT(AreEqual(uint64(17),Storage[0]));ASSERT_THAT(AreEqual(uint64(29),Storage[1]));
    }
    TEST_METHOD(LogicalOrReleasesRightBranchHandlesBeforeJoining){VerifyShortCircuit(true);}
    TEST_METHOD(LogicalAndReleasesRightBranchHandlesBeforeJoining){VerifyShortCircuit(false);}
};
#endif
