#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"


namespace VMSourceSuperCallsTestHelpers
{
void VerifyRun(const TCHAR* Source,int32 Expected)
{
    FSourceExecutionInput Input(Source);asCBuilder Builder(Input.Sources,Input.Options);
    const bool Built=Builder.RunThrough();{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }if(!Built)return;
    auto* Run=FindSourceFunction(Builder,"Run");REQUIRE(Run != nullptr);if(!Run)return;
    auto Emitted=EmitFromSession(Builder);CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);if(!Emitted.Image)return;
    FNativeEngineOwner Engine;CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot=nullptr;CHECK(asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot) == asEByteCodeLinkStatus::Succeeded);if(!Snapshot)return;
    auto* Context=Engine.Ptr->CreateContext();REQUIRE(Context != nullptr);if(!Context){Snapshot->Release();return;}
    CHECK(Context->Prepare(Run) == 0);const int32 Status=Context->Execute(),Result=static_cast<int32>(Context->GetReturnDWord());
    if(Status!=asEXECUTION_FINISHED)FAIL_CHECK(Context->GetExceptionString());
    Context->Release();Snapshot->Release();CHECK(Status == asEXECUTION_FINISHED);CHECK(Result == Expected);
}
void VerifyRejected(const TCHAR* Source)
{
    FSourceExecutionInput Input(Source);asCBuilder Builder(Input.Sources,Input.Options);
    CHECK_FALSE(Builder.RunThrough());
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.ImmediateBaseImplementationKeepsReceiverAndReturn", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRun(TEXT("class Base{int Count=0;int Read(int Value){Count+=1;return Value+Count;}} class Child:Base{int Read(int Value){return Super::Read(Value)+10;}} int Run(){Child Value;return Value.Read(30)+Value.Count;}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.ConstSuperMethodForwardsNamedArguments", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRun(TEXT("class Base{int Read(int Value,int Bias) const{return Value+Bias;}} class Child:Base{int Read() const{return Super::Read(Bias:2,Value:40);}} int Run(){Child Value;return Value.Read();}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.ThreeLevelsSelectEachImmediateBaseImplementation", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRun(TEXT("class A{int Read(){return 1;}} class B:A{int Read(){return Super::Read()+10;}} class C:B{int Read(){return Super::Read()+100;}} int Run(){C Value;return Value.Read();}"),111);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.SuperCallBypassesChildOverloadHiding", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRun(TEXT("class Base{int Read(int Value){return Value;}} class Child:Base{int Read(){return Super::Read(42);}} int Run(){Child Value;return Value.Read();}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.SuperCallPrefersTheAuthoredImplementationOverItsWrapper", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRun(TEXT("class Base{int Read(){return 7;}int Read_Implementation(){return 42;}} class Child:Base{int Read(){return Super::Read();}} int Run(){Child Value;return Value.Read();}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.SuperImplementationKeepsNamedArgumentOrder", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRun(TEXT("class Base{int Read(){return 7;}int Read_Implementation(int Value,int Bias){return Value+Bias;}} class Child:Base{int Read(){return Super::Read(Bias:2,Value:40);}} int Run(){Child Value;return Value.Read();}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.IncompatibleImplementationFallsBackToTheBaseName", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRun(TEXT("class Base{int Read(){return 42;}int Read_Implementation(int Value){return Value;}} class Child:Base{int Read(){return Super::Read();}} int Run(){Child Value;return Value.Read();}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.ConstReceiverDoesNotSelectAMutableImplementation", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRun(TEXT("class Base{int Read() const{return 42;}int Read_Implementation(){return 7;}} class Child:Base{int Read() const{return Super::Read();}} int Run(){Child Value;return Value.Read();}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.ConstReceiverRejectsMutableSuperMethod", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRejected(TEXT("class Base{int Read(){return 42;}} class Child:Base{int ReadConst() const{return Super::Read();}} int Run(){Child Value;return Value.ReadConst();}"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceSuperCalls.SuperCallWithoutABaseIsRejected", "[SourceExecution][VMSourceSuperCalls]")
{
    VerifyRejected(TEXT("class Solo{int Read(){return Super::Read();}} int Run(){Solo Value;return Value.Read();}"));
}
}

