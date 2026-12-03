#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"

namespace VMSourceLanguageFeaturesTests_Private
{
	static int32 CompileAndExecuteInt(const FString& Source, const char* EntryName)
	{
		FSourceExecutionInput Input(Source);
		asCBuilder Builder(Input.Sources, Input.Options);
		{
			INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder)));
			REQUIRE(Builder.RunThrough());
		}

		asCScriptFunction* EntryFn = FindSourceFunction(Builder, EntryName);
		REQUIRE(EntryFn != nullptr);

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);
		REQUIRE(Context->Prepare(EntryFn) == asSUCCESS);
		const int ExecStatus = Context->Execute();
		if (ExecStatus == asEXECUTION_EXCEPTION)
		{
			INFO(Context->GetExceptionString());
		}
		REQUIRE(ExecStatus == asEXECUTION_FINISHED);
		const int32 ReturnVal = static_cast<int32>(Context->GetReturnDWord());
		Context->Release();
		return ReturnVal;
	}
}

namespace AngelscriptCoreTests_SourceExecution_VMSourceLanguageFeaturesTests
{
	using namespace VMSourceLanguageFeaturesTests_Private;

	TEST_CASE("AngelscriptCore.SourceExecution.LanguageFeatures.InterfaceDynamicDispatch", "[SourceExecution][LanguageFeatures]")
	{
		const FString Source = TEXT(
			"interface IShape {\n"
			"    int Area() const;\n"
			"    int Perimeter() const;\n"
			"}\n"
			"class Rect : IShape {\n"
			"    int W;\n"
			"    int H;\n"
			"    Rect(int InW, int InH) { W = InW; H = InH; }\n"
			"    int Area() const { return W * H; }\n"
			"    int Perimeter() const { return 2 * (W + H); }\n"
			"}\n"
			"class Square : IShape {\n"
			"    int Side;\n"
			"    Square(int InSide) { Side = InSide; }\n"
			"    int Area() const { return Side * Side; }\n"
			"    int Perimeter() const { return 4 * Side; }\n"
			"}\n"
			"int ScoreShape(const IShape@ Shape) {\n"
			"    if (Shape == null) return -1;\n"
			"    return Shape.Area() + Shape.Perimeter();\n"
			"}\n"
			"int Run() {\n"
			"    Rect R(3, 4);\n"
			"    Square S(5);\n"
			"    return ScoreShape(R) + ScoreShape(S);\n"
			"}\n");

		// Rect: 12 + 14 = 26; Square: 25 + 20 = 45 -> 71
		CHECK(CompileAndExecuteInt(Source, "Run") == 71);
	}

	TEST_CASE("AngelscriptCore.SourceExecution.LanguageFeatures.MixinCompositionAndChaining", "[SourceExecution][LanguageFeatures]")
	{
		const FString Source = TEXT(
			"struct FAcc {\n"
			"    int Total;\n"
			"}\n"
			"mixin void AddValue(FAcc& Acc, int Delta) {\n"
			"    Acc.Total += Delta;\n"
			"}\n"
			"mixin int DoubledTotal(const FAcc& Acc) {\n"
			"    return Acc.Total * 2;\n"
			"}\n"
			"mixin int AddAndDouble(FAcc& Acc, int Delta) {\n"
			"    Acc.AddValue(Delta);\n"
			"    return Acc.DoubledTotal();\n"
			"}\n"
			"int Run() {\n"
			"    FAcc A;\n"
			"    A.Total = 5;\n"
			"    A.AddValue(7);\n"
			"    return A.AddAndDouble(3);\n"
			"}\n");

		// (5 + 7 + 3) * 2 = 30
		CHECK(CompileAndExecuteInt(Source, "Run") == 30);
	}

