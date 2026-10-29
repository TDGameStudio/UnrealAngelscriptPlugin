#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(VMSourceMemberStorage, "Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    void CheckInt(const FString& Source, int32 Expected)
    {
        FSourceExecutionInput Input(Source);
        asCBuilder Builder(Input.Sources, Input.Options);
        const bool Built = Builder.RunThrough();
        ASSERT_THAT(IsTrue(Built, DescribeBuilderFailure(Builder)));
        FSessionEmission Emitted = EmitFromSession(Builder);
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
        asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
        ASSERT_THAT(IsNotNull(Run));
        FNativeEngineOwner Engine;
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        asCExecutableSnapshot* Snapshot = nullptr;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
        asIScriptContext* Context = Engine.Ptr->CreateContext();
        ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
        const int32 Status = Context->Execute();
        const int32 Result = static_cast<int32>(Context->GetReturnDWord());
        Context->Release();
        Snapshot->Release();
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Status));
        ASSERT_THAT(AreEqual(Expected, Result));
    }
public:
    TEST_METHOD(BooleanMemberWritesPreserveEarlierResults)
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

    TEST_METHOD(BooleanMemberReadsIgnoreAdjacentTrueValues)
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

    TEST_METHOD(ByteAndWordMemberWritesPreserveNeighbors)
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
};
#endif
