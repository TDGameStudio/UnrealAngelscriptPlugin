#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	using namespace AngelscriptPreprocessorTestUtils;

	bool RunStructProbe(FAutomationTestBase& Test, const TCHAR* ModuleName,
		const char* Entry, const FString& Source, const TCHAR* Label)
	{
		FRuntimeLiteralFixture Runtime(Test);
		FCompileObservation Observation;
		if (!Test.TestTrue(TEXT("Original struct script should compile"),
			Runtime.Compile(FName(ModuleName), FString(ModuleName) + TEXT(".as"), Source, Observation)))
		{
			return false;
		}

		auto* SDK = Runtime.CompiledOwner->GetScriptEngine();
		auto* Engine = FAngelscriptEngine::TryGetByScriptEngine(SDK);
		auto* Module = SDK->GetModule(TCHAR_TO_UTF8(ModuleName));
		auto* Function = Module ? Module->GetFunctionByName(Entry) : nullptr;
		if (!Test.TestNotNull(TEXT("Struct probe has an owning engine"), Engine)
			|| !Test.TestNotNull(TEXT("Original global probe is published"), Function)
			|| !Test.TestEqual(TEXT("Struct probe parameter count"), Function->GetParamCount(), asUINT(0))
			|| !Test.TestEqual(TEXT("Struct probe return type"), Function->GetReturnTypeId(), int32(asTYPEID_INT32)))
		{
			return false;
		}

		FAngelscriptEngineScope Scope(*Engine);
		asIScriptContext* Context = SDK->CreateContext();
		if (!Test.TestNotNull(TEXT("Struct probe VM context"), Context)) return false;
		ON_SCOPE_EXIT { Context->Release(); };
		if (!Test.TestEqual(TEXT("Prepare the original struct probe"), Context->Prepare(Function), int32(asSUCCESS))
			|| !Test.TestEqual(TEXT("Run the original struct probe"), Context->Execute(), int32(asEXECUTION_FINISHED)))
		{
			return false;
		}
		const int32 Actual = int32(Context->GetReturnDWord());
		Test.AddInfo(FString::Printf(TEXT("StructProbe %s Actual=%d Expected=1"), ModuleName, Actual));
		return Test.TestEqual(Label, Actual, 1);
	}
}

