#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_generic.h"


namespace VMSourceNativeReferenceReturnsFileHelpers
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

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferenceReturns.NonHandleReferenceObjectsKeepTheirReturnedAddress", "[SourceExecution][VMSourceNativeReferenceReturns]")
{
	using namespace VMSourceNativeReferenceReturnsFileHelpers;

    FDetachedDefinitionFixture Host;
    asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
    Host.Set = asCDefinitions::Create(Options); Host.Scope = TEXT("native-reference-return-control");
    auto* Type = Host.DefineType(TEXT("Raw"), TEXT("Native"), asOBJ_REF | asOBJ_NOCOUNT);
    REQUIRE(Type != nullptr);
    CHECK(Host.Set->SetNativeLayout(*Type, 16, 8) == asEDefinitionResult::Succeeded);
    asCDataType Reference = asCDataType::CreateType(Type, false); Reference.MakeReference(true);
    auto* Get = Host.DefineFunction(TEXT("GetRaw"), TEXT("Host"), asFUNC_SYSTEM, Reference, {});
    auto* Check = Host.DefineFunction(TEXT("IsExpected"), TEXT(""), asFUNC_SYSTEM, Host.Set->Primitive(ttBool), {}, Type);
    REQUIRE(Get != nullptr); REQUIRE(Check != nullptr);
    CHECK(Host.Set->BindNativeFunction(*Get, asFUNCTION(ReturnNativeReferenceObject), asCALL_GENERIC) == asEDefinitionResult::Succeeded);
    CHECK(Host.Set->BindNativeFunction(*Check, asFUNCTION(CheckNativeReferenceReceiver), asCALL_GENERIC) == asEDefinitionResult::Succeeded);
    CHECK(Host.FinalizeAndFreeze());
    auto Graph = asCDefinitions::AdoptGraph(MoveTemp(Host.Set)); CHECK(bool(Graph));
    FSourceExecutionInput Input(TEXT("bool Run() { return Host::GetRaw().IsExpected(); }"), Host.Context, Graph.Get());
    asCBuilder Builder(Input.Sources, Input.Options);
    const bool Built = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
    auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
    auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr);
    FNativeEngineOwner Engine;
    CHECK(Engine.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot = nullptr;
    CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
    auto* Context = Engine.Ptr->CreateContext();
    CHECK(Context->Prepare(Run) == 0);
    const int32 Status = Context->Execute(); const bool Result = Context->GetReturnByte() != 0;
    Context->Release(); Snapshot->Release();
    CHECK(Status == asEXECUTION_FINISHED); CHECK(Result);
    CHECK(GNativeReferenceReturnStorage[0] == uint64(17));
    CHECK(GNativeReferenceReturnStorage[1] == uint64(29));
}

