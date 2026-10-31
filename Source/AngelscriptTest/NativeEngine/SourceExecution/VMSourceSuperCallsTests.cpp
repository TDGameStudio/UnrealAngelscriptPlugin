#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(VMSourceSuperCalls,"Angelscript.UnitTest.NativeEngine.SourceExecution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    void VerifyRun(const TCHAR* Source,int32 Expected)
    {
        FSourceExecutionInput Input(Source);asCBuilder Builder(Input.Sources,Input.Options);
        const bool Built=Builder.RunThrough();ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(Builder)));if(!Built)return;
        auto* Run=FindSourceFunction(Builder,"Run");ASSERT_THAT(IsNotNull(Run));if(!Run)return;
        auto Emitted=EmitFromSession(Builder);ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,Emitted.Status));if(!Emitted.Image)return;
        FNativeEngineOwner Engine;ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,RegisterCompiledDefinitions(*Engine.Ptr,Builder)));
        asCExecutableSnapshot* Snapshot=nullptr;ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded,asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot)));if(!Snapshot)return;
        auto* Context=Engine.Ptr->CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context){Snapshot->Release();return;}
        ASSERT_THAT(AreEqual(0,Context->Prepare(Run)));const int32 Status=Context->Execute(),Result=static_cast<int32>(Context->GetReturnDWord());
        if(Status!=asEXECUTION_FINISHED)TestRunner->AddError(UTF8_TO_TCHAR(Context->GetExceptionString()));
        Context->Release();Snapshot->Release();ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Status));ASSERT_THAT(AreEqual(Expected,Result));
    }
    void VerifyRejected(const TCHAR* Source)
    {
        FSourceExecutionInput Input(Source);asCBuilder Builder(Input.Sources,Input.Options);
        ASSERT_THAT(IsFalse(Builder.RunThrough()));
    }
    TEST_METHOD(ImmediateBaseImplementationKeepsReceiverAndReturn)
    {
        VerifyRun(TEXT("class Base{int Count=0;int Read(int Value){Count+=1;return Value+Count;}} class Child:Base{int Read(int Value){return Super::Read(Value)+10;}} int Run(){Child Value;return Value.Read(30)+Value.Count;}"),42);
    }
    TEST_METHOD(ConstSuperMethodForwardsNamedArguments)
    {
        VerifyRun(TEXT("class Base{int Read(int Value,int Bias) const{return Value+Bias;}} class Child:Base{int Read() const{return Super::Read(Bias:2,Value:40);}} int Run(){Child Value;return Value.Read();}"),42);
    }
    TEST_METHOD(ThreeLevelsSelectEachImmediateBaseImplementation)
    {
        VerifyRun(TEXT("class A{int Read(){return 1;}} class B:A{int Read(){return Super::Read()+10;}} class C:B{int Read(){return Super::Read()+100;}} int Run(){C Value;return Value.Read();}"),111);
    }
    TEST_METHOD(SuperCallBypassesChildOverloadHiding)
    {
        VerifyRun(TEXT("class Base{int Read(int Value){return Value;}} class Child:Base{int Read(){return Super::Read(42);}} int Run(){Child Value;return Value.Read();}"),42);
    }
    TEST_METHOD(SuperCallPrefersTheAuthoredImplementationOverItsWrapper)
    {
        VerifyRun(TEXT("class Base{int Read(){return 7;}int Read_Implementation(){return 42;}} class Child:Base{int Read(){return Super::Read();}} int Run(){Child Value;return Value.Read();}"),42);
    }
    TEST_METHOD(SuperImplementationKeepsNamedArgumentOrder)
    {
        VerifyRun(TEXT("class Base{int Read(){return 7;}int Read_Implementation(int Value,int Bias){return Value+Bias;}} class Child:Base{int Read(){return Super::Read(Bias:2,Value:40);}} int Run(){Child Value;return Value.Read();}"),42);
    }
    TEST_METHOD(IncompatibleImplementationFallsBackToTheBaseName)
    {
        VerifyRun(TEXT("class Base{int Read(){return 42;}int Read_Implementation(int Value){return Value;}} class Child:Base{int Read(){return Super::Read();}} int Run(){Child Value;return Value.Read();}"),42);
    }
    TEST_METHOD(ConstReceiverDoesNotSelectAMutableImplementation)
    {
        VerifyRun(TEXT("class Base{int Read() const{return 42;}int Read_Implementation(){return 7;}} class Child:Base{int Read() const{return Super::Read();}} int Run(){Child Value;return Value.Read();}"),42);
    }
    TEST_METHOD(ConstReceiverRejectsMutableSuperMethod)
    {
        VerifyRejected(TEXT("class Base{int Read(){return 42;}} class Child:Base{int ReadConst() const{return Super::Read();}} int Run(){Child Value;return Value.ReadConst();}"));
    }
    TEST_METHOD(SuperCallWithoutABaseIsRejected)
    {
        VerifyRejected(TEXT("class Solo{int Read(){return Super::Read();}} int Run(){Solo Value;return Value.Read();}"));
    }
};
#endif