struct FBindFixture_RuntimeStructBindingTests_StructBindings_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void DefaultConstruction()
	{
		const FString Source = TEXT(R"AS(
			int InstancedStruct_DefaultInvalid()
			{
				FInstancedStruct S;
				return S.IsValid() ? 0 : 1;
			}
			)AS");
		ASSERT_THAT(IsTrue(RunStructProbe(*TestRunner, TEXT("ASInstancedStruct_Default"),
			"InstancedStruct_DefaultInvalid", Source, TEXT("Default FInstancedStruct is invalid"))));
	}

	void ResetClears()
	{
		const FString Source = TEXT(R"AS(
			int InstancedStruct_ResetMakesInvalid()
			{
				FInstancedStruct S;
				S.Reset();
				return S.IsValid() ? 0 : 1;
			}
			)AS");
		ASSERT_THAT(IsTrue(RunStructProbe(*TestRunner, TEXT("ASInstancedStruct_Reset"),
			"InstancedStruct_ResetMakesInvalid", Source, TEXT("Reset FInstancedStruct is invalid"))));
	}

	void NativeGenericStructSpecialMembersExecute()
	{
		const FString Source = TEXT(R"AS(
			int NativeGenericStructSpecialMembers()
			{
				FAngelscriptBindingDataTableRow Source;
				Source.Category = FName("Source");
				Source.Count = 42;
				Source.Label = "Original";

				FAngelscriptBindingDataTableRow Copy(Source);

				FAngelscriptBindingDataTableRow Assigned;
				Assigned = Source;

				Source.Category = FName("Mutated");
				Source.Count = -1;
				Source.Label = "Changed";

				bool bCopyPreserved =
					Copy.Category == FName("Source")
					&& Copy.Count == 42
					&& Copy.Label == "Original";
				bool bAssignmentPreserved =
					Assigned.Category == FName("Source")
					&& Assigned.Count == 42
					&& Assigned.Label == "Original";

				return bCopyPreserved && bAssignmentPreserved ? 1 : 0;
			}
			)AS");
		ASSERT_THAT(IsTrue(RunStructProbe(*TestRunner, TEXT("ASUStruct_NativeGenericSpecialMembers"),
			"NativeGenericStructSpecialMembers", Source, TEXT("Native generic USTRUCT copies should preserve independent reflected values"))));
	}

	void DirectProviderContributionsAreConsumed()
	{
		const FString Source = TEXT(R"AS(
			int DirectProviderToStringMethodsExist()
			{
				FColor Color(1, 2, 3, 4);
				FVector Vector(1.0, 2.0, 3.0);
				FRandomStream Stream(123);
				FIntPoint Point(4, 9);
				FDateTime DateTime(2024, 12, 25);
				FIntVector IntVector(1, 2, 3);
				FIntVector2 IntVector2(4, 5);
				FIntVector4 IntVector4(6, 7, 8, 9);
				FBox Box(FVector(-1.0, -2.0, -3.0), FVector(1.0, 2.0, 3.0));
				FBox3f Box3f(FVector3f(-1.0f, -2.0f, -3.0f), FVector3f(1.0f, 2.0f, 3.0f));
				FBoxSphereBounds Bounds(FVector(0.0, 0.0, 0.0), FVector(1.0, 2.0, 3.0), 4.0);
				FBoxSphereBounds3f Bounds3f(FVector3f(0.0f, 0.0f, 0.0f), FVector3f(1.0f, 2.0f, 3.0f), 4.0f);
				FVector4 Vector4(1.0, 2.0, 3.0, 4.0);
				FVector4f Vector4f(5.0f, 6.0f, 7.0f, 8.0f);
				FVector2D Vector2D(1.0, 2.0);
				FVector2f Vector2f(3.0f, 4.0f);
				FPrimaryAssetType PrimaryAssetType(FName("DirectBindAsset"));
				FPrimaryAssetId PrimaryAssetId("DirectBindAsset:Entry");
				FQuat Quat(0.0, 0.0, 0.0, 1.0);
				FQuat4f Quat4f(0.0f, 0.0f, 0.0f, 1.0f);
				FRotator Rotator(10.0, 20.0, 30.0);
				FRotator3f Rotator3f(10.0f, 20.0f, 30.0f);

				return Color.ToString().IsEmpty()
					|| Vector.ToString().IsEmpty()
					|| Stream.ToString().IsEmpty()
					|| Point.ToString().IsEmpty()
					|| DateTime.ToString().IsEmpty()
					|| IntVector.ToString().IsEmpty()
					|| IntVector2.ToString().IsEmpty()
					|| IntVector4.ToString().IsEmpty()
					|| Box.ToString().IsEmpty()
					|| Box3f.ToString().IsEmpty()
					|| Bounds.ToString().IsEmpty()
					|| Bounds3f.ToString().IsEmpty()
					|| Vector4.ToString().IsEmpty()
					|| Vector4f.ToString().IsEmpty()
					|| Vector2D.ToString().IsEmpty()
					|| Vector2f.ToString().IsEmpty()
					|| PrimaryAssetType.ToString().IsEmpty()
					|| PrimaryAssetId.ToString().IsEmpty()
					|| Quat.ToString().IsEmpty()
					|| Quat4f.ToString().IsEmpty()
					|| Rotator.ToString().IsEmpty()
					|| Rotator3f.ToString().IsEmpty()
					? 0
					: 1;
			}
			)AS");
		ASSERT_THAT(IsTrue(RunStructProbe(*TestRunner, TEXT("ASToString_DirectProviderContributions"),
			"DirectProviderToStringMethodsExist", Source,
			TEXT("Every migrated formatter contribution should become a script-visible ToString method")),
			TEXT("Direct-provider ToString methods should return non-empty values")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.StructBindings.DefaultConstruction", "[Bindings][StructBindings]")
{
	FBindFixture_RuntimeStructBindingTests_StructBindings_0 FixtureInstance;
	FixtureInstance.DefaultConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.StructBindings.ResetClears", "[Bindings][StructBindings]")
{
	FBindFixture_RuntimeStructBindingTests_StructBindings_0 FixtureInstance;
	FixtureInstance.ResetClears();
}
TEST_CASE("AngelscriptBind.Bindings.StructBindings.NativeGenericStructSpecialMembersExecute", "[Bindings][StructBindings]")
{
	FBindFixture_RuntimeStructBindingTests_StructBindings_0 FixtureInstance;
	FixtureInstance.NativeGenericStructSpecialMembersExecute();
}
TEST_CASE("AngelscriptBind.Bindings.StructBindings.DirectProviderContributionsAreConsumed", "[Bindings][StructBindings]")
{
	FBindFixture_RuntimeStructBindingTests_StructBindings_0 FixtureInstance;
	FixtureInstance.DirectProviderContributionsAreConsumed();
}

#endif
