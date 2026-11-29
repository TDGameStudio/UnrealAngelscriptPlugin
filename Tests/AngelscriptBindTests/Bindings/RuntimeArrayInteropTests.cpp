#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/Sema/as_call_assessment.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRuntimeArrayFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/runtime-arrays") / Id);
		bool Write(const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / TEXT("Arrays.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true};
			Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptArrayTest_") + Id;
			return Result;
		}
	};
}

struct FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void HostIntegerArrayHasOneTypedAddBinding()
	{
		FString Diagnostic;
		ASSERT_THAT(IsTrue(FAngelscriptBind::EnsureProcessHostCollection(Diagnostic), *Diagnostic));
		auto* Graph = const_cast<asCDefinitions*>(FAngelscriptBind::GetProcessHostCollection()->GetHostDefinitions());
		auto* Template = static_cast<asCObjectType*>(Graph->FindType("TArray"));
		ASSERT_THAT(IsNotNull(Template));
		const asCDataType Int = Graph->Primitive(ttInt);
		auto* Instance = Graph->FindTemplateInstance(Template, MakeArrayView(&Int, 1));
		ASSERT_THAT(IsNotNull(Instance));
		TArray<asCScriptFunction*> Adds;
		for (asUINT Index = 0; Index < Instance->GetMethodCount(); ++Index)
		{
			auto* Function = static_cast<asCScriptFunction*>(Instance->GetMethodByIndex(Index));
			if (Function->name != "Add") continue;
			Adds.Add(Function);
			Diagnostic += FString::Printf(TEXT("%s readOnly=%d ref=%d flags=%u token=%d; "),
				*Function->GetStableKey().ToHexString(), Function->parameterTypes[0].IsReadOnly(), Function->parameterTypes[0].IsReference(),
				static_cast<uint32>(Function->inOutFlags[0]), int32(Function->parameterTypes[0].GetTokenType()));
		}
		ASSERT_THAT(AreEqual(1, Adds.Num(), *Diagnostic));
		ASSERT_THAT(AreEqual(1u, Adds[0]->GetParamCount()));
		ASSERT_THAT(IsTrue(Adds[0]->parameterTypes[0].IsReadOnly()));
		ASSERT_THAT(IsTrue(Adds[0]->parameterTypes[0].IsReference()));
		ASSERT_THAT(AreEqual(asTM_INREF, Adds[0]->inOutFlags[0]));
	}

	void HostIntegerArrayAddIsImportedAndAssessed()
	{
		FString Diagnostic;
		ASSERT_THAT(IsTrue(FAngelscriptBind::EnsureProcessHostCollection(Diagnostic), *Diagnostic));
		auto* Graph = const_cast<asCDefinitions*>(FAngelscriptBind::GetProcessHostCollection()->GetHostDefinitions());
		auto Context = ConstCastSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext>(Graph->GetIdentityContext());
		AS_NAMESPACE_QUALIFIER asCSourceManager Sources;
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Sources);
		AS_NAMESPACE_QUALIFIER asCCompilationSession Session(Sources, Diagnostics, TEXT("array-import-control"), Context.ToSharedRef());
		ASSERT_THAT(IsTrue(Session.AddExternalDefinitions(Graph)));
		const auto Candidates = Session.FindExternalCallables(TEXT("TArray::Add"));
		ASSERT_THAT(IsTrue(Candidates.Num() > 0));
		AS_NAMESPACE_QUALIFIER asSCallAssessmentRequest Request;
		Request.HostCandidates.Append(Candidates.GetData(), Candidates.Num());
		auto& Ast = Session.GetASTContext();
		auto* Value = Ast.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(29, AS_NAMESPACE_QUALIFIER asCSourceRange{});
		Value->SetExpressionSemantics(Ast.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
		AS_NAMESPACE_QUALIFIER asSCallArgumentFact Fact; Fact.Value = Value; Request.Arguments.Add(Fact);
		const auto Result = Session.GetSema().AssessCall(Request);
		ASSERT_THAT(AreEqual(Candidates.Num(), Result.Candidates.Num()));
		// Numeric input conversions can admit other array specializations. The
		// integer binding must remain the unique exact match and win selection.
		int32 ExactMatches = 0;
		for (const auto& Candidate : Result.Candidates)
		{
			if (!Candidate.bViable) continue;
			ASSERT_THAT(IsNotNull(Candidate.HostCallable.Function));
			ASSERT_THAT(AreEqual(1u, Candidate.HostCallable.Function->GetParamCount()));
			if (Candidate.HostCallable.Function->parameterTypes[0].GetTokenType() == ttInt)
			{ ++ExactMatches; ASSERT_THAT(AreEqual(0, Candidate.Score)); }
			else ASSERT_THAT(IsTrue(Candidate.Score > 0));
		}
		ASSERT_THAT(AreEqual(1, ExactMatches));
		ASSERT_THAT(IsFalse(Result.bAmbiguous));
		ASSERT_THAT(IsNotNull(Result.Selected()));
		ASSERT_THAT(AreEqual(0, Result.Selected()->Score));
		ASSERT_THAT(IsNotNull(Result.SelectedHost()));
		const asCScriptFunction* Selected = Result.SelectedHost()->Function; ASSERT_THAT(IsNotNull(Selected));
		ASSERT_THAT(AreEqual(1u, Selected->GetParamCount())); ASSERT_THAT(AreEqual(ttInt, Selected->parameterTypes[0].GetTokenType()));
		auto* Template = static_cast<asCObjectType*>(Graph->FindType("TArray")); ASSERT_THAT(IsNotNull(Template));
		const asCDataType Int = Graph->Primitive(ttInt); auto* Instance = Graph->FindTemplateInstance(Template, MakeArrayView(&Int, 1));
		ASSERT_THAT(IsNotNull(Instance)); ASSERT_THAT(IsTrue(Selected->objectType == Instance));
	}

	void IntArrayPropertySupportsNativeReadsAndScriptMutation()
	{
		FRuntimeArrayFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeIntArray\n{\n UPROPERTY()\n TArray<int> Values;\n"
			" UFUNCTION()\n void Add(int Value) { Values.Add(Value); }\n"
			" UFUNCTION()\n int Count() { return Values.Num(); }\n"
			" UFUNCTION()\n int Read(int Index) { return Values[Index]; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeIntArray"));
		ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values"));
		ASSERT_THAT(IsNotNull(Values));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(Values->Inner)));
		TStrongObjectPtr<UObject> First(NewObject<UObject>(GetTransientPackage(), Class));
		TStrongObjectPtr<UObject> Second(NewObject<UObject>(GetTransientPackage(), Class));
		TArray<int32>& Native = *Values->ContainerPtrToValuePtr<TArray<int32>>(First.Get());
		Native.Add(17);
		UFunction* Add = Class->FindFunctionByName(TEXT("Add"));
		UFunction* Count = Class->FindFunctionByName(TEXT("Count"));
		UFunction* Read = Class->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Add)); ASSERT_THAT(IsNotNull(Count)); ASSERT_THAT(IsNotNull(Read));
		struct FAdd { int32 Value; } Input{29};
		First->ProcessEvent(Add, &Input);
		ASSERT_THAT(AreEqual(2, Native.Num()));
		ASSERT_THAT(AreEqual(17, Native[0])); ASSERT_THAT(AreEqual(29, Native[1]));
		struct FCount { int32 ReturnValue; } Size{MIN_int32};
		First->ProcessEvent(Count, &Size);
		ASSERT_THAT(AreEqual(2, Size.ReturnValue));
		struct FRead { int32 Index; int32 ReturnValue; } Element{1, MIN_int32};
		First->ProcessEvent(Read, &Element);
		ASSERT_THAT(AreEqual(29, Element.ReturnValue));
		ASSERT_THAT(AreEqual(0, Values->ContainerPtrToValuePtr<TArray<int32>>(Second.Get())->Num()));
		ASSERT_THAT(AreEqual(0, Values->ContainerPtrToValuePtr<TArray<int32>>(Class->GetDefaultObject())->Num()));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	void IntArrayCopiesAndReturnsOwnTheirStorage()
	{
		FRuntimeArrayFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeIntArrayReturn\n{\n UPROPERTY()\n TArray<int> Values;\n"
			" UFUNCTION()\n TArray<int> CopyAndAppend(int Value)\n"
			" { TArray<int> Result = Values; Result.Add(Value); return Result; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeIntArrayReturn"));
		ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values"));
		ASSERT_THAT(IsNotNull(Values));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		Values->ContainerPtrToValuePtr<TArray<int32>>(Object.Get())->Add(17);
		UFunction* Copy = Class->FindFunctionByName(TEXT("CopyAndAppend"));
		ASSERT_THAT(IsNotNull(Copy));
		struct FParameters { int32 Value; TArray<int32> ReturnValue; } Parameters{29, {99}};
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Object->ProcessEvent(Copy, &Parameters);
			ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num()));
			ASSERT_THAT(AreEqual(17, Parameters.ReturnValue[0])); ASSERT_THAT(AreEqual(29, Parameters.ReturnValue[1]));
			Parameters.ReturnValue[0] = 100;
			ASSERT_THAT(AreEqual(1, Values->ContainerPtrToValuePtr<TArray<int32>>(Object.Get())->Num()));
			ASSERT_THAT(AreEqual(17, (*Values->ContainerPtrToValuePtr<TArray<int32>>(Object.Get()))[0]));
		}
		TWeakObjectPtr<UObject> Weak(Object.Get());
		Object.Reset(); CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(Weak.IsValid()));
		Runtime.Stop();
		ASSERT_THAT(AreEqual(100, Parameters.ReturnValue[0])); ASSERT_THAT(AreEqual(29, Parameters.ReturnValue[1]));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	void DoubleArrayInputReferencesPreserveAllEightBytes()
	{
		FRuntimeArrayFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeDoubleArray\n{\n UPROPERTY()\n TArray<double> Values;\n"
			" UFUNCTION()\n void Append(double Value) { Values.Add(Value); }\n"
			" UFUNCTION()\n double First() { return Values[0]; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeDoubleArray")); ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
		ASSERT_THAT(IsNotNull(CastField<FDoubleProperty>(Values->Inner)));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		auto& Native = *Values->ContainerPtrToValuePtr<TArray<double>>(Object.Get()); Native.Add(-13.25);
		UFunction* Append = Class->FindFunctionByName(TEXT("Append")); ASSERT_THAT(IsNotNull(Append));
		UFunction* First = Class->FindFunctionByName(TEXT("First")); ASSERT_THAT(IsNotNull(First));
		struct FInput { double Value; } Input{42.625}; Object->ProcessEvent(Append, &Input);
		ASSERT_THAT(AreEqual(2, Native.Num())); ASSERT_THAT(IsTrue(Native[0] == -13.25)); ASSERT_THAT(IsTrue(Native[1] == 42.625));
		struct FOutput { double ReturnValue; } Output{0}; Object->ProcessEvent(First, &Output);
		ASSERT_THAT(IsTrue(Output.ReturnValue == -13.25)); ASSERT_THAT(IsTrue(Input.Value == 42.625));
	}

	void ScriptByValueArrayArgumentsDoNotMutateTheCaller()
	{
		FRuntimeArrayFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeArrayValueArgument\n{\n"
			" int Change(TArray<int> Input) { TArray<int> Copy=Input; Copy.Add(99); return Copy.Num(); }\n"
			" UFUNCTION()\n int Invoke(const TArray<int>& Source) { return Change(Source); }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeArrayValueArgument"));
		ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Invoke = Class->FindFunctionByName(TEXT("Invoke"));
		ASSERT_THAT(IsNotNull(Invoke));
		struct FParameters { TArray<int32> Source; int32 ReturnValue; } Parameters{{17, 29}, MIN_int32};
		Object->ProcessEvent(Invoke, &Parameters);
		ASSERT_THAT(AreEqual(3, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(2, Parameters.Source.Num()));
		ASSERT_THAT(AreEqual(17, Parameters.Source[0])); ASSERT_THAT(AreEqual(29, Parameters.Source[1]));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}


    void ScriptByValueArrayParameterRejectsMutation()
    {
        FRuntimeArrayFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("class URuntimeArrayReadOnlyParameter { int Change(TArray<int> Input) { Input.Add(99); return Input.Num(); } }"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.GetState()==EAngelscriptRuntimeState::Failed,*Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT(":unresolved-member-call:Add")),*Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(0,Runtime.GetPublishedModuleCount())); ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
    }
    void ScriptByValueNameParameterRejectsMutation()
    {
        FRuntimeArrayFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("class URuntimeNameReadOnlyParameter { void Change(FName Input, FName Other) { Input=Other; } }"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.GetState()==EAngelscriptRuntimeState::Failed,*Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Stage 5")),*Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("body-analysis-failed")),*Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(0,Runtime.GetPublishedModuleCount())); ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
    }

	void StringArrayElementsAndReturnedCopiesOwnTheirStorage()
	{
		FRuntimeArrayFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringArray\n{\n UPROPERTY()\n TArray<FString> Values;\n"
			" UFUNCTION()\n void Add(const FString& Value) { Values.Add(Value); }\n"
			" UFUNCTION()\n FString First() { return Values[0]; }\n"
			" UFUNCTION()\n TArray<FString> Copy() { return Values; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringArray"));
		ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values"));
		ASSERT_THAT(IsNotNull(Values)); ASSERT_THAT(IsNotNull(CastField<FStrProperty>(Values->Inner)));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Add = Class->FindFunctionByName(TEXT("Add"));
		UFunction* First = Class->FindFunctionByName(TEXT("First"));
		UFunction* Copy = Class->FindFunctionByName(TEXT("Copy"));
		ASSERT_THAT(IsNotNull(Add)); ASSERT_THAT(IsNotNull(First)); ASSERT_THAT(IsNotNull(Copy));
		struct FAdd { FString Value; } Input{TEXT("owned-\u5C3E\u5DF4")};
		Object->ProcessEvent(Add, &Input);
		Input.Value = TEXT("caller-changed");
		TArray<FString>& Native = *Values->ContainerPtrToValuePtr<TArray<FString>>(Object.Get());
		ASSERT_THAT(AreEqual(1, Native.Num())); ASSERT_THAT(AreEqual(FString(TEXT("owned-\u5C3E\u5DF4")), Native[0]));
		struct FFirst { FString ReturnValue; } Element{TEXT("old")};
		Object->ProcessEvent(First, &Element);
		ASSERT_THAT(AreEqual(FString(TEXT("owned-\u5C3E\u5DF4")), Element.ReturnValue));
		struct FCopy { TArray<FString> ReturnValue; } Result{{TEXT("old")}};
		Object->ProcessEvent(Copy, &Result);
		ASSERT_THAT(AreEqual(1, Result.ReturnValue.Num()));
		Native[0] = TEXT("native-changed");
		ASSERT_THAT(AreEqual(FString(TEXT("owned-\u5C3E\u5DF4")), Result.ReturnValue[0]));
		Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
		ASSERT_THAT(AreEqual(FString(TEXT("owned-\u5C3E\u5DF4")), Element.ReturnValue));
		ASSERT_THAT(AreEqual(FString(TEXT("owned-\u5C3E\u5DF4")), Result.ReturnValue[0]));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.HostIntegerArrayHasOneTypedAddBinding", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.HostIntegerArrayHasOneTypedAddBinding();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.HostIntegerArrayAddIsImportedAndAssessed", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.HostIntegerArrayAddIsImportedAndAssessed();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.IntArrayPropertySupportsNativeReadsAndScriptMutation", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.IntArrayPropertySupportsNativeReadsAndScriptMutation();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.IntArrayCopiesAndReturnsOwnTheirStorage", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.IntArrayCopiesAndReturnsOwnTheirStorage();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.DoubleArrayInputReferencesPreserveAllEightBytes", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.DoubleArrayInputReferencesPreserveAllEightBytes();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.ScriptByValueArrayArgumentsDoNotMutateTheCaller", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.ScriptByValueArrayArgumentsDoNotMutateTheCaller();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.ScriptByValueArrayParameterRejectsMutation", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.ScriptByValueArrayParameterRejectsMutation();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.ScriptByValueNameParameterRejectsMutation", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.ScriptByValueNameParameterRejectsMutation();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayInterop.StringArrayElementsAndReturnedCopiesOwnTheirStorage", "[Bindings][ArrayInterop]")
{
	FBindFixture_RuntimeArrayInteropTests_ArrayInterop_0 FixtureInstance;
	FixtureInstance.StringArrayElementsAndReturnedCopiesOwnTheirStorage();
}

#endif
