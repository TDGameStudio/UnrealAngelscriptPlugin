#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using RotatorFunctionCoverage = FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0;

	static asIScriptModule* CompileRotatorModule(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		return Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)
			? Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name)) : nullptr;
	}

	static UClass* CompileRotatorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Class)
	{
		FCompileObservation Observation;
		const FName Name(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(Name, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Class) : nullptr;
	}

	static bool DispatchRotatorBeginPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Resolve the actor Runtime"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	template<typename T>
	static bool GetStructByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, T& Out)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Struct = FindTypedBoundProperty<T>(Field);
		if (!Test.TestNotNull(Path, Struct)) return false;
		Struct->CopyCompleteValue(&Out, Value);
		return true;
	}

	void FunctionParametersValue()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FRotator AcceptRotator(FRotator r)
		{
			return r * 2.0;
		}

		FRotator AcceptTwoRotators(FRotator a, FRotator b)
		{
			return a + b;
		}
		)AS");
		asIScriptModule* Module = CompileRotatorModule(GlobalRuntime, TEXT("ASCovFRotatorFunc_ParamValue"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FRotator source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator AcceptRotator(FRotator)"));
			FRotator Input = FRotator(10, 20, 30);
			Invoker.AddArgStruct(Input);
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FRotator value parameter"), Result, FRotator(20, 40, 60));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator AcceptTwoRotators(FRotator, FRotator)"));
			FRotator A = FRotator(10, 20, 30);
			FRotator B = FRotator(5, 10, 15);
			Invoker.AddArgStruct(A).AddArgStruct(B);
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("two FRotator value parameters"), Result, FRotator(15, 30, 45));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &in (const reference).
	// -------------------------------------------------------------------------
	void FunctionParametersIn()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FVector AcceptRotatorIn(FRotator&in r)
		{
			return r.Vector();
		}
		)AS");
		asIScriptModule* Module = CompileRotatorModule(GlobalRuntime, TEXT("ASCovFRotatorFunc_ParamIn"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FRotator source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector AcceptRotatorIn(FRotator&in)"));
			FRotator Input = FRotator(0, 90, 0);
			Invoker.AddArgRef(Input);
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FRotator &in parameter"), Result.Equals(FRotator(0, 90, 0).Vector(), 0.001));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &out (output parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersOut()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		void WriteRotator(FRotator&out r)
		{
			r = FRotator(45, 90, 180);
		}

		void WriteMultipleRotators(FRotator&out a, FRotator&out b)
		{
			a = FRotator::ZeroRotator;
			b = FRotator(10, 20, 30);
		}
		)AS");
		asIScriptModule* Module = CompileRotatorModule(GlobalRuntime, TEXT("ASCovFRotatorFunc_ParamOut"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FRotator source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteRotator(FRotator&out)"));
			FRotator OutValue = FRotator::ZeroRotator;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestEqual(TEXT("FRotator &out parameter"), OutValue, FRotator(45, 90, 180));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteMultipleRotators(FRotator&out, FRotator&out)"));
			FRotator OutA = FRotator::ZeroRotator, OutB = FRotator::ZeroRotator;
			Invoker.AddArgRef(OutA).AddArgRef(OutB);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestEqual(TEXT("multiple &out parameter A"), OutA, FRotator::ZeroRotator);
			TestRunner->TestEqual(TEXT("multiple &out parameter B"), OutB, FRotator(10, 20, 30));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &inout (read-write parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersInOut()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		void ScaleRotator(FRotator&inout r, float scale)
		{
			r = r * scale;
		}
		)AS");
		asIScriptModule* Module = CompileRotatorModule(GlobalRuntime, TEXT("ASCovFRotatorFunc_ParamInOut"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FRotator source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void ScaleRotator(FRotator&inout, float)"));
			FRotator Value = FRotator(10, 20, 30);
			Invoker.AddArgRef(Value).AddArg(2.0);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestEqual(TEXT("FRotator &inout parameter scales rotator"), Value, FRotator(20, 40, 60));
		}
	}

	// -------------------------------------------------------------------------
	// Function return values.
	// -------------------------------------------------------------------------
	void FunctionReturnValues()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FRotator ReturnZeroRotator()
		{
			return FRotator::ZeroRotator;
		}

		FRotator ReturnCustomRotator()
		{
			return FRotator(45, 90, 135);
		}

		FRotator ReturnComputedRotator()
		{
			FRotator a = FRotator(10, 20, 30);
			FRotator b = FRotator(5, 10, 15);
			return a + b;
		}
		)AS");
		asIScriptModule* Module = CompileRotatorModule(GlobalRuntime, TEXT("ASCovFRotatorFunc_Return"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FRotator source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator ReturnZeroRotator()"));
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FRotator return ZeroRotator"), Result, FRotator::ZeroRotator);
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator ReturnCustomRotator()"));
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FRotator return custom"), Result, FRotator(45, 90, 135));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator ReturnComputedRotator()"));
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FRotator return computed"), Result, FRotator(15, 30, 45));
		}
	}

	// -------------------------------------------------------------------------
	// Function default parameters.
	// -------------------------------------------------------------------------
	void FunctionDefaultParameters()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FRotator AddWithDefault(FRotator a, FRotator b = FRotator::ZeroRotator)
		{
			return a + b;
		}

		FRotator AddWithImplicitDefault(FRotator a)
		{
			return AddWithDefault(a);
		}
		)AS");
		asIScriptModule* Module = CompileRotatorModule(GlobalRuntime, TEXT("ASCovFRotatorFunc_Default"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FRotator source publishes a module")));
		if (!Module) return;

		// Call with all arguments
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator AddWithDefault(FRotator, FRotator)"));
			FRotator Arg1 = FRotator(10, 20, 30);
			FRotator Arg2 = FRotator(5, 10, 15);
			Invoker.AddArgStruct(Arg1).AddArgStruct(Arg2);
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("default parameter when explicitly provided"), Result, FRotator(15, 30, 45));
		}

		// Call with default (omit second argument)
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator AddWithImplicitDefault(FRotator)"));
			FRotator Arg1 = FRotator(10, 20, 30);
			Invoker.AddArgStruct(Arg1);
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("default parameter used"), Result, FRotator(10, 20, 30));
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
			class ACoverageFRotatorFunctionActor : AActor
			{
				UFUNCTION()
				FRotator AddRotators(FRotator a, FRotator b)
				{
					return a + b;
				}

				UFUNCTION()
				FVector RotatorToVector(FRotator r)
				{
					return r.Vector();
				}

				UFUNCTION()
				void WriteOut(FRotator&out result)
				{
					result = FRotator(30, 60, 90);
				}
			}
			)AS");
		UClass* ScriptClass = CompileRotatorClass(ActorRuntime, TEXT("ASCoverageFRotatorFunctionUFUNCTION.as"), ActorSource, TEXT("ACoverageFRotatorFunctionActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FRotator-function UFUNCTION actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FRotator-function UFUNCTION actor should spawn")));
		ASSERT_THAT(IsTrue(DispatchRotatorBeginPlay(ActorRuntime, *Actor)));

		// UFUNCTION with FRotator parameters and return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AddRotators"));
			Invoker.AddParam(FRotator(10, 20, 30));
			Invoker.AddParam(FRotator(5, 10, 15));
			const FRotator Result = Invoker.CallAndReturn<FRotator>(FRotator::ZeroRotator);
			TestRunner->TestEqual(TEXT("UFUNCTION FRotator parameters and return"), Result, FRotator(15, 30, 45));
		}

		// UFUNCTION with FRotator parameter and FVector return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("RotatorToVector"));
			Invoker.AddParam(FRotator(0, 90, 0));
			const FVector Result = Invoker.CallAndReturn<FVector>(FVector::ZeroVector);
			TestRunner->TestTrue(TEXT("UFUNCTION FRotator to FVector"), Result.Equals(FRotator(0, 90, 0).Vector(), 0.001));
		}

		// UFUNCTION with &out parameter
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteOut"));
			FRotator OutValue = FRotator::ZeroRotator;
			Invoker.AddParam(FRotator::ZeroRotator);
			ASSERT_THAT(IsTrue(Invoker.Call()));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, OutValue)));
			TestRunner->TestEqual(TEXT("UFUNCTION FRotator &out parameter"), OutValue, FRotator(30, 60, 90));
		}
	}

	void FunctionConstArrayAndStoredMemberRoundTrip()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		TArray<FRotator> MakeRotatorArray()
		{
			TArray<FRotator> Values;
			Values.Add(FRotator::ZeroRotator);
			Values.Add(FRotator(0, 90, 0));
			Values.Add(FRotator(10, 20, 30).GetNormalized());
			return Values;
		}

		FRotator SumRotatorArray(const TArray<FRotator>&in Values)
		{
			FRotator Total = FRotator::ZeroRotator;
			for (int Index = 0; Index < Values.Num(); ++Index)
			{
				Total += Values[Index];
			}
			return Total;
		}

		int ValidateArrayReturn()
		{
			TArray<FRotator> Values = MakeRotatorArray();
			return Values.Num() == 3
				&& Values[0].Equals(FRotator::ZeroRotator, 0.001)
				&& Values[1].Equals(FRotator(0, 90, 0), 0.001)
				&& Values[2].Equals(FRotator(10, 20, 30), 0.001)
				? 1 : 0;
		}

		int ValidateArrayInput()
		{
			TArray<FRotator> Values;
			Values.Add(FRotator(1, 2, 3));
			Values.Add(FRotator(4, 5, 6));
			return SumRotatorArray(Values).Equals(FRotator(5, 7, 9), 0.001) ? 1 : 0;
		}

		FRotator ReadConstRotator(const FRotator&in Value)
		{
			return Value.GetInverse();
		}
		)AS");
		asIScriptModule* Module = CompileRotatorModule(GlobalRuntime, TEXT("ASCovFRotatorFunc_ArrayGlobal"), GlobalSource);
		if (TestRunner->TestNotNull(TEXT("FRotator array global function module should compile"), Module))
		{
			{
				FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("int ValidateArrayReturn()"));
				ASSERT_THAT(AreEqual(1, Invoker.CallAndReturn<int32>(0), TEXT("TArray<FRotator> return should preserve values inside AS")));
			}
			{
				FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("int ValidateArrayInput()"));
				ASSERT_THAT(AreEqual(1, Invoker.CallAndReturn<int32>(0), TEXT("const TArray<FRotator>&in should pass values inside AS")));
			}
			{
				FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator ReadConstRotator(const FRotator&in)"));
				FRotator Input(0, 90, 0);
				Invoker.AddArgRef(Input);
				FRotator Result = FRotator::ZeroRotator;
				ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("const FRotator&in global function should execute")));
				ASSERT_THAT(IsTrue(Result.Equals(Input.GetInverse(), 0.001), TEXT("const FRotator&in global function should read input without mutation")));
				ASSERT_THAT(IsTrue(Input.Equals(FRotator(0, 90, 0), 0.001), TEXT("const FRotator&in global function should leave caller value unchanged")));
			}
		}

		FRuntimeLiteralFixture ActorRuntime(*TestRunner);
		const FString ActorSource = TEXT(R"AS(
			UCLASS()
			class ACoverageFRotatorFunctionArrayActor : AActor
			{
				UPROPERTY()
				FRotator StoredRotator;

				UPROPERTY()
				TArray<FRotator> StoredRotators;

				UPROPERTY()
				int LastArrayCount = 0;

				UFUNCTION()
				FRotator StoreAndReturn(FRotator Value)
				{
					StoredRotator = Value;
					return StoredRotator.GetInverse();
				}

				UFUNCTION()
				int AcceptRotatorArray(const TArray<FRotator>&in Values)
				{
					LastArrayCount = Values.Num();
					StoredRotator = FRotator::ZeroRotator;
					for (FRotator Value : Values)
					{
						StoredRotator += Value;
					}
					return LastArrayCount;
				}

				UFUNCTION()
				TArray<FRotator> MakeRotatorArray(FRotator First, FRotator Second)
				{
					TArray<FRotator> Result;
					Result.Add(First);
					Result.Add(Second);
					StoredRotators = Result;
					return Result;
				}

				UFUNCTION()
				void FillOutRotatorArray(TArray<FRotator>&out Result)
				{
					Result.Add(FRotator::ZeroRotator);
					Result.Add(FRotator(30, 60, 90));
					StoredRotators = Result;
				}
			}
			)AS");
		UClass* ScriptClass = CompileRotatorClass(ActorRuntime, TEXT("ASCoverageFRotatorFunctionArrayUFUNCTION.as"), ActorSource, TEXT("ACoverageFRotatorFunctionArrayActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FRotator array UFUNCTION actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FRotator array UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DispatchRotatorBeginPlay(ActorRuntime, *Actor)));

		{
			const FRotator Input(0, 90, 0);
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("StoreAndReturn"));
			Invoker.AddParam<FRotator>(Input);
			const FRotator Result = Invoker.CallAndReturn<FRotator>(FRotator::ZeroRotator);
			ASSERT_THAT(IsTrue(Result.Equals(Input.GetInverse(), 0.001), TEXT("FRotator UFUNCTION return should carry inverse result")));

			FRotator Stored = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(GetStructByPath<FRotator>(*TestRunner, Actor, TEXT("StoredRotator"), Stored), TEXT("StoredRotator should be readable through reflection")));
			ASSERT_THAT(IsTrue(Stored.Equals(Input, 0.001), TEXT("FRotator UFUNCTION should store value parameter in class member")));
		}
		{
			TArray<FRotator> Values;
			Values.Add(FRotator(1, 2, 3));
			Values.Add(FRotator(4, 5, 6));

			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AcceptRotatorArray"));
			Invoker.AddParam<TArray<FRotator>>(Values);
			const int32 Result = Invoker.CallAndReturn<int32>(INDEX_NONE);
			ASSERT_THAT(AreEqual(2, Result, TEXT("TArray<FRotator> UFUNCTION parameter should report element count")));

			FRotator Stored = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(GetStructByPath<FRotator>(*TestRunner, Actor, TEXT("StoredRotator"), Stored), TEXT("StoredRotator should be readable after array parameter call")));
			ASSERT_THAT(IsTrue(Stored.Equals(FRotator(5, 7, 9), 0.001), TEXT("TArray<FRotator> UFUNCTION parameter should preserve element values")));
		}
		{
			const FRotator First = FRotator::ZeroRotator;
			const FRotator Second(10, 20, 30);
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MakeRotatorArray"));
			Invoker.AddParam<FRotator>(First);
			Invoker.AddParam<FRotator>(Second);
			const TArray<FRotator> Result = Invoker.CallAndReturn<TArray<FRotator>>(TArray<FRotator>());
			ASSERT_THAT(AreEqual(2, Result.Num(), TEXT("TArray<FRotator> UFUNCTION return should contain two elements")));
			ASSERT_THAT(IsTrue(Result.IsValidIndex(1), TEXT("TArray<FRotator> UFUNCTION return should expose second element")));
			if (!Result.IsValidIndex(1))
			{
				return;
			}
			ASSERT_THAT(IsTrue(Result[1].Equals(Second, 0.001), TEXT("TArray<FRotator> UFUNCTION return should preserve second rotator")));

			int32 StoredCount = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("StoredRotators"), StoredCount), TEXT("StoredRotators should expose returned TArray<FRotator> count through reflection")));
			ASSERT_THAT(AreEqual(2, StoredCount, TEXT("StoredRotators should contain returned elements")));
		}
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("FillOutRotatorArray"));
			Invoker.AddParam<TArray<FRotator>>(TArray<FRotator>());
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("TArray<FRotator>&out UFUNCTION should execute")));

			TArray<FRotator> OutValues;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall<TArray<FRotator>>(0, OutValues), TEXT("TArray<FRotator>&out UFUNCTION should copy output buffer back")));
			ASSERT_THAT(AreEqual(2, OutValues.Num(), TEXT("TArray<FRotator>&out should contain two elements")));
			ASSERT_THAT(IsTrue(OutValues.IsValidIndex(1), TEXT("TArray<FRotator>&out should expose second element")));
			if (!OutValues.IsValidIndex(1))
			{
				return;
			}
			ASSERT_THAT(IsTrue(OutValues[1].Equals(FRotator(30, 60, 90), 0.001), TEXT("TArray<FRotator>&out should preserve written rotator")));
		}
	}
};

