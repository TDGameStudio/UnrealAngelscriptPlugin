#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"


namespace VMSourceMemberStorageTestHelpers
{
void CheckInt(const FString& Source, int32 Expected)
{
    FSourceExecutionInput Input(Source);
    asCBuilder Builder(Input.Sources, Input.Options);
    const bool Built = Builder.RunThrough();
    { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
    FSessionEmission Emitted = EmitFromSession(Builder);
    CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
    asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
    REQUIRE(Run != nullptr);
    FNativeEngineOwner Engine;
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot = nullptr;
    CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
    asIScriptContext* Context = Engine.Ptr->CreateContext();
    CHECK(Context->Prepare(Run) == 0);
    const int32 Status = Context->Execute();
    const int32 Result = static_cast<int32>(Context->GetReturnDWord());
    Context->Release();
    Snapshot->Release();
    CHECK(Status == asEXECUTION_FINISHED);
    CHECK(Result == Expected);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceMemberStorage.BooleanMemberWritesPreserveEarlierResults", "[SourceExecution][VMSourceMemberStorage]")
{
    CheckInt(TEXT(R"AS(
class Flags { bool First; bool Second; bool Third; bool Fourth; int Guard = 123456; }
int Run()
{
Flags Value;
Value.Fourth = true;
Value.Third = true;
Value.Second = true;
Value.First = false;
if (Value.Guard != 123456) return -1;
return Value.First == false && Value.Second == true && Value.Third == true && Value.Fourth == true ? 1 : 0;
}
)AS"), 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceMemberStorage.BooleanMemberReadsIgnoreAdjacentTrueValues", "[SourceExecution][VMSourceMemberStorage]")
{
    CheckInt(TEXT(R"AS(
class Flags { bool First; bool Second; bool Third; bool Fourth; int Guard; }
int Run()
{
Flags Value;
Value.First = false;
Value.Second = true;
return Value.First == false ? 1 : 0;
}
)AS"), 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceMemberStorage.ByteAndWordMemberWritesPreserveNeighbors", "[SourceExecution][VMSourceMemberStorage]")
{
    CheckInt(TEXT(R"AS(
class Values { uint8 First; uint8 Second; uint16 Third; int Guard; }
int Run()
{
Values Value;
Value.Guard = 112233;
Value.Third = uint16(50000);
Value.Second = uint8(200);
Value.First = uint8(7);
return int(Value.First) == 7 && int(Value.Second) == 200 && int(Value.Third) == 50000 && Value.Guard == 112233 ? 1 : 0;
}
)AS"), 1);
}
}

