#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using LinearColorFunctionCoverage = FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0;

	static asIScriptModule* CompileLinearColorModule(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		return Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)
			? Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name)) : nullptr;
	}

	static UClass* CompileLinearColorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Class)
	{
		FCompileObservation Observation;
		const FName Name(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(Name, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Class) : nullptr;
	}

	static bool DispatchLinearColorBeginPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Resolve the actor Runtime"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	void FunctionParametersValue()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FLinearColor AcceptColor(FLinearColor c)
		{
			return c * 2.0;
		}

		FLinearColor BlendColors(FLinearColor a, FLinearColor b)
		{
			return a * 0.5 + b * 0.5;
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorModule(GlobalRuntime, TEXT("ASCovFLinearColorFunc_ParamValue"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FLinearColor source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor AcceptColor(FLinearColor)"));
			FLinearColor Input = FLinearColor(0.2f, 0.3f, 0.4f, 0.5f);
			Invoker.AddArgStruct(Input);
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FLinearColor value parameter"), Result.Equals(FLinearColor(0.4f, 0.6f, 0.8f, 1.0f), 0.001f));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor BlendColors(FLinearColor, FLinearColor)"));
			FLinearColor A = FLinearColor::Red;
			FLinearColor B = FLinearColor::Blue;
			Invoker.AddArgStruct(A).AddArgStruct(B);
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("two FLinearColor value parameters"), Result.R > 0.4f && Result.B > 0.4f);
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &in (const reference).
	// -------------------------------------------------------------------------
	void FunctionParametersIn()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		float AcceptColorIn(FLinearColor&in c)
		{
			return c.GetLuminance();
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorModule(GlobalRuntime, TEXT("ASCovFLinearColorFunc_ParamIn"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FLinearColor source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float AcceptColorIn(FLinearColor&in)"));
			FLinearColor Input = FLinearColor::White;
			Invoker.AddArgRef(Input);
			const double Result = Invoker.CallAndReturn<double>(0.0);
			TestRunner->TestTrue(TEXT("FLinearColor &in parameter"), Result > 0.9);
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &out (output parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersOut()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		void WriteColor(FLinearColor&out c)
		{
			c = FLinearColor(0.25, 0.5, 0.75, 1.0);
		}

		void WriteMultipleColors(FLinearColor&out a, FLinearColor&out b)
		{
			a = FLinearColor::Red;
			b = FLinearColor::Green;
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorModule(GlobalRuntime, TEXT("ASCovFLinearColorFunc_ParamOut"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FLinearColor source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteColor(FLinearColor&out)"));
			FLinearColor OutValue = FLinearColor::Black;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("WriteColor should execute")));
			TestRunner->TestTrue(TEXT("FLinearColor &out parameter"), OutValue.Equals(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f), 0.001f));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteMultipleColors(FLinearColor&out, FLinearColor&out)"));
			FLinearColor OutA = FLinearColor::Black, OutB = FLinearColor::Black;
			Invoker.AddArgRef(OutA).AddArgRef(OutB);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("WriteMultipleColors should execute")));
			TestRunner->TestEqual(TEXT("multiple &out parameter A"), OutA, FLinearColor::Red);
			TestRunner->TestEqual(TEXT("multiple &out parameter B"), OutB, FLinearColor::Green);
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &inout (read-write parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersInOut()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		void BrightenColor(FLinearColor&inout c, float amount)
		{
			c = c * amount;
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorModule(GlobalRuntime, TEXT("ASCovFLinearColorFunc_ParamInOut"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FLinearColor source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void BrightenColor(FLinearColor&inout, float)"));
			FLinearColor Value = FLinearColor(0.5f, 0.5f, 0.5f, 1.0f);
			Invoker.AddArgRef(Value).AddArg(2.0);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("BrightenColor should execute")));
			TestRunner->TestTrue(TEXT("FLinearColor &inout parameter brightens color"), Value.Equals(FLinearColor(1.0f, 1.0f, 1.0f, 2.0f), 0.001f));
		}
	}

	// -------------------------------------------------------------------------
	// Function return values.
	// -------------------------------------------------------------------------
	void FunctionReturnValues()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FLinearColor ReturnWhite()
		{
			return FLinearColor::White;
		}

		FLinearColor ReturnCustomColor()
		{
			return FLinearColor(0.3, 0.6, 0.9, 1.0);
		}

		FLinearColor ReturnComputedColor()
		{
			FLinearColor a = FLinearColor::Red;
			FLinearColor b = FLinearColor::Blue;
			return a * 0.5 + b * 0.5;
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorModule(GlobalRuntime, TEXT("ASCovFLinearColorFunc_Return"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FLinearColor source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor ReturnWhite()"));
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FLinearColor return White"), Result, FLinearColor::White);
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor ReturnCustomColor()"));
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FLinearColor return custom"), Result.Equals(FLinearColor(0.3f, 0.6f, 0.9f, 1.0f), 0.001f));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor ReturnComputedColor()"));
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FLinearColor return computed"), Result.R > 0.4f && Result.B > 0.4f);
		}
	}

	void FunctionArrayAndConversionRoundTrip()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		TArray<FLinearColor> MakeColorArray()
		{
			TArray<FLinearColor> Values;
			Values.Add(FLinearColor::Red);
			Values.Add(FLinearColor(0.25, 0.5, 0.75, 1.0));
			FLinearColor Blue = FLinearColor::Blue;
			Values.Add(Blue.GetClamped());
			return Values;
		}

		FLinearColor SumColorArray(const TArray<FLinearColor>&in Values)
		{
			FLinearColor Total = FLinearColor::Transparent;
			for (int Index = 0; Index < Values.Num(); ++Index)
			{
				Total += Values[Index];
			}
			return Total;
		}

		int ValidateArrayReturn()
		{
			TArray<FLinearColor> Values = MakeColorArray();
			return Values.Num() == 3
				&& Values[0] == FLinearColor::Red
				&& Values[1].Equals(FLinearColor(0.25, 0.5, 0.75, 1.0), 0.001)
				&& Values[2] == FLinearColor::Blue
				? 1 : 0;
		}

		int ValidateArrayInput()
		{
			TArray<FLinearColor> Values;
			Values.Add(FLinearColor(0.1, 0.2, 0.3, 0.4));
			Values.Add(FLinearColor(0.2, 0.3, 0.4, 0.5));
			FLinearColor Sum = SumColorArray(Values);
			return Sum.Equals(FLinearColor(0.3, 0.5, 0.7, 0.9), 0.001) ? 1 : 0;
		}

		FLinearColor ReturnFromFColor(FColor Packed)
		{
			return FLinearColor(Packed);
		}

		FLinearColor ReturnReinterpretedFColor(FColor Packed)
		{
			return Packed.ReinterpretAsLinear();
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorModule(GlobalRuntime, TEXT("ASCovFLinearColorFunc_ArrayConversion"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FLinearColor source publishes a module")));
		if (!Module) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FLinearColor array/conversion function module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("int ValidateArrayReturn()"));
			const int32 Result = Invoker.CallAndReturn<int32>(0);
			ASSERT_THAT(AreEqual(1, Result, TEXT("TArray<FLinearColor> return should preserve values inside AS")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("int ValidateArrayInput()"));
			const int32 Result = Invoker.CallAndReturn<int32>(0);
			ASSERT_THAT(AreEqual(1, Result, TEXT("const TArray<FLinearColor>&in should pass values inside AS")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor ReturnFromFColor(FColor)"));
			FColor Packed(255, 0, 0, 255);
			Invoker.AddArgStruct(Packed);
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("FLinearColor(FColor) function return should execute")));
			ASSERT_THAT(IsTrue(Result.R > 0.99f && Result.G < 0.01f && Result.B < 0.01f && Result.A > 0.99f, TEXT("FLinearColor(FColor) function should convert red")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor ReturnReinterpretedFColor(FColor)"));
			FColor Packed(0, 255, 0, 255);
			Invoker.AddArgStruct(Packed);
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("FColor.ReinterpretAsLinear function return should execute")));
			ASSERT_THAT(IsTrue(Result.G > 0.99f && Result.R < 0.01f && Result.B < 0.01f && Result.A > 0.99f, TEXT("FColor.ReinterpretAsLinear function should convert green")));
		}
	}

	// -------------------------------------------------------------------------
	// Function default parameters.
	// -------------------------------------------------------------------------
	void FunctionDefaultParameters()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FLinearColor BlendWithDefault(FLinearColor a, FLinearColor b = FLinearColor::Black)
		{
			return a * 0.5 + b * 0.5;
		}

		FLinearColor BlendWithImplicitDefault(FLinearColor a)
		{
			return BlendWithDefault(a);
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorModule(GlobalRuntime, TEXT("ASCovFLinearColorFunc_Default"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FLinearColor source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor BlendWithDefault(FLinearColor, FLinearColor)"));
			FLinearColor Arg1 = FLinearColor::Red;
			FLinearColor Arg2 = FLinearColor::Blue;
			Invoker.AddArgStruct(Arg1).AddArgStruct(Arg2);
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("default parameter when explicitly provided"), Result.R > 0.4f && Result.B > 0.4f);
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor BlendWithImplicitDefault(FLinearColor)"));
			FLinearColor Arg1 = FLinearColor::White;
			Invoker.AddArgStruct(Arg1);
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("default parameter used (blends with black)"), Result.R > 0.4f && Result.R < 0.6f);
		}
	}

	// -------------------------------------------------------------------------
	// UFUNCTION parameter and return values.
	// -------------------------------------------------------------------------
	void UFunctionParametersAndReturn()
	{
		FRuntimeLiteralFixture ActorRuntime(*TestRunner);
		const FString ActorSource = TEXT(R"AS(
			UCLASS()
			class ACoverageFLinearColorFunctionActor : AActor
			{
				UFUNCTION()
				FLinearColor MixColors(FLinearColor a, FLinearColor b)
				{
					return a * 0.5 + b * 0.5;
				}

				UFUNCTION()
				float GetColorLuminance(FLinearColor c)
				{
					return c.GetLuminance();
				}

				UFUNCTION()
				void WriteOut(FLinearColor&out result)
				{
					result = FLinearColor::Yellow;
				}

				UFUNCTION()
				FLinearColor ClampInput(FLinearColor color)
				{
					FLinearColor MutableColor = color;
					return MutableColor.GetClamped(0.0, 1.0);
				}

				UFUNCTION()
				FLinearColor ConvertPacked(FColor color)
				{
					return FLinearColor(color);
				}
			}
			)AS");
		UClass* ScriptClass = CompileLinearColorClass(ActorRuntime, TEXT("ASCoverageFLinearColorFunctionUFUNCTION.as"), ActorSource, TEXT("ACoverageFLinearColorFunctionActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FLinearColor-function UFUNCTION actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FLinearColor-function UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DispatchLinearColorBeginPlay(ActorRuntime, *Actor)));

		// UFUNCTION with FLinearColor parameters and return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MixColors"));
			Invoker.AddParam(FLinearColor::Red);
			Invoker.AddParam(FLinearColor::Blue);
			const FLinearColor Result = Invoker.CallAndReturn<FLinearColor>(FLinearColor::Black);
			ASSERT_THAT(IsTrue(Result.R > 0.4f && Result.B > 0.4f, TEXT("UFUNCTION FLinearColor parameters and return")));
		}

		// UFUNCTION with FLinearColor parameter and float return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("GetColorLuminance"));
			Invoker.AddParam(FLinearColor::White);
			const double Result = Invoker.CallAndReturn<double>();
			ASSERT_THAT(IsTrue(Result > 0.9, TEXT("UFUNCTION FLinearColor to float")));
		}

		// UFUNCTION with &out parameter
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteOut"));
			FLinearColor OutValue = FLinearColor::Black;
			Invoker.AddParam(FLinearColor::Black);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("WriteOut should execute")));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, OutValue), TEXT("WriteOut should expose FLinearColor out value after call")));
			ASSERT_THAT(IsTrue(OutValue.Equals(FLinearColor::Yellow, 0.001f), TEXT("UFUNCTION FLinearColor &out parameter")));
		}

		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("ClampInput"));
			Invoker.AddParam(FLinearColor(-0.25f, 0.5f, 1.5f, 2.0f));
			const FLinearColor Result = Invoker.CallAndReturn<FLinearColor>(FLinearColor::Black);
			ASSERT_THAT(IsTrue(Result.Equals(FLinearColor(0.0f, 0.5f, 1.0f, 1.0f), 0.001f), TEXT("UFUNCTION should return clamped FLinearColor")));
		}

		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("ConvertPacked"));
			Invoker.AddParam(FColor(255, 0, 0, 255));
			const FLinearColor Result = Invoker.CallAndReturn<FLinearColor>(FLinearColor::Black);
			ASSERT_THAT(IsTrue(Result.R > 0.99f && Result.G < 0.01f && Result.B < 0.01f && Result.A > 0.99f, TEXT("UFUNCTION should return FLinearColor converted from FColor")));
		}
	}
};

