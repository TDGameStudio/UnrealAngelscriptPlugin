#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "UObject/UObjectIterator.h"
#include "HAL/FileManager.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/Package.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_property.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FRuntimeObjectFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/runtime-objects") / Id);
		bool Write(const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / TEXT("Objects.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true};
			Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptObjectTest_") + Id;
			return Result;
		}
	};
}

TEST_CLASS_WITH_FLAGS(ObjectSemantics, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(DefaultStatementsFollowConstructorsAndBaseToDerivedOrder)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeOrderedDefaultsBase\n{\n UPROPERTY()\n int Value = 1;\n"
			" URuntimeOrderedDefaultsBase() { Value = Value * 10 + 2; }\n"
			" default Value = Value * 10 + 3;\n"
			" UFUNCTION()\n int Read() { return Value; }\n}\n"
			"class URuntimeOrderedDefaultsChild : URuntimeOrderedDefaultsBase\n{\n"
			" URuntimeOrderedDefaultsChild() { Value = Value * 10 + 4; }\n"
			" default Value = Value * 10 + 5;\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Base = Runtime.FindScriptClass(TEXT("URuntimeOrderedDefaultsBase"));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeOrderedDefaultsChild"));
		ASSERT_THAT(IsNotNull(Base));
		ASSERT_THAT(IsNotNull(Class));
		FIntProperty* Value = FindFProperty<FIntProperty>(Class, TEXT("Value"));
		ASSERT_THAT(IsNotNull(Value));
		ASSERT_THAT(AreEqual(123, Value->GetPropertyValue_InContainer(Base->GetDefaultObject())));
		ASSERT_THAT(AreEqual(12435, Value->GetPropertyValue_InContainer(Class->GetDefaultObject()), TEXT("Construct base, construct child, then apply base and child defaults")));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Read = Class->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Object->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(12435, Result.ReturnValue));

		UPackage* BlueprintPackage = CreatePackage(*(TEXT("/Temp/RuntimeDefaultsBlueprint_") + Fixture.Id));
		BlueprintPackage->SetFlags(RF_Transient);
		TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(Class, BlueprintPackage,
			FName(*(TEXT("BP_RuntimeDefaults_") + Fixture.Id)), BPTYPE_Normal,
			UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("RuntimeObjectSemantics")));
		ASSERT_THAT(IsNotNull(Blueprint.Get()));
		FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
		ASSERT_THAT(IsNotNull(Blueprint->GeneratedClass));
		ASSERT_THAT(IsTrue(Blueprint->Status != BS_Error));
		Value->SetPropertyValue_InContainer(Blueprint->GeneratedClass->GetDefaultObject(), 77);
		TStrongObjectPtr<UObject> BlueprintObject(NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass));
		Result.ReturnValue = MIN_int32;
		BlueprintObject->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(77, Result.ReturnValue, TEXT("Authored Blueprint defaults survive script default statements")));
		ASSERT_THAT(AreEqual(12435, Value->GetPropertyValue_InContainer(Class->GetDefaultObject())));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(CdoDefaultStatementFailureRollsBackAndCanRetry)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeFailingDefaults\n{\n UPROPERTY()\n int Value = 7;\n"
			" int Zero = 0;\n default Value = 100 / Zero;\n"
			" UFUNCTION()\n int Read() { return Value; }\n}\n"))));
		TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 1);
		TestRunner->AddExpectedError(TEXT("Angelscript: "), EAutomationExpectedErrorFlags::Exact, 1);
		TestRunner->AddExpectedError(TEXT("URuntimeFailingDefaults::__InitDefaults()"), EAutomationExpectedErrorFlags::Contains, 1);
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsFalse(Runtime.IsReady(), TEXT("A failing CDO default statement must reject the generation")));
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeFailingDefaults"))));
		ASSERT_THAT(IsNull(FindObject<UPackage>(nullptr, *Fixture.Request().ScriptPackageName)));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("URuntimeFailingDefaults")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("defaults")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));

		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeFailingDefaults\n{\n UPROPERTY()\n int Value = 7;\n"
			" default Value = 19;\n UFUNCTION()\n int Read() { return Value; }\n}\n"))));
		Runtime.Stop();
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().IsEmpty()));
		ASSERT_THAT(AreEqual(uint32(2), Runtime.GetNativeEngineCreateCount()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
		ASSERT_THAT(AreEqual(1, Runtime.GetPublishedModuleCount()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeFailingDefaults"));
		ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Read = Class->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Object->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(19, Result.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(DerivedCdoDefaultStatementFailureRejectsAllClasses)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeDerivedDefaultsBase\n{\n UPROPERTY()\n int Value = 7;\n default Value = 8;\n}\n"
			"class URuntimeDerivedDefaultsFailure : URuntimeDerivedDefaultsBase\n{\n"
			" int Zero = 0;\n default Value = 100 / Zero;\n}\n"))));
		TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 1);
		TestRunner->AddExpectedError(TEXT("Angelscript: "), EAutomationExpectedErrorFlags::Exact, 1);
		TestRunner->AddExpectedError(TEXT("URuntimeDerivedDefaultsFailure::__InitDefaults()"), EAutomationExpectedErrorFlags::Contains, 1);
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsFalse(Runtime.IsReady(), TEXT("A failing derived CDO default statement must reject the generation")));
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeDerivedDefaultsBase"))));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeDerivedDefaultsFailure"))));
		ASSERT_THAT(IsNull(FindObject<UPackage>(nullptr, *Fixture.Request().ScriptPackageName)));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("URuntimeDerivedDefaultsFailure")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(FailedBaseDefaultsSkipDerivedDefaultsAndRetireRoutes)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeBaseDefaultsFailure\n{\n UPROPERTY()\n int Value = 7;\n"
			" int Zero = 0;\n default Value = 100 / Zero;\n}\n"
			"class URuntimeSkippedDerivedDefaults : URuntimeBaseDefaultsFailure\n{\n"
			" UPROPERTY()\n int Marker = 0;\n default Marker = 99;\n"
			" UFUNCTION()\n int Read() { return Marker; }\n}\n"))));
		TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 2);
		TestRunner->AddExpectedError(TEXT("Angelscript: "), EAutomationExpectedErrorFlags::Exact, 2);
		TestRunner->AddExpectedError(TEXT("URuntimeBaseDefaultsFailure::__InitDefaults()"), EAutomationExpectedErrorFlags::Contains, 2);
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		// Inspect the private materialized CDO independently of publication status.
		UASClass* MaterializedChild = nullptr;
		for (UASClass* Class : TObjectRange<UASClass>())
			if (Class->GetName() == TEXT("URuntimeSkippedDerivedDefaults")
				&& Class->GetOutermost()->GetName().StartsWith(Fixture.Request().ScriptPackageName)) MaterializedChild = Class;
		ASSERT_THAT(IsNotNull(MaterializedChild, TEXT("The failure must follow real class and CDO materialization")));
		UObject* CDO = MaterializedChild->GetDefaultObject(false);
		ASSERT_THAT(IsNotNull(CDO));
		FIntProperty* Marker = FindFProperty<FIntProperty>(MaterializedChild, TEXT("Marker"));
		ASSERT_THAT(IsNotNull(Marker));
		ASSERT_THAT(AreEqual(0, Marker->GetPropertyValue_InContainer(CDO), TEXT("A base defaults exception must stop the derived defaults chain")));
		ASSERT_THAT(IsFalse(Runtime.IsReady()));
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(IsNull(MaterializedChild->ScriptTypePtr));
		ASSERT_THAT(IsNull(MaterializedChild->OwnerScriptEngine));
		ASSERT_THAT(IsFalse(MaterializedChild->IsRooted()));
		ASSERT_THAT(IsFalse(MaterializedChild->GetOutermost()->IsRooted()));
		for (TFieldIterator<UFunction> It(MaterializedChild, EFieldIteratorFlags::ExcludeSuper); It; ++It)
			if (UASFunction* Function = Cast<UASFunction>(*It)) ASSERT_THAT(IsNull(Function->ScriptFunction));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeBaseDefaultsFailure"))));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeSkippedDerivedDefaults"))));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("URuntimeBaseDefaultsFailure")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(CdoConstructorFailureRollsBackAndCanRetry)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeFailingConstructor\n{\n UPROPERTY()\n int Value = 7;\n"
			" URuntimeFailingConstructor() { int Zero = 0; Value = 100 / Zero; }\n"
			" UFUNCTION()\n int Read() { return Value; }\n}\n"))));
		// Preserve the actual script exception logs while requiring failure to
		// propagate through the Runtime transaction, rather than only logging it.
		TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 1);
		TestRunner->AddExpectedError(TEXT("Angelscript: "), EAutomationExpectedErrorFlags::Exact, 1);
		TestRunner->AddExpectedError(TEXT("URuntimeFailingConstructor::URuntimeFailingConstructor()"), EAutomationExpectedErrorFlags::Contains, 1);
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsFalse(Runtime.IsReady(), TEXT("A failing script CDO constructor must not publish a ready generation")));
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
		ASSERT_THAT(IsNull(FindObject<UPackage>(nullptr, *Fixture.Request().ScriptPackageName)));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeFailingConstructor"))));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("URuntimeFailingConstructor")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));

		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeFailingConstructor\n{\n UPROPERTY()\n int Value = 19;\n"
			" URuntimeFailingConstructor() {}\n UFUNCTION()\n int Read() { return Value; }\n}\n"))));
		Runtime.Stop();
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().IsEmpty()));
		ASSERT_THAT(AreEqual(uint32(2), Runtime.GetNativeEngineCreateCount()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
		ASSERT_THAT(AreEqual(1, Runtime.GetPublishedModuleCount()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeFailingConstructor"));
		ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Read = Class->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Object->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(19, Result.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(DefaultsConstructorAndReflectedWritesShareInstanceStorage)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimePropertyObject\n"
			"{\n"
			" UPROPERTY()\n"
			" int Value = 17;\n"
			" URuntimePropertyObject() { Value += 5; }\n"
			" UFUNCTION()\n"
			" int Add(int Delta) { Value += Delta; return Value; }\n"
			"}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimePropertyObject"));
		ASSERT_THAT(IsNotNull(Class));
		FIntProperty* Value = FindFProperty<FIntProperty>(Class, TEXT("Value"));
		ASSERT_THAT(IsNotNull(Value));
		const int32 DefaultValue = Value->GetPropertyValue_InContainer(Class->GetDefaultObject());
		ASSERT_THAT(AreEqual(22, DefaultValue, *FString::Printf(TEXT("CDO Value=%d; expected member initialization 17 then constructor +5"), DefaultValue)));
		TStrongObjectPtr<UObject> First(NewObject<UObject>(GetTransientPackage(), Class));
		TStrongObjectPtr<UObject> Second(NewObject<UObject>(GetTransientPackage(), Class));
		ASSERT_THAT(IsNotNull(First.Get()));
		ASSERT_THAT(IsNotNull(Second.Get()));
		ASSERT_THAT(AreEqual(22, Value->GetPropertyValue_InContainer(First.Get()), TEXT("Instance construction runs once")));
		UFunction* Add = Class->FindFunctionByName(TEXT("Add"));
		ASSERT_THAT(IsNotNull(Add));
		struct FParameters { int32 Delta; int32 ReturnValue; } Parameters{8, MIN_int32};
		First->ProcessEvent(Add, &Parameters);
		ASSERT_THAT(AreEqual(30, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(30, Value->GetPropertyValue_InContainer(First.Get())));
		Value->SetPropertyValue_InContainer(First.Get(), 50);
		Parameters = {-7, MIN_int32};
		First->ProcessEvent(Add, &Parameters);
		ASSERT_THAT(AreEqual(43, Parameters.ReturnValue, TEXT("Script observes a native reflected write")));
		ASSERT_THAT(AreEqual(43, Value->GetPropertyValue_InContainer(First.Get())));
		ASSERT_THAT(AreEqual(22, Value->GetPropertyValue_InContainer(Second.Get()), TEXT("Instances do not share property storage")));
		ASSERT_THAT(AreEqual(22, Value->GetPropertyValue_InContainer(Class->GetDefaultObject()), TEXT("Instance writes do not mutate the CDO")));

		UPackage* BlueprintPackage = CreatePackage(*(TEXT("/Temp/RuntimePropertyBlueprint_") + Fixture.Id));
		BlueprintPackage->SetFlags(RF_Transient);
		TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(Class, BlueprintPackage,
			FName(*(TEXT("BP_RuntimeProperty_") + Fixture.Id)), BPTYPE_Normal,
			UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("RuntimeObjectSemantics")));
		ASSERT_THAT(IsNotNull(Blueprint.Get()));
		FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
		ASSERT_THAT(IsNotNull(Blueprint->GeneratedClass));
		ASSERT_THAT(IsTrue(Blueprint->Status != BS_Error));
		Value->SetPropertyValue_InContainer(Blueprint->GeneratedClass->GetDefaultObject(), 99);
		TStrongObjectPtr<UObject> BlueprintInstance(NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass));
		ASSERT_THAT(AreEqual(99, Value->GetPropertyValue_InContainer(BlueprintInstance.Get()), TEXT("Blueprint defaults survive native instance construction")));
		Parameters = {1, MIN_int32};
		BlueprintInstance->ProcessEvent(Add, &Parameters);
		ASSERT_THAT(AreEqual(100, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(99, Value->GetPropertyValue_InContainer(Blueprint->GeneratedClass->GetDefaultObject())));

		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}


	TEST_METHOD(MemberDefaultsRunWithoutAnAuthoredConstructor)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeImplicitObject\n{\n"
			" UPROPERTY()\n int First = 17;\n"
			" UPROPERTY()\n int Second = First + 5;\n"
			" UFUNCTION()\n int Read() { return First * 100 + Second; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeImplicitObject"));
		ASSERT_THAT(IsNotNull(Class));
		FIntProperty* First = FindFProperty<FIntProperty>(Class, TEXT("First"));
		FIntProperty* Second = FindFProperty<FIntProperty>(Class, TEXT("Second"));
		ASSERT_THAT(IsNotNull(First));
		ASSERT_THAT(IsNotNull(Second));
		const int32 DefaultFirst = First->GetPropertyValue_InContainer(Class->GetDefaultObject());
		const int32 DefaultSecond = Second->GetPropertyValue_InContainer(Class->GetDefaultObject());
		ASSERT_THAT(AreEqual(17, DefaultFirst, *FString::Printf(TEXT("Implicit CDO First=%d, expected 17"), DefaultFirst)));
		ASSERT_THAT(AreEqual(22, DefaultSecond, *FString::Printf(TEXT("Implicit CDO Second=%d, expected earlier member +5"), DefaultSecond)));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		ASSERT_THAT(AreEqual(17, First->GetPropertyValue_InContainer(Object.Get())));
		ASSERT_THAT(AreEqual(22, Second->GetPropertyValue_InContainer(Object.Get())));
		UFunction* Read = Class->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Object->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(1722, Result.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(CrossModulePrivateBasePropertyRejectsDerivedAccess)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT("class URuntimePrivateBase { private int Hidden = 7; }"))));
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(TEXT(
			"class URuntimePrivateDerived : URuntimePrivateBase\n{\n UFUNCTION()\n int Read() { return Hidden; }\n}\n"), *(Fixture.Root / TEXT("ADerived.as")))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsFalse(Runtime.IsReady()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("inaccessible-member")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimePrivateBase"))));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimePrivateDerived"))));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(CrossModuleProtectedBasePropertyIsAvailableDuringDerivedConstruction)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeProtectedBase { protected int Value = 7; URuntimeProtectedBase() { Value += 3; } }"))));
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(TEXT(
			"class URuntimeProtectedDerived : URuntimeProtectedBase\n{\n"
			" int Other = Value + 5;\n URuntimeProtectedDerived() { Value += 2; Other += 1; }\n"
			" UFUNCTION()\n int Read() { return Value * 100 + Other; }\n}\n"), *(Fixture.Root / TEXT("ADerived.as")))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeProtectedDerived"));
		ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Read = Class->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Object->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(1216, Result.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(CrossModuleInheritanceUsesThePublishedBaseLayoutAndConstructor)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeFileBase\n{\n UPROPERTY()\n int Base = 7;\n"
			" URuntimeFileBase() { Base += 3; }\n}\n"))));
		// The dependent file sorts before Objects.as in source discovery.
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(TEXT(
			"class URuntimeFileDerived : URuntimeFileBase\n{\n"
			" UPROPERTY()\n int Derived = Base + 5;\n"
			" URuntimeFileDerived() { Base += 2; Derived += 1; }\n"
			" UFUNCTION()\n int Read() { return Base * 100 + Derived; }\n}\n"), *(Fixture.Root / TEXT("ADerived.as")))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		ASSERT_THAT(AreEqual(2, Runtime.GetPublishedModuleCount()));
		UClass* BaseClass = Runtime.FindScriptClass(TEXT("URuntimeFileBase"));
		UClass* DerivedClass = Runtime.FindScriptClass(TEXT("URuntimeFileDerived"));
		ASSERT_THAT(IsNotNull(BaseClass));
		ASSERT_THAT(IsNotNull(DerivedClass));
		ASSERT_THAT(IsTrue(DerivedClass->GetSuperClass() == BaseClass));
		FIntProperty* Base = FindFProperty<FIntProperty>(DerivedClass, TEXT("Base"));
		FIntProperty* Derived = FindFProperty<FIntProperty>(DerivedClass, TEXT("Derived"));
		ASSERT_THAT(IsNotNull(Base));
		ASSERT_THAT(IsNotNull(Derived));
		ASSERT_THAT(AreEqual(10, Base->GetPropertyValue_InContainer(BaseClass->GetDefaultObject())));
		ASSERT_THAT(AreEqual(12, Base->GetPropertyValue_InContainer(DerivedClass->GetDefaultObject())));
		ASSERT_THAT(AreEqual(16, Derived->GetPropertyValue_InContainer(DerivedClass->GetDefaultObject())));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), DerivedClass));
		UFunction* Read = DerivedClass->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Object->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(1216, Result.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(InheritedConstructionRunsBaseThenDerivedDefaultsAndBody)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeConstructionBase\n{\n"
			" UPROPERTY()\n int Base = 7;\n"
			" URuntimeConstructionBase() { Base += 3; }\n}\n"
			"class URuntimeConstructionDerived : URuntimeConstructionBase\n{\n"
			" UPROPERTY()\n int Derived = Base + 5;\n"
			" URuntimeConstructionDerived() { Base += 2; Derived += 1; }\n"
			" UFUNCTION()\n int Read() { return Base * 100 + Derived; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* BaseClass = Runtime.FindScriptClass(TEXT("URuntimeConstructionBase"));
		UClass* DerivedClass = Runtime.FindScriptClass(TEXT("URuntimeConstructionDerived"));
		ASSERT_THAT(IsNotNull(BaseClass));
		ASSERT_THAT(IsNotNull(DerivedClass));
		ASSERT_THAT(IsTrue(DerivedClass->IsChildOf(BaseClass)));
		FIntProperty* Base = FindFProperty<FIntProperty>(DerivedClass, TEXT("Base"));
		FIntProperty* Derived = FindFProperty<FIntProperty>(DerivedClass, TEXT("Derived"));
		ASSERT_THAT(IsNotNull(Base));
		ASSERT_THAT(IsNotNull(Derived));
		ASSERT_THAT(AreEqual(12, Base->GetPropertyValue_InContainer(DerivedClass->GetDefaultObject())));
		ASSERT_THAT(AreEqual(16, Derived->GetPropertyValue_InContainer(DerivedClass->GetDefaultObject())));
		ASSERT_THAT(AreEqual(10, Base->GetPropertyValue_InContainer(BaseClass->GetDefaultObject())));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), DerivedClass));
		UFunction* Read = DerivedClass->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Object->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(1216, Result.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}


	TEST_METHOD(InheritedScriptDestructorsRunDerivedThenBaseDuringGc)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"int DestructionOrder;\n"
			"class URuntimeDestructorBase { ~URuntimeDestructorBase() { DestructionOrder = DestructionOrder * 10 + 1; } }\n"
			"class URuntimeDestructorDerived : URuntimeDestructorBase { ~URuntimeDestructorDerived() { DestructionOrder = DestructionOrder * 10 + 2; } }\n"
			"class URuntimeDestructorReader { UFUNCTION()\n int Read() { return DestructionOrder; } }\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* TargetClass = Runtime.FindScriptClass(TEXT("URuntimeDestructorDerived"));
		UClass* ReaderClass = Runtime.FindScriptClass(TEXT("URuntimeDestructorReader"));
		ASSERT_THAT(IsNotNull(TargetClass));
		ASSERT_THAT(IsNotNull(ReaderClass));
		TStrongObjectPtr<UObject> Reader(NewObject<UObject>(GetTransientPackage(), ReaderClass));
		TWeakObjectPtr<UObject> Target(NewObject<UObject>(GetTransientPackage(), TargetClass));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(Target.IsValid()));
		UFunction* Read = ReaderClass->FindFunctionByName(TEXT("Read"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Reader->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(21, Result.ReturnValue, TEXT("The derived destructor runs before the base destructor")));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(ReflectedReferenceKeepsTargetAliveUntilCleared)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeGcLeaf\n"
			"{\n"
			" UPROPERTY()\n"
			" int Value;\n"
			"}\n"
			"class URuntimeGcOwner\n"
			"{\n"
			" UPROPERTY()\n"
			" URuntimeGcLeaf@ Target;\n"
			" UFUNCTION()\n"
			" int ReadTarget() { return Target.Value; }\n"
			"}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* LeafClass = Runtime.FindScriptClass(TEXT("URuntimeGcLeaf"));
		UClass* OwnerClass = Runtime.FindScriptClass(TEXT("URuntimeGcOwner"));
		ASSERT_THAT(IsNotNull(LeafClass));
		ASSERT_THAT(IsNotNull(OwnerClass));
		FObjectProperty* Target = FindFProperty<FObjectProperty>(OwnerClass, TEXT("Target"));
		FIntProperty* Value = FindFProperty<FIntProperty>(LeafClass, TEXT("Value"));
		ASSERT_THAT(IsNotNull(Target));
		ASSERT_THAT(IsNotNull(Value));
		ASSERT_THAT(IsTrue(Target->PropertyClass == LeafClass, TEXT("The reflected reference retains its declared script class")));
		TStrongObjectPtr<UObject> Owner(NewObject<UObject>(GetTransientPackage(), OwnerClass));
		UObject* Leaf = NewObject<UObject>(GetTransientPackage(), LeafClass);
		ASSERT_THAT(IsNotNull(Owner.Get()));
		ASSERT_THAT(IsNotNull(Leaf));
		Value->SetPropertyValue_InContainer(Leaf, 53);
		Target->SetObjectPropertyValue_InContainer(Owner.Get(), Leaf);
		TWeakObjectPtr<UObject> WeakLeaf(Leaf);
		Leaf = nullptr;
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(WeakLeaf.IsValid(), TEXT("Only the rooted owner's UPROPERTY retains the target")));
		ASSERT_THAT(IsTrue(Target->GetObjectPropertyValue_InContainer(Owner.Get()) == WeakLeaf.Get()));
		UFunction* Read = OwnerClass->FindFunctionByName(TEXT("ReadTarget"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Owner->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(53, Result.ReturnValue, TEXT("The script can read the retained target after GC")));
		Target->SetObjectPropertyValue_InContainer(Owner.Get(), nullptr);
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(WeakLeaf.IsValid(), TEXT("Clearing the last reflected reference permits collection")));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
	TEST_METHOD(UnreachableInstancesRunScriptDestructorsOnce)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"int RuntimeDestructionCount;\n"
			"class URuntimeDestructionTarget\n"
			"{\n"
			" ~URuntimeDestructionTarget() { RuntimeDestructionCount = RuntimeDestructionCount + 1; }\n"
			"}\n"
			"class URuntimeDestructionReader\n"
			"{\n"
			" UFUNCTION()\n"
			" int ReadCount() { return RuntimeDestructionCount; }\n"
			"}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* TargetClass = Runtime.FindScriptClass(TEXT("URuntimeDestructionTarget"));
		UClass* ReaderClass = Runtime.FindScriptClass(TEXT("URuntimeDestructionReader"));
		ASSERT_THAT(IsNotNull(TargetClass));
		ASSERT_THAT(IsNotNull(ReaderClass));
		TStrongObjectPtr<UObject> Reader(NewObject<UObject>(GetTransientPackage(), ReaderClass));
		TStrongObjectPtr<UObject> Retained(NewObject<UObject>(GetTransientPackage(), TargetClass));
		TWeakObjectPtr<UObject> Unretained(NewObject<UObject>(GetTransientPackage(), TargetClass));
		UFunction* Read = ReaderClass->FindFunctionByName(TEXT("ReadCount"));
		ASSERT_THAT(IsNotNull(Read));
		const auto ReadCount = [&]()
		{
			struct FResult { int32 ReturnValue; } Result{MIN_int32};
			Reader->ProcessEvent(Read, &Result);
			return Result.ReturnValue;
		};
		ASSERT_THAT(AreEqual(0, ReadCount()));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(Unretained.IsValid()));
		ASSERT_THAT(AreEqual(1, ReadCount(), TEXT("Only the unreachable instance executes its script destructor")));
		Retained.Reset();
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(2, ReadCount()));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(2, ReadCount(), TEXT("Repeated collection does not execute destructors twice")));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(StoppingOneRuntimeDetachesItsGcCallbackAndPreservesTheOther)
	{
		FRuntimeObjectFixture FixtureA, FixtureB;
		const FString Code = TEXT("int RuntimeDestructionCount; class URuntimeOwnedTarget { ~URuntimeOwnedTarget() { RuntimeDestructionCount += 1; } }");
		ASSERT_THAT(IsTrue(FixtureA.Write(Code)));
		ASSERT_THAT(IsTrue(FixtureB.Write(Code)));
		FAngelscriptRuntime A, B;
		A.Start(FixtureA.Request());
		B.Start(FixtureB.Request());
		ASSERT_THAT(IsTrue(A.IsReady(), *A.GetDiagnostic()));
		ASSERT_THAT(IsTrue(B.IsReady(), *B.GetDiagnostic()));
		TStrongObjectPtr<UObject> TargetA(NewObject<UObject>(GetTransientPackage(), A.FindScriptClass(TEXT("URuntimeOwnedTarget"))));
		TStrongObjectPtr<UObject> TargetB(NewObject<UObject>(GetTransientPackage(), B.FindScriptClass(TEXT("URuntimeOwnedTarget"))));
		auto* EngineA = static_cast<asCScriptEngine*>(A.GetScriptEngine());
		auto* EngineB = static_cast<asCScriptEngine*>(B.GetScriptEngine());
		auto* GlobalA = EngineA->FindGlobalProperty("", "RuntimeDestructionCount");
		auto* GlobalB = EngineB->FindGlobalProperty("", "RuntimeDestructionCount");
		ASSERT_THAT(IsNotNull(GlobalA));
		ASSERT_THAT(IsNotNull(GlobalB));
		void* CellA = nullptr;
		void* CellB = nullptr;
		const auto LeaseA = EngineA->AcquireBoundGlobalStorage(GlobalA->GetStableKey(), CellA);
		const auto LeaseB = EngineB->AcquireBoundGlobalStorage(GlobalB->GetStableKey(), CellB);
		ASSERT_THAT(IsTrue(bool(LeaseA) && bool(LeaseB)));
		ASSERT_THAT(IsTrue(CellA != CellB));
		ASSERT_THAT(AreEqual(0, *static_cast<int32*>(CellA)));
		ASSERT_THAT(AreEqual(0, *static_cast<int32*>(CellB)));
		A.Stop();
		const int32 StoppedCount = *static_cast<int32*>(CellA);
		TWeakObjectPtr<UObject> WeakA(TargetA.Get()), WeakB(TargetB.Get());
		TargetA.Reset();
		TargetB.Reset();
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(WeakA.IsValid()));
		ASSERT_THAT(IsFalse(WeakB.IsValid()));
		ASSERT_THAT(AreEqual(StoppedCount, *static_cast<int32*>(CellA), TEXT("A stopped Runtime no longer participates in later GC")));
		ASSERT_THAT(AreEqual(1, *static_cast<int32*>(CellB), TEXT("The remaining Runtime dispatches its own destructor once")));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(1, *static_cast<int32*>(CellB)));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

};
#endif