	TEST_CASE("AngelscriptCore.SourceExecution.LanguageFeatures.SwitchFallthroughEnumAndLoops", "[SourceExecution][LanguageFeatures]")
	{
		const FString Source = TEXT(
			"enum EStep { StepA = 1, StepB = 2, StepC = 3 }\n"
			"int EvalStep(EStep Step) {\n"
			"    int Score = 0;\n"
			"    switch (Step) {\n"
			"        case EStep::StepA:\n"
			"            Score += 10;\n"
			"            fallthrough;\n"
			"        case EStep::StepB:\n"
			"            Score += 20;\n"
			"            break;\n"
			"        default:\n"
			"            Score += 100;\n"
			"            break;\n"
			"    }\n"
			"    return Score;\n"
			"}\n"
			"int Run() {\n"
			"    int Total = EvalStep(EStep::StepA) + EvalStep(EStep::StepB) + EvalStep(EStep::StepC);\n"
			"    int BitAcc = 1;\n"
			"    int i = 0;\n"
			"    do {\n"
			"        ++i;\n"
			"        if (i == 2) continue;\n"
			"        BitAcc = (BitAcc << 1) | 1;\n"
			"    } while (i < 4);\n"
			"    return Total + (BitAcc > 10 ? BitAcc : 0);\n"
			"}\n");

		// EvalStep: A=30, B=20, C=100 -> Total=150
		// do-while: i=1 -> 3, i=2 -> continue, i=3 -> 7, i=4 -> 15 -> Total + 15 = 165
		CHECK(CompileAndExecuteInt(Source, "Run") == 165);
	}

	TEST_CASE("AngelscriptCore.SourceExecution.LanguageFeatures.CrossModuleInheritanceAndNamespace", "[SourceExecution][LanguageFeatures]")
	{
		// Module A defines a namespace, interface, and base class
		const FString SourceA = TEXT(
			"namespace CoreNS {\n"
			"    interface IProducer { int Produce() const; }\n"
			"    class BaseProducer : IProducer {\n"
			"        int Seed = 10;\n"
			"        int Produce() const { return Seed; }\n"
			"    }\n"
			"}\n");

		TSharedRef<asCTypeContext, ESPMode::ThreadSafe> SharedCtx = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
		FSourceExecutionInput InputA(SourceA, SharedCtx, nullptr);
		InputA.Options.StableScope = TEXT("lang-mod-a");
		asCBuilder BuilderA(InputA.Sources, InputA.Options);
		{
			INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(BuilderA)));
			REQUIRE(BuilderA.RunThrough());
		}

		// Module B depends on Module A, extends BaseProducer, and invokes via IProducer
		const FString SourceB = TEXT(
			"class ChildProducer : CoreNS::BaseProducer {\n"
			"    int Bonus = 7;\n"
			"    int Produce() const { return Seed * 2 + Bonus; }\n"
			"}\n"
			"int RunCrossModule() {\n"
			"    ChildProducer C;\n"
			"    const CoreNS::IProducer@ Iface = C;\n"
			"    return Iface.Produce();\n"
			"}\n");

		TArray<TTuple<FString, FString>> SourcesB;
		SourcesB.Emplace(TEXT("ModuleB.as"), SourceB);
		FSourceExecutionInput InputB(MoveTemp(SourcesB), SharedCtx, BuilderA.GetDefinitions());
		InputB.Options.StableScope = TEXT("lang-mod-b");
		asCBuilder BuilderB(InputB.Sources, InputB.Options);
		{
			INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(BuilderB)));
			REQUIRE(BuilderB.RunThrough());
		}

		asCScriptFunction* RunFn = FindSourceFunction(BuilderB, "RunCrossModule");
		REQUIRE(RunFn != nullptr);

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, BuilderA, true) == asERegistrationResult::Succeeded);
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, BuilderB, true) == asERegistrationResult::Succeeded);

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);
		REQUIRE(Context->Prepare(RunFn) == asSUCCESS);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		// 10 * 2 + 7 = 27
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == 27);
		Context->Release();
	}
}
