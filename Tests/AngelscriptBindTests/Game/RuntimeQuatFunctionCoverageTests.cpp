#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using QuatFunctionCoverage = FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0;

	static asIScriptModule* CompileQuatModule(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		return Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)
			? Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name)) : nullptr;
	}

	static UClass* CompileQuatClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Class)
	{
		FCompileObservation Observation;
		const FName Name(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(Name, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Class) : nullptr;
	}

	static bool DispatchQuatBeginPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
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
		FQuat AcceptQuat(FQuat q)
		{
			return q.Inverse();
		}

		FQuat AcceptTwoQuats(FQuat a, FQuat b)
		{
			return a * b;
		}
		)AS");
		asIScriptModule* Module = CompileQuatModule(GlobalRuntime, TEXT("ASCovFQuatFunc_ParamValue"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FQuat source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat AcceptQuat(FQuat)"));
			FQuat Input = FQuat(FRotator(0, 90, 0));
			Invoker.AddArgStruct(Input);
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FQuat Expected = Input.Inverse();
			TestRunner->TestTrue(TEXT("FQuat value parameter"), Result.Equals(Expected, 0.01));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat AcceptTwoQuats(FQuat, FQuat)"));
			FQuat A = FQuat(FRotator(0, 45, 0));
			FQuat B = FQuat(FRotator(0, 45, 0));
			Invoker.AddArgStruct(A).AddArgStruct(B);
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FQuat Expected = A * B;
			TestRunner->TestTrue(TEXT("two FQuat value parameters"), Result.Equals(Expected, 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &in (const reference).
	// -------------------------------------------------------------------------
	void FunctionParametersIn()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FVector AcceptQuatIn(FQuat&in q)
		{
			return q.GetAxisX();
		}
		)AS");
		asIScriptModule* Module = CompileQuatModule(GlobalRuntime, TEXT("ASCovFQuatFunc_ParamIn"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FQuat source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector AcceptQuatIn(FQuat&in)"));
			FQuat Input = FQuat(FRotator(0, 90, 0));
			Invoker.AddArgRef(Input);
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FVector Expected = Input.GetAxisX();
			TestRunner->TestTrue(TEXT("FQuat &in parameter"), Result.Equals(Expected, 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &out (output parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersOut()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		void WriteQuat(FQuat&out q)
		{
			q = FQuat(FRotator(0, 90, 0));
		}

		void WriteMultipleQuats(FQuat&out a, FQuat&out b)
		{
			a = FQuat::Identity;
			b = FQuat(FRotator(45, 0, 0));
		}
		)AS");
		asIScriptModule* Module = CompileQuatModule(GlobalRuntime, TEXT("ASCovFQuatFunc_ParamOut"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FQuat source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteQuat(FQuat&out)"));
			FQuat OutValue = FQuat::Identity;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			FQuat Expected = FQuat(FRotator(0, 90, 0));
			TestRunner->TestTrue(TEXT("FQuat &out parameter"), OutValue.Equals(Expected, 0.01));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteMultipleQuats(FQuat&out, FQuat&out)"));
			FQuat OutA = FQuat::Identity, OutB = FQuat::Identity;
			Invoker.AddArgRef(OutA).AddArgRef(OutB);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestTrue(TEXT("multiple &out parameter A"), OutA.Equals(FQuat::Identity, 0.001));
			FQuat ExpectedB = FQuat(FRotator(45, 0, 0));
			TestRunner->TestTrue(TEXT("multiple &out parameter B"), OutB.Equals(ExpectedB, 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &inout (read-write parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersInOut()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		void InverseQuat(FQuat&inout q)
		{
			q = q.Inverse();
		}
		)AS");
		asIScriptModule* Module = CompileQuatModule(GlobalRuntime, TEXT("ASCovFQuatFunc_ParamInOut"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FQuat source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void InverseQuat(FQuat&inout)"));
			FQuat Value = FQuat(FRotator(0, 90, 0));
			FQuat Expected = Value.Inverse();
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestTrue(TEXT("FQuat &inout parameter inverses quat"), Value.Equals(Expected, 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function return values.
	// -------------------------------------------------------------------------
	void FunctionReturnValues()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FQuat ReturnIdentity()
		{
			return FQuat::Identity;
		}

		FQuat ReturnCustomQuat()
		{
			return FQuat(FRotator(0, 90, 0));
		}

		FQuat ReturnComputedQuat()
		{
			FQuat a = FQuat(FRotator(0, 45, 0));
			FQuat b = FQuat(FRotator(0, 45, 0));
			return a * b;
		}
		)AS");
		asIScriptModule* Module = CompileQuatModule(GlobalRuntime, TEXT("ASCovFQuatFunc_Return"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FQuat source publishes a module")));
		if (!Module) return;

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat ReturnIdentity()"));
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FQuat return Identity"), Result.Equals(FQuat::Identity, 0.001));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat ReturnCustomQuat()"));
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FQuat Expected = FQuat(FRotator(0, 90, 0));
			TestRunner->TestTrue(TEXT("FQuat return custom"), Result.Equals(Expected, 0.01));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat ReturnComputedQuat()"));
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FQuat a = FQuat(FRotator(0, 45, 0));
			FQuat b = FQuat(FRotator(0, 45, 0));
			FQuat Expected = a * b;
			TestRunner->TestTrue(TEXT("FQuat return computed"), Result.Equals(Expected, 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function default parameters.
	// -------------------------------------------------------------------------
	void FunctionDefaultParameters()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FQuat MultiplyWithDefault(FQuat a, FQuat b = FQuat::Identity)
		{
			return a * b;
		}

		FQuat MultiplyWithImplicitDefault(FQuat a)
		{
			return MultiplyWithDefault(a);
		}
		)AS");
		asIScriptModule* Module = CompileQuatModule(GlobalRuntime, TEXT("ASCovFQuatFunc_Default"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FQuat source publishes a module")));
		if (!Module) return;

		// Call with all arguments
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat MultiplyWithDefault(FQuat, FQuat)"));
			FQuat Arg1 = FQuat(FRotator(0, 45, 0));
			FQuat Arg2 = FQuat(FRotator(0, 45, 0));
			Invoker.AddArgStruct(Arg1).AddArgStruct(Arg2);
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FQuat Expected = Arg1 * Arg2;
			TestRunner->TestTrue(TEXT("default parameter when explicitly provided"), Result.Equals(Expected, 0.01));
		}

		// Call with default (omit second argument)
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat MultiplyWithImplicitDefault(FQuat)"));
			FQuat Arg1 = FQuat(FRotator(0, 90, 0));
			Invoker.AddArgStruct(Arg1);
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("default parameter used (identity)"), Result.Equals(Arg1, 0.01));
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
			class ACoverageFQuatFunctionActor : AActor
			{
				UFUNCTION()
				FQuat MultiplyQuats(FQuat a, FQuat b)
				{
					return a * b;
				}

				UFUNCTION()
				FVector QuatToAxisX(FQuat q)
				{
					return q.GetAxisX();
				}

				UFUNCTION()
				void WriteOut(FQuat&out result)
				{
					result = FQuat(FRotator(0, 90, 0));
				}

				UFUNCTION()
				FRotator QuatToRotator(FQuat q)
				{
					return q.Rotator();
				}
			}
			)AS");
		UClass* ScriptClass = CompileQuatClass(ActorRuntime, TEXT("ASCoverageFQuatFunctionUFUNCTION.as"), ActorSource, TEXT("ACoverageFQuatFunctionActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FQuat-function UFUNCTION actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FQuat-function UFUNCTION actor should spawn")));
		ASSERT_THAT(IsTrue(DispatchQuatBeginPlay(ActorRuntime, *Actor)));

		// UFUNCTION with FQuat parameters and return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MultiplyQuats"));
			FQuat A = FQuat(FRotator(0, 45, 0));
			FQuat B = FQuat(FRotator(0, 45, 0));
			Invoker.AddParam(A);
			Invoker.AddParam(B);
			const FQuat Result = Invoker.CallAndReturn<FQuat>(FQuat::Identity);
			FQuat Expected = A * B;
			TestRunner->TestTrue(TEXT("UFUNCTION FQuat parameters and return"), Result.Equals(Expected, 0.01));
		}

		// UFUNCTION with FQuat parameter and FVector return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("QuatToAxisX"));
			FQuat Input = FQuat(FRotator(0, 90, 0));
			Invoker.AddParam(Input);
			const FVector Result = Invoker.CallAndReturn<FVector>(FVector::ZeroVector);
			FVector Expected = Input.GetAxisX();
			TestRunner->TestTrue(TEXT("UFUNCTION FQuat to FVector"), Result.Equals(Expected, 0.01));
		}

		// UFUNCTION with &out parameter
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteOut"));
			FQuat OutValue = FQuat::Identity;
			Invoker.AddParam(FQuat::Identity);
			ASSERT_THAT(IsTrue(Invoker.Call()));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, OutValue)));
			FQuat Expected = FQuat(FRotator(0, 90, 0));
			TestRunner->TestTrue(TEXT("UFUNCTION FQuat &out parameter"), OutValue.Equals(Expected, 0.01));
		}

		// UFUNCTION with FQuat parameter and FRotator return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("QuatToRotator"));
			FQuat Input = FQuat(FRotator(0, 90, 0));
			Invoker.AddParam(Input);
			const FRotator Result = Invoker.CallAndReturn<FRotator>();
			TestRunner->TestTrue(TEXT("UFUNCTION FQuat to FRotator"), Result.Equals(FRotator(0, 90, 0), 0.1));
		}
	}

	void UFunctionConstArrayAndOutPaths()
	{
		FRuntimeLiteralFixture ActorRuntime(*TestRunner);
		const FString ActorSource = TEXT(R"AS(
			UCLASS()
			class ACoverageFQuatFunctionConstArrayActor : AActor
			{
				UPROPERTY()
				FQuat StoredQuat = FQuat::Identity;

				UPROPERTY()
				TArray<FQuat> StoredQuats;

				UPROPERTY()
				FQuat LastArrayProduct = FQuat::Identity;

				UPROPERTY()
				int LastArrayCount = 0;

				UFUNCTION()
				double ReadConstQuat(const FQuat&in Value)
				{
					return Value.GetAngle();
				}

				UFUNCTION()
				FQuat StoreAndReturn(FQuat Value)
				{
					StoredQuat = Value;
					return StoredQuat.Inverse();
				}

				UFUNCTION()
				int AcceptQuatArray(const TArray<FQuat>&in Values)
				{
					LastArrayCount = Values.Num();
					LastArrayProduct = FQuat::Identity;
					for (FQuat Value : Values)
					{
						LastArrayProduct *= Value;
					}
					return LastArrayCount;
				}

				UFUNCTION()
				TArray<FQuat> MakeQuatArray(FQuat First, FQuat Second)
				{
					TArray<FQuat> Result;
					Result.Add(First);
					Result.Add(Second);
					StoredQuats = Result;
					return Result;
				}

				UFUNCTION()
				void FillOutQuatArray(TArray<FQuat>&out Result)
				{
					Result.Add(FQuat::Identity);
					Result.Add(FQuat(FVector::UpVector, 1.5707963267948966));
					StoredQuats = Result;
				}
			}
			)AS");
		UClass* ScriptClass = CompileQuatClass(ActorRuntime, TEXT("ASCoverageFQuatFunctionConstArrayOut.as"), ActorSource, TEXT("ACoverageFQuatFunctionConstArrayActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FQuat const/array UFUNCTION actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FQuat const/array UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DispatchQuatBeginPlay(ActorRuntime, *Actor)));

		{
			const FQuat Input = FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI);
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("ReadConstQuat"));
			Invoker.AddParam<FQuat>(Input);
			const double Result = Invoker.CallAndReturn<double>(0.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, Input.GetAngle(), 0.001),
				TEXT("const FQuat&in UFUNCTION parameter should read quaternion angle")));
		}
		{
			const FQuat Input = FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI);
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("StoreAndReturn"));
			Invoker.AddParam<FQuat>(Input);
			const FQuat Result = Invoker.CallAndReturn<FQuat>(FQuat::Identity);
			ASSERT_THAT(IsTrue(Result.Equals(Input.Inverse(), 0.001),
				TEXT("FQuat UFUNCTION return should carry inverse result")));

			FQuat Stored = FQuat::Identity;
			ASSERT_THAT(IsTrue(GetStructByPath<FQuat>(*TestRunner, Actor, TEXT("StoredQuat"), Stored),
				TEXT("StoredQuat should be readable through reflection")));
			ASSERT_THAT(IsTrue(Stored.Equals(Input, 0.001),
				TEXT("FQuat UFUNCTION should store value parameter in class member")));
		}
		{
			TArray<FQuat> Values;
			Values.Add(FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI * 0.5));
			Values.Add(FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI * 0.5));

			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AcceptQuatArray"));
			Invoker.AddParam<TArray<FQuat>>(Values);
			const int32 Result = Invoker.CallAndReturn<int32>(INDEX_NONE);
			ASSERT_THAT(AreEqual(2, Result, TEXT("TArray<FQuat> UFUNCTION parameter should report element count")));

			FQuat Product = FQuat::Identity;
			ASSERT_THAT(IsTrue(GetStructByPath<FQuat>(*TestRunner, Actor, TEXT("LastArrayProduct"), Product),
				TEXT("LastArrayProduct should be readable through reflection")));
			ASSERT_THAT(IsTrue(Product.Equals(Values[0] * Values[1], 0.001),
				TEXT("TArray<FQuat> UFUNCTION parameter should preserve element values")));
		}
		{
			const FQuat First = FQuat::Identity;
			const FQuat Second = FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI);
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MakeQuatArray"));
			Invoker.AddParam<FQuat>(First);
			Invoker.AddParam<FQuat>(Second);
			const TArray<FQuat> Result = Invoker.CallAndReturn<TArray<FQuat>>(TArray<FQuat>());
			ASSERT_THAT(AreEqual(2, Result.Num(), TEXT("TArray<FQuat> UFUNCTION return should contain two elements")));
			ASSERT_THAT(IsTrue(Result.IsValidIndex(1), TEXT("TArray<FQuat> UFUNCTION return should expose second element")));
			if (!Result.IsValidIndex(1))
			{
				return;
			}
			ASSERT_THAT(IsTrue(Result[1].Equals(Second, 0.001),
				TEXT("TArray<FQuat> UFUNCTION return should preserve second quaternion")));

			int32 StoredCount = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("StoredQuats"), StoredCount),
				TEXT("StoredQuats should expose returned TArray<FQuat> count through reflection")));
			ASSERT_THAT(AreEqual(2, StoredCount, TEXT("StoredQuats should contain returned elements")));
		}
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("FillOutQuatArray"));
			Invoker.AddParam<TArray<FQuat>>(TArray<FQuat>());
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("TArray<FQuat>&out UFUNCTION should execute")));

			TArray<FQuat> OutValues;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall<TArray<FQuat>>(0, OutValues),
				TEXT("TArray<FQuat>&out UFUNCTION should copy output buffer back")));
			ASSERT_THAT(AreEqual(2, OutValues.Num(), TEXT("TArray<FQuat>&out should contain two elements")));
			ASSERT_THAT(IsTrue(OutValues.IsValidIndex(1), TEXT("TArray<FQuat>&out should expose second element")));
			if (!OutValues.IsValidIndex(1))
			{
				return;
			}
			ASSERT_THAT(IsTrue(OutValues[1].Equals(FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI), 0.001),
				TEXT("TArray<FQuat>&out should preserve written quaternion")));
		}
	}
};

