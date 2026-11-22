#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(VMSourceModuloOverloads, "Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void CheckInt(const FString& Source, int32 Expected, int32 Argument = 0)
	{
		FSourceExecutionInput Input(Source);
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough();
		ASSERT_THAT(IsTrue(bBuilt, DescribeBuilderFailure(Builder)));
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
		if (Run->GetParamCount() > 0) ASSERT_THAT(AreEqual(0, Context->SetArgDWord(0, Argument)));
		const int32 Status = Context->Execute();
		const int32 Result = static_cast<int32>(Context->GetReturnDWord());
		Context->Release();
		Snapshot->Release();
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Status));
		ASSERT_THAT(AreEqual(Expected, Result));
	}
public:
    TEST_METHOD(SourceRemainderCallsTheAuthoredMember)
    { CheckInt(TEXT("struct Item { int Key; int opMod(int Divisor) const { return Key%Divisor; } } int Run() { Item Value; Value.Key=17; return Value%5; }"),2); }
    TEST_METHOD(WideArgumentsAndReturnsRetainTheirWidth)
    { CheckInt(TEXT("struct Item { int64 Key; int64 opMod(int64 Divisor) const { return Key%Divisor; } } int Run() { Item Value; Value.Key=4294967303; return int(Value%int64(4294967296)); }"),7); }
    TEST_METHOD(CompoundRemainderResultIsTheMutableReceiver)
    { CheckInt(TEXT("struct Item { int Key; int Calls; Item& opModAssign(int Divisor) { Key%=Divisor; Calls+=1; return this; } } void Add(Item&inout Value) { Value.Key+=10; } int Run() { Item Value; Value.Key=17; Value.Calls=0; Add(Value%=5); return Value.Key*10+Value.Calls; }"),121); }
    TEST_METHOD(CompoundReceiverIsEvaluatedExactlyOnce)
    { CheckInt(TEXT("struct Item { int Key; Item& opModAssign(int Divisor) { Key%=Divisor; return this; } } struct Box { Item Inner; int Calls; Item& Touch() { Calls+=1; return Inner; } } int Run() { Box Value; Value.Inner.Key=17; Value.Calls=0; Value.Touch()%=5; return Value.Inner.Key*10+Value.Calls; }"),21); }
    TEST_METHOD(SourceValueReturnsKeepBothOperandsIndependent)
    { CheckInt(TEXT("struct Item { int Key; Item opMod(const Item& Other) const { Item Result; Result.Key=Key%Other.Key; return Result; } } int Run() { Item Left; Item Right; Left.Key=17; Right.Key=5; Item Result=Left%Right; Result.Key+=10; return Left.Key*100+Right.Key*10+Result.Key; }"),1762); }
    TEST_METHOD(ConstAndTemporaryCompoundReceiversStayRejected)
    {
        for(const TCHAR* Source : {
            TEXT("struct Item { int Key; Item& opModAssign(int Divisor) { Key%=Divisor; return this; } } int Run(const Item& Value) { Value%=5; return 0; }"),
            TEXT("struct Item { int Key; Item& opModAssign(int Divisor) { Key%=Divisor; return this; } } Item Make() { Item Value; Value.Key=17; return Value; } int Run() { Make()%=5; return 0; }")})
        {
            FSourceExecutionInput Input(Source);
            asCBuilder Builder(Input.Sources,Input.Options);
            ASSERT_THAT(IsFalse(Builder.RunThrough()));
            ASSERT_THAT(IsTrue(DescribeBuilderFailure(Builder).Contains(TEXT("assignment-requires-modifiable-lvalue"))));
        }
    }
};
#endif
