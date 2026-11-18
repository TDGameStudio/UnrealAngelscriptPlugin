#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptExternalReceiverFile
{
    bool ExecuteRun(FAutomationTestBase& Test, asCBuilder& Builder, int32& Value)
    {
        asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
        FSessionEmission Emitted = EmitFromSession(Builder);
        if (!Function || Emitted.Status != asEByteCodeImageStatus::Succeeded || !Emitted.Image.Get()) return false;
        FNativeEngineOwner Engine;
        const asERegistrationResult Registered = RegisterCompiledDefinitions(*Engine.Ptr, Builder);
        if (Registered != asERegistrationResult::Succeeded && Registered != asERegistrationResult::AlreadyRegistered) return false;
        asCExecutableSnapshot* Snapshot = nullptr;
        if (asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded) return false;
        asIScriptContext* Context = Engine.Ptr->CreateContext();
        if (!Context) { if (Snapshot) Snapshot->Release(); return false; }
        const int Prepared = Context->Prepare(Function);
        const int Executed = Prepared == 0 ? Context->Execute() : asEXECUTION_ERROR;
        if (Executed == asEXECUTION_FINISHED) Value = int32(Context->GetReturnDWord());
        else Test.AddInfo(FString::Printf(TEXT("ExternalReceiverExecute Prepared=%d State=%d"), Prepared, Executed));
        Context->Release(); if (Snapshot) Snapshot->Release();
        return Executed == asEXECUTION_FINISHED;
    }
}

TEST_CLASS_WITH_FLAGS(VMSourceExternalReceiver, "Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(ImplicitFieldsAndMethodCallsUseTheExplicitReceiver)
    {
        FSourceExecutionInput Input(TEXT(
            "class Holder { int Value; int Add(int Amount) { Value += Amount; return Value; } } "
            "int Init(Holder& Target) external_implicit_this { Value = 40; return Add(2); } "
            "int Run() { Holder H; return Init(H) * 100 + H.Value; }"));
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(), DescribeBuilderFailure(Builder)));
        int32 Value = 0;
        ASSERT_THAT(IsTrue(AngelscriptExternalReceiverFile::ExecuteRun(*TestRunner, Builder, Value)));
        ASSERT_THAT(AreEqual(4242, Value));
    }

    TEST_METHOD(LexicalNamesShadowMembersWithoutChangingExplicitThis)
    {
        FSourceExecutionInput Input(TEXT(
            "class Holder { int Number; } "
            "int Apply(Holder& Target, int Number) external_implicit_this { "
            "this.Number = Number; { int Target = 5; this.Number += Target; } "
            "int Local = 2; return this.Number + Local; } "
            "int Run() { Holder H; return Apply(H, 35) * 100 + H.Number; }"));
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(), DescribeBuilderFailure(Builder)));
        int32 Value = 0;
        ASSERT_THAT(IsTrue(AngelscriptExternalReceiverFile::ExecuteRun(*TestRunner, Builder, Value)));
        ASSERT_THAT(AreEqual(4240, Value));
    }

    TEST_METHOD(ConstReceiverDoesNotAllowMemberWrites)
    {
        FSourceExecutionInput Input(TEXT(
            "class Holder { int Number; } "
            "void Apply(const Holder& Target) external_implicit_this { Number = 9; }"));
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsFalse(Builder.RunThrough()));
        ASSERT_THAT(IsTrue(DescribeBuilderFailure(Builder).Contains(TEXT("modifiable")), DescribeBuilderFailure(Builder)));
    }

    TEST_METHOD(UnmarkedFreeFunctionDoesNotBorrowAParameterScope)
    {
        FSourceExecutionInput Input(TEXT(
            "class Holder { int Number; } void Apply(Holder& Target) { Number = 9; }"));
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsFalse(Builder.RunThrough()));
        ASSERT_THAT(IsTrue(DescribeBuilderFailure(Builder).Contains(TEXT("unresolved-reference:Number")), DescribeBuilderFailure(Builder)));
    }
};
#endif