TEST_CASE("AngelscriptBind.Game.RotatorFunctionCoverage.FunctionParametersValue", "[Game][RotatorFunctionCoverage]")
{
	FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersValue();
}
TEST_CASE("AngelscriptBind.Game.RotatorFunctionCoverage.FunctionParametersIn", "[Game][RotatorFunctionCoverage]")
{
	FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersIn();
}
TEST_CASE("AngelscriptBind.Game.RotatorFunctionCoverage.FunctionParametersOut", "[Game][RotatorFunctionCoverage]")
{
	FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersOut();
}
TEST_CASE("AngelscriptBind.Game.RotatorFunctionCoverage.FunctionParametersInOut", "[Game][RotatorFunctionCoverage]")
{
	FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersInOut();
}
TEST_CASE("AngelscriptBind.Game.RotatorFunctionCoverage.FunctionReturnValues", "[Game][RotatorFunctionCoverage]")
{
	FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionReturnValues();
}
TEST_CASE("AngelscriptBind.Game.RotatorFunctionCoverage.FunctionDefaultParameters", "[Game][RotatorFunctionCoverage]")
{
	FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionDefaultParameters();
}
TEST_CASE("AngelscriptBind.Game.RotatorFunctionCoverage.UFunctionParametersAndReturn", "[Game][RotatorFunctionCoverage]")
{
	FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.UFunctionParametersAndReturn();
}
TEST_CASE("AngelscriptBind.Game.RotatorFunctionCoverage.FunctionConstArrayAndStoredMemberRoundTrip", "[Game][RotatorFunctionCoverage]")
{
	FBindFixture_RuntimeRotatorFunctionCoverageTests_RotatorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionConstArrayAndStoredMemberRoundTrip();
}


#endif