TEST_CASE("AngelscriptBind.Game.QuatFunctionCoverage.FunctionParametersValue", "[Game][QuatFunctionCoverage]")
{
	FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersValue();
}
TEST_CASE("AngelscriptBind.Game.QuatFunctionCoverage.FunctionParametersIn", "[Game][QuatFunctionCoverage]")
{
	FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersIn();
}
TEST_CASE("AngelscriptBind.Game.QuatFunctionCoverage.FunctionParametersOut", "[Game][QuatFunctionCoverage]")
{
	FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersOut();
}
TEST_CASE("AngelscriptBind.Game.QuatFunctionCoverage.FunctionParametersInOut", "[Game][QuatFunctionCoverage]")
{
	FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersInOut();
}
TEST_CASE("AngelscriptBind.Game.QuatFunctionCoverage.FunctionReturnValues", "[Game][QuatFunctionCoverage]")
{
	FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionReturnValues();
}
TEST_CASE("AngelscriptBind.Game.QuatFunctionCoverage.FunctionDefaultParameters", "[Game][QuatFunctionCoverage]")
{
	FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionDefaultParameters();
}
TEST_CASE("AngelscriptBind.Game.QuatFunctionCoverage.UFunctionParametersAndReturn", "[Game][QuatFunctionCoverage]")
{
	FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 FixtureInstance;
	FixtureInstance.UFunctionParametersAndReturn();
}
TEST_CASE("AngelscriptBind.Game.QuatFunctionCoverage.UFunctionConstArrayAndOutPaths", "[Game][QuatFunctionCoverage]")
{
	FBindFixture_RuntimeQuatFunctionCoverageTests_QuatFunctionCoverage_0 FixtureInstance;
	FixtureInstance.UFunctionConstArrayAndOutPaths();
}


#endif
