#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(VMSourceCompoundAssignments, "Angelscript.UnitTest.NativeEngine.SourceExecution",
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
	TEST_METHOD(ArithmeticLocalsAndValueParameters)
	{
		CheckInt(TEXT("int Run(int Input) { Input += 3; int Value = Input; Value *= 2; Value -= 4; Value /= 2; Value %= 5; return Value; }"), 2, 11);
	}
	TEST_METHOD(ReferenceParameterWritesCallerStorage)
	{
		CheckInt(TEXT("void Change(int&inout Value) { Value += 5; } int Run() { int Value = 7; Change(Value); return Value; }"), 12);
	}
	TEST_METHOD(GlobalAndAssignmentExpressionKeepTheResult)
	{
		CheckInt(TEXT("int Total; int Run() { Total = 7; int Result = (Total += 5); return Total * 10 + Result; }"), 132);
	}
	TEST_METHOD(WideIntegerAndFloatingPointRetainTheirWidth)
	{
		CheckInt(TEXT("int Run() { int64 Wide = 4294967296; Wide += 7; double Fraction = 9.5; Fraction -= 2.0; return int(Wide - 4294967296) * 10 + int(Fraction * 2.0); }"), 85);
	}
	TEST_METHOD(MemberReceiverIsEvaluatedOnceAfterTheRightOperand)
	{
		CheckInt(TEXT("class Box { int Number; int Calls; Box(int Initial) { Number = Initial; Calls = 0; } Box@ Touch() { Calls = Calls + 1; return this; } } int Run() { Box Left(7); Left.Touch().Number += (Left.Number = 3); return Left.Number * 100 + Left.Calls * 10; }"), 610);
	}
	TEST_METHOD(BitwiseShiftAndPowerAssignmentsUseTheirOperators)
	{
		CheckInt(TEXT("int Run() { int Value = 3; Value **= 3; Value <<= 2; Value >>= 1; Value |= 1; Value &= 15; Value ^= 3; return Value; }"), 4);
	}
	TEST_METHOD(NarrowSignedAndUnsignedLocalsNormalizeAfterAssignment)
	{
		CheckInt(TEXT("int Run() { int8 Small = 126; Small += 3; uint8 Byte = 250; Byte += 10; return int(Small) * 100 + int(Byte); }"), -12696);
	}
};
#endif
