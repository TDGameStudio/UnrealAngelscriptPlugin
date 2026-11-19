#include "RuntimePreprocessorTestUtils.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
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

TEST_CLASS_WITH_FLAGS(StructBindings, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(DefaultConstruction)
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

	TEST_METHOD(ResetClears)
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

	TEST_METHOD(NativeGenericStructSpecialMembersExecute)
	{
		const FString Source = TEXT(R"AS(
			int NativeGenericStructSpecialMembers()
			{
				FAngelscriptBindingDataTableRow Source;
				Source.Category = n"Source";
				Source.Count = 42;
				Source.Label = "Original";

				FAngelscriptBindingDataTableRow Copy(Source);

				FAngelscriptBindingDataTableRow Assigned;
				Assigned = Source;

				Source.Category = n"Mutated";
				Source.Count = -1;
				Source.Label = "Changed";

				bool bCopyPreserved =
					Copy.Category == n"Source"
					&& Copy.Count == 42
					&& Copy.Label == "Original";
				bool bAssignmentPreserved =
					Assigned.Category == n"Source"
					&& Assigned.Count == 42
					&& Assigned.Label == "Original";

				return bCopyPreserved && bAssignmentPreserved ? 1 : 0;
			}
			)AS");
		ASSERT_THAT(IsTrue(RunStructProbe(*TestRunner, TEXT("ASUStruct_NativeGenericSpecialMembers"),
			"NativeGenericStructSpecialMembers", Source, TEXT("Native generic USTRUCT copies should preserve independent reflected values"))));
	}
};
#endif
