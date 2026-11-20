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
	TEST_METHOD(SourceAssignmentAndThisReferenceReturnPreserveTheReceiver)
	{
		CheckInt(TEXT(R"AS(
			struct Item
			{
				int Value;
				Item& opAssign(const Item& Other) { Value = Other.Value + 1; return (this); }
				Item& Self() { return this; }
				const Item& Read() const { return (this); }
			}
			int Run()
			{
				Item Left;
				Item Right;
				Right.Value = 6;
				Left = Right;
				Left.Self().Value += 2;
				return Left.Read().Value;
			}
		)AS"), 9);
	}
	TEST_METHOD(SourceOrderingOperatorsUseSignedComparisonResults)
	{
		CheckInt(TEXT(R"AS(
			struct Item
			{
				int Key;
				int opCmp(const Item& Other) const { return Key - Other.Key; }
			}
			int Run()
			{
				Item Left;
				Item Right;
				Left.Key = 3;
				Right.Key = 5;
				return Left < Right && Left <= Right && Right > Left && Right >= Left
					&& Left <= Left && Left >= Left ? 1 : 0;
			}
		)AS"), 1);
	}
	TEST_METHOD(WideToUnsignedConversionsPreserveLowBits)
	{
		CheckInt(TEXT(R"AS(
			uint ConvertSigned(int64 Value) { return uint(Value); }
			uint ConvertUnsigned(uint64 Value) { return uint(Value); }
			int Run()
			{
				uint WideDefault = 4000000000;
				return WideDefault == 4000000000
					&& ConvertSigned(4000000000) == 4000000000
					&& ConvertSigned(-1) == 0xffffffff
					&& ConvertUnsigned(0x100000007) == 7 ? 1 : 0;
			}
		)AS"), 1);
	}
	TEST_METHOD(NarrowIntegersCompareWithUnsignedLiterals)
	{
		CheckInt(TEXT(R"AS(
			int Run()
			{
				int8 SignedByte = -1;
				int16 SignedWord = -2;
				uint8 Byte = 255;
				uint16 Word = 65535;
				return SignedByte == 0xffffffff && SignedWord == 0xfffffffe
					&& Byte == 0xff && Word == 0xffff ? 1 : 0;
			}
		)AS"), 1);
	}
	TEST_METHOD(PrefixAndPostfixUpdatesKeepDistinctResults)
	{
		CheckInt(TEXT("int Run() { int Value = 7; int Old = Value++; int New = ++Value; int Down = Value--; int Last = --Value; return Value * 10000 + Old * 1000 + New * 100 + Down * 10 + Last; }"), 77997);
	}
	TEST_METHOD(NarrowUpdatesNormalizeAtStorageWidth)
	{
		CheckInt(TEXT("int Run() { uint8 Value = 255; int Old = int(Value++); int After = int(++Value); return Old * 100 + After * 10 + int(Value); }"), 25511);
	}
	TEST_METHOD(WideAndFloatingUpdatesKeepTheirWidth)
	{
		CheckInt(TEXT("int Run() { int64 Wide = 4294967296; int64 Before = Wide++; double Fraction = 9.5; double Old = Fraction--; return int(Wide - Before) * 100 + int(Old * 2.0) + int(Fraction * 2.0); }"), 136);
	}
	TEST_METHOD(MemberUpdatesEvaluateReceiverOnce)
	{
		CheckInt(TEXT("class Box { int Number; int Calls; Box(int Initial) { Number = Initial; Calls = 0; } Box@ Touch() { Calls += 1; return this; } } int Run() { Box Value(7); int Old = Value.Touch().Number++; int New = ++Value.Touch().Number; return Value.Number * 1000 + Old * 100 + New * 10 + Value.Calls; }"), 9792);
	}
	TEST_METHOD(PrefixUpdateRemainsAnLValueForReferenceArguments)
	{
		CheckInt(TEXT("void Set(int&inout Value) { Value = 40; } int Run() { int Value = 7; Set(++Value); return Value; }"), 40);
	}
	TEST_METHOD(SourceIndexReferencesPreserveWritesAndEvaluateTheReceiverOnce)
	{
		CheckInt(TEXT(R"AS(
			struct Item
			{
				int Value;
				int Calls;
				int& opIndex(int Index) { Calls += 1; return Value; }
			}
			void Bump(int&inout Value) { Value += 3; }
			int Run()
			{
				Item Value;
				Value.Value = 4;
				Value.Calls = 0;
				Value[0] = 7;
				Value[0] += 2;
				int Before = Value[0]++;
				Bump(Value[0]);
				return Value.Value * 100 + Value.Calls * 10 + Before;
			}
		)AS"), 1349);
	}
	TEST_METHOD(SourceIndexOperatorsReturnOwnedStructValues)
	{
		CheckInt(TEXT(R"AS(
			struct Payload { int Value; }
			struct Reader
			{
				Payload opIndex(int Index) const { Payload Result; Result.Value = Index + 4; return Result; }
			}
			int Run() { Reader Value; Payload Result = Value[3]; return Result.Value; }
		)AS"), 7);
	}
	TEST_METHOD(SourceIndexStructReferencesKeepTheOriginalStorage)
	{
		CheckInt(TEXT(R"AS(
			struct Payload { int Value; }
			struct Holder
			{
				Payload Part;
				Payload& opIndex(int Index) { return Part; }
			}
			int Run()
			{
				Holder Value;
				Value.Part.Value = 4;
				Value[0].Value += 3;
				Payload Replacement;
				Replacement.Value = 11;
				Value[0] = Replacement;
				return Value.Part.Value;
			}
		)AS"), 11);
	}
	TEST_METHOD(SourceIndexHandleReferencesReadTheOriginalPointerCell)
	{
		CheckInt(TEXT(R"AS(
			class Item
			{
				int Value;
				Item(int Initial) { Value = Initial; }
			}
			class Holder
			{
				Item@ Selected;
				Item@& opIndex(int Index) { return Selected; }
			}
			int Run()
			{
				Holder Owner;
				Item@ First = Item(7);
				Owner.Selected = First;
				Item@ Result = Owner[0];
				return Result.Value;
			}
		)AS"), 7);
	}
};
#endif
