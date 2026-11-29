#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"


namespace AngelscriptExternalReceiverFile
{
    bool ExecuteRun(asCBuilder& Builder, int32& Value)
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
        else { UNSCOPED_INFO(TCHAR_TO_UTF8(*(FString::Printf(TEXT("ExternalReceiverExecute Prepared=%d State=%d"), Prepared, Executed)))); }
        Context->Release(); if (Snapshot) Snapshot->Release();
        return Executed == asEXECUTION_FINISHED;
    }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExternalReceiver.ImplicitFieldsAndMethodCallsUseTheExplicitReceiver", "[SourceExecution][VMSourceExternalReceiver]")
{
    FSourceExecutionInput Input(TEXT(
        "class Holder { int Value; int Add(int Amount) { Value += Amount; return Value; } } "
        "int Init(Holder& Target) external_implicit_this { Value = 40; return Add(2); } "
        "int Run() { Holder H; return Init(H) * 100 + H.Value; }"));
    asCBuilder Builder(Input.Sources, Input.Options);
    { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
    int32 Value = 0;
    CHECK(AngelscriptExternalReceiverFile::ExecuteRun(Builder, Value));
    CHECK(Value == 4242);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExternalReceiver.LexicalNamesShadowMembersWithoutChangingExplicitThis", "[SourceExecution][VMSourceExternalReceiver]")
{
    FSourceExecutionInput Input(TEXT(
        "class Holder { int Number; } "
        "int Apply(Holder& Target, int Number) external_implicit_this { "
        "this.Number = Number; { int Target = 5; this.Number += Target; } "
        "int Local = 2; return this.Number + Local; } "
        "int Run() { Holder H; return Apply(H, 35) * 100 + H.Number; }"));
    asCBuilder Builder(Input.Sources, Input.Options);
    { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
    int32 Value = 0;
    CHECK(AngelscriptExternalReceiverFile::ExecuteRun(Builder, Value));
    CHECK(Value == 4240);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExternalReceiver.ConstReceiverDoesNotAllowMemberWrites", "[SourceExecution][VMSourceExternalReceiver]")
{
    FSourceExecutionInput Input(TEXT(
        "class Holder { int Number; } "
        "void Apply(const Holder& Target) external_implicit_this { Number = 9; }"));
    asCBuilder Builder(Input.Sources, Input.Options);
    CHECK_FALSE(Builder.RunThrough());
    { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(DescribeBuilderFailure(Builder).Contains(TEXT("modifiable"))); }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExternalReceiver.UnmarkedFreeFunctionDoesNotBorrowAParameterScope", "[SourceExecution][VMSourceExternalReceiver]")
{
    FSourceExecutionInput Input(TEXT(
        "class Holder { int Number; } void Apply(Holder& Target) { Number = 9; }"));
    asCBuilder Builder(Input.Sources, Input.Options);
    CHECK_FALSE(Builder.RunThrough());
    { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(DescribeBuilderFailure(Builder).Contains(TEXT("unresolved-reference:Number"))); }
}