TEST_CASE("AngelscriptBind.Game.LinearColorFunctionCoverage.FunctionParametersValue", "[Game][LinearColorFunctionCoverage]")
{
	FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersValue();
}
TEST_CASE("AngelscriptBind.Game.LinearColorFunctionCoverage.FunctionParametersIn", "[Game][LinearColorFunctionCoverage]")
{
	FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersIn();
}
TEST_CASE("AngelscriptBind.Game.LinearColorFunctionCoverage.FunctionParametersOut", "[Game][LinearColorFunctionCoverage]")
{
	FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersOut();
}
TEST_CASE("AngelscriptBind.Game.LinearColorFunctionCoverage.FunctionParametersInOut", "[Game][LinearColorFunctionCoverage]")
{
	FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersInOut();
}
TEST_CASE("AngelscriptBind.Game.LinearColorFunctionCoverage.FunctionReturnValues", "[Game][LinearColorFunctionCoverage]")
{
	FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionReturnValues();
}
TEST_CASE("AngelscriptBind.Game.LinearColorFunctionCoverage.FunctionArrayAndConversionRoundTrip", "[Game][LinearColorFunctionCoverage]")
{
	FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionArrayAndConversionRoundTrip();
}
TEST_CASE("AngelscriptBind.Game.LinearColorFunctionCoverage.FunctionDefaultParameters", "[Game][LinearColorFunctionCoverage]")
{
	FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionDefaultParameters();
}
TEST_CASE("AngelscriptBind.Game.LinearColorFunctionCoverage.UFunctionParametersAndReturn", "[Game][LinearColorFunctionCoverage]")
{
	FBindFixture_RuntimeLinearColorFunctionCoverageTests_LinearColorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.UFunctionParametersAndReturn();
}


#endif
