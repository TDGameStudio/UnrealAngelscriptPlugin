#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_generic.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    alignas(8) uint64 GNativeReferenceReturnStorage[2] = {17, 29};
    void ReturnNativeReferenceObject(asIScriptGeneric* Call)
    {
        Call->SetReturnAddress(GNativeReferenceReturnStorage);
    }
    void CheckNativeReferenceReceiver(asIScriptGeneric* Call)
    {
        // Compare identity without dereferencing an incorrectly lowered receiver.
        Call->SetReturnByte(Call->GetObject() == GNativeReferenceReturnStorage ? 1 : 0);
    }
}

TEST_CLASS_WITH_FLAGS(VMSourceNativeReferenceReturns, "Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NonHandleReferenceObjectsKeepTheirReturnedAddress)
    {
        FDetachedDefinitionFixture Host;
        asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
        Host.Set = asCDefinitions::Create(Options); Host.Scope = TEXT("native-reference-return-control");
        auto* Type = Host.DefineType(TEXT("Raw"), TEXT("Native"), asOBJ_REF | asOBJ_NOCOUNT);
        ASSERT_THAT(IsNotNull(Type));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Host.Set->SetNativeLayout(*Type, 16, 8)));
        asCDataType Reference = asCDataType::CreateType(Type, false); Reference.MakeReference(true);
        auto* Get = Host.DefineFunction(TEXT("GetRaw"), TEXT("Host"), asFUNC_SYSTEM, Reference, {});
        auto* Check = Host.DefineFunction(TEXT("IsExpected"), TEXT(""), asFUNC_SYSTEM, Host.Set->Primitive(ttBool), {}, Type);
        ASSERT_THAT(IsNotNull(Get)); ASSERT_THAT(IsNotNull(Check));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Host.Set->BindNativeFunction(*Get, asFUNCTION(ReturnNativeReferenceObject), asCALL_GENERIC)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded, Host.Set->BindNativeFunction(*Check, asFUNCTION(CheckNativeReferenceReceiver), asCALL_GENERIC)));
        ASSERT_THAT(IsTrue(Host.FinalizeAndFreeze()));
        auto Graph = asCDefinitions::AdoptGraph(MoveTemp(Host.Set)); ASSERT_THAT(IsTrue(bool(Graph)));
        FSourceExecutionInput Input(TEXT("bool Run() { return Host::GetRaw().IsExpected(); }"), Host.Context, Graph.Get());
        asCBuilder Builder(Input.Sources, Input.Options);
        const bool Built = Builder.RunThrough(); ASSERT_THAT(IsTrue(Built, DescribeBuilderFailure(Builder)));
        auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
        auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run));
        FNativeEngineOwner Engine;
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Graph)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        asCExecutableSnapshot* Snapshot = nullptr;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
        auto* Context = Engine.Ptr->CreateContext();
        ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
        const int32 Status = Context->Execute(); const bool Result = Context->GetReturnByte() != 0;
        Context->Release(); Snapshot->Release();
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Status)); ASSERT_THAT(IsTrue(Result));
        ASSERT_THAT(AreEqual(uint64(17), GNativeReferenceReturnStorage[0]));
        ASSERT_THAT(AreEqual(uint64(29), GNativeReferenceReturnStorage[1]));
    }
};
#endif
