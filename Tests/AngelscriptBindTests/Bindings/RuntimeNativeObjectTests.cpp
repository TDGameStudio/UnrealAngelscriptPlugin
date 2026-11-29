#include "BindTestHarness.h"
#include "Components/SceneComponent.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRuntimeNativeObjectFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/native-objects") / Id);
		bool Write(const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / TEXT("NativeObjects.as")));
		}
		bool WriteFactory(const TCHAR* Body = TEXT("return NewObject(Outer, Class, Name, bTransient);")) const
		{
			return Write(FString(TEXT(
				"class URuntimeNativeFactory\n{\n UFUNCTION()\n"
				" UObject Create(UObject Outer, const TSubclassOf<UObject>& Class, FName Name, bool bTransient)\n { "))
				+ Body + TEXT(" }\n}\n"));
		}
		bool WriteKeeper() const
		{
			return Write(TEXT(
				"class URuntimeNativeKeeper\n{\n UPROPERTY()\n UObject Kept;\n"
				" UFUNCTION()\n void Create(UObject Outer, const TSubclassOf<UObject>& Class, FName Name)\n"
				" { Kept = NewObject(Outer, Class, Name, true); }\n"
				" UFUNCTION()\n void Clear() { Kept = nullptr; }\n}\n"));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true};
			Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptNativeObject_") + Id;
			return Result;
		}
	};
	struct FRuntimeNativeObjectParameters
	{
		UObject* Outer;
		TSubclassOf<UObject> Class;
		FName Name;
		bool bTransient;
		UObject* ReturnValue = nullptr;
	};
	struct FRuntimeNativeKeeperParameters
	{
		UObject* Outer;
		TSubclassOf<UObject> Class;
		FName Name;
	};
}

struct FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void NewObjectPreservesNativeClassOuterNameAndFlags()
	{
		FRuntimeNativeObjectFixture Fixture; ASSERT_THAT(IsTrue(Fixture.WriteFactory()));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeFactory")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Create = Class->FindFunctionByName(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		ASSERT_THAT(AreEqual(int32(sizeof(FRuntimeNativeObjectParameters)), int32(Create->ParmsSize)));
		TStrongObjectPtr<UObject> Outer(NewObject<USceneComponent>());
		const FName Name(*(TEXT("NativeCreated_") + Fixture.Id));
		FRuntimeNativeObjectParameters Parameters{Outer.Get(), USceneComponent::StaticClass(), Name, true};
		Factory->ProcessEvent(Create, &Parameters);
		ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
		TStrongObjectPtr<UObject> Created(Parameters.ReturnValue);
		ASSERT_THAT(IsTrue(Created->GetClass() == USceneComponent::StaticClass()));
		ASSERT_THAT(IsTrue(Created->GetOuter() == Outer.Get()));
		ASSERT_THAT(AreEqual(Name, Created->GetFName()));
		ASSERT_THAT(IsTrue(Created->HasAnyFlags(RF_Transient)));
		Runtime.Stop();
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(IsValid(Created.Get())));
		ASSERT_THAT(AreEqual(Name, Created->GetFName()));
		TWeakObjectPtr<UObject> Weak(Created.Get());
		Created.Reset(); Parameters.ReturnValue = nullptr;
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(Weak.IsValid()));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	void ParameterStructInvocationCopiesNativeValuesWithoutChangingCallerStorage()
	{
		FRuntimeNativeObjectFixture Fixture; ASSERT_THAT(IsTrue(Fixture.WriteFactory()));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeFactory")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), Class));
		auto* Create = Cast<UASFunction>(Class->FindFunctionByName(TEXT("Create"))); ASSERT_THAT(IsNotNull(Create));
		TStrongObjectPtr<UObject> Outer(NewObject<USceneComponent>());
		const FName Name(*(TEXT("NativeParms_") + Fixture.Id));
		FRuntimeNativeObjectParameters Parameters{Outer.Get(), USceneComponent::StaticClass(), Name, true};
		Create->RuntimeCallEvent(Factory.Get(), &Parameters);
		ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
		TStrongObjectPtr<UObject> Created(Parameters.ReturnValue);
		ASSERT_THAT(IsTrue(Created->GetClass() == USceneComponent::StaticClass()));
		ASSERT_THAT(IsTrue(Created->GetOuter() == Outer.Get()));
		ASSERT_THAT(AreEqual(Name, Created->GetFName()));
		ASSERT_THAT(AreEqual(Name, Parameters.Name));
		ASSERT_THAT(IsTrue(Parameters.Class.Get() == USceneComponent::StaticClass()));
		ASSERT_THAT(IsTrue(Parameters.Outer == Outer.Get()));
		Runtime.Stop();
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(IsValid(Created.Get())));
	}

	void NullOuterUsesTransientPackageAndForcesTransient()
	{
		FRuntimeNativeObjectFixture Fixture; ASSERT_THAT(IsTrue(Fixture.WriteFactory()));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeFactory")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Create = Class->FindFunctionByName(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		FRuntimeNativeObjectParameters Parameters{nullptr, USceneComponent::StaticClass(), FName(*(TEXT("NullOuter_") + Fixture.Id)), false};
		Factory->ProcessEvent(Create, &Parameters);
		ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
		TStrongObjectPtr<UObject> Created(Parameters.ReturnValue);
		ASSERT_THAT(IsTrue(Created->GetOuter() == GetTransientPackage()));
		ASSERT_THAT(IsTrue(Created->HasAnyFlags(RF_Transient)));
	}

	void ReflectedReferenceKeepsNativeObjectAliveUntilCleared()
	{
		FRuntimeNativeObjectFixture Fixture; ASSERT_THAT(IsTrue(Fixture.WriteKeeper()));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeKeeper")); ASSERT_THAT(IsNotNull(Class));
		FObjectProperty* Kept = FindFProperty<FObjectProperty>(Class, TEXT("Kept")); ASSERT_THAT(IsNotNull(Kept));
		ASSERT_THAT(IsTrue(Kept->PropertyClass == UObject::StaticClass()));
		TStrongObjectPtr<UObject> Keeper(NewObject<UObject>(GetTransientPackage(), Class));
		TStrongObjectPtr<UObject> Outer(NewObject<USceneComponent>());
		UFunction* Create = Class->FindFunctionByName(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		UFunction* Clear = Class->FindFunctionByName(TEXT("Clear")); ASSERT_THAT(IsNotNull(Clear));
		FRuntimeNativeKeeperParameters Parameters{Outer.Get(), USceneComponent::StaticClass(), FName(*(TEXT("KeptNative_") + Fixture.Id))};
		Keeper->ProcessEvent(Create, &Parameters);
		TWeakObjectPtr<UObject> Weak(Kept->GetObjectPropertyValue_InContainer(Keeper.Get()));
		ASSERT_THAT(IsTrue(Weak.IsValid()));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(Weak.IsValid(), TEXT("The reflected script property must retain the native UObject")));
		Keeper->ProcessEvent(Clear, nullptr);
		ASSERT_THAT(IsNull(Kept->GetObjectPropertyValue_InContainer(Keeper.Get())));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(Weak.IsValid(), TEXT("The native Outer alone must not keep its child alive")));
	}

	void StopPreservesNativeReferencesWithoutKeepingSdkRoutes()
	{
		FRuntimeNativeObjectFixture Fixture; ASSERT_THAT(IsTrue(Fixture.WriteKeeper()));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeKeeper")); ASSERT_THAT(IsNotNull(Class));
		FObjectProperty* Kept = FindFProperty<FObjectProperty>(Class, TEXT("Kept")); ASSERT_THAT(IsNotNull(Kept));
		TStrongObjectPtr<UObject> Keeper(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Create = Class->FindFunctionByName(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		FRuntimeNativeKeeperParameters Parameters{GetTransientPackage(), USceneComponent::StaticClass(), FName(*(TEXT("StopNative_") + Fixture.Id))};
		Keeper->ProcessEvent(Create, &Parameters);
		TWeakObjectPtr<UObject> Weak(Kept->GetObjectPropertyValue_InContainer(Keeper.Get())); ASSERT_THAT(IsTrue(Weak.IsValid()));
		Runtime.Stop();
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(IsNull(CastChecked<UASClass>(Class)->ScriptTypePtr));
		ASSERT_THAT(IsNull(CastChecked<UASClass>(Class)->OwnerScriptEngine));
		ASSERT_THAT(IsNull(CastChecked<UASFunction>(Create)->ScriptFunction));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(Weak.IsValid(), TEXT("A surviving UE instance retains its reflected native references after Stop")));
		Kept->SetObjectPropertyValue_InContainer(Keeper.Get(), nullptr);
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(Weak.IsValid()));
	}

	void StoppingOneRuntimePreservesOtherNativeFactoryCalls()
	{
		FRuntimeNativeObjectFixture FixtureA, FixtureB;
		ASSERT_THAT(IsTrue(FixtureA.WriteFactory())); ASSERT_THAT(IsTrue(FixtureB.WriteFactory()));
		FAngelscriptRuntime A, B; A.Start(FixtureA.Request()); B.Start(FixtureB.Request());
		ASSERT_THAT(IsTrue(A.IsReady(), *A.GetDiagnostic())); ASSERT_THAT(IsTrue(B.IsReady(), *B.GetDiagnostic()));
		UClass* ClassA = A.FindScriptClass(TEXT("URuntimeNativeFactory"));
		UClass* ClassB = B.FindScriptClass(TEXT("URuntimeNativeFactory"));
		ASSERT_THAT(IsNotNull(ClassA)); ASSERT_THAT(IsNotNull(ClassB)); ASSERT_THAT(IsTrue(ClassA != ClassB));
		TStrongObjectPtr<UObject> FactoryA(NewObject<UObject>(GetTransientPackage(), ClassA));
		TStrongObjectPtr<UObject> FactoryB(NewObject<UObject>(GetTransientPackage(), ClassB));
		UFunction* CreateA = ClassA->FindFunctionByName(TEXT("Create"));
		UFunction* CreateB = ClassB->FindFunctionByName(TEXT("Create"));
		ASSERT_THAT(IsNotNull(CreateA)); ASSERT_THAT(IsNotNull(CreateB));
		FRuntimeNativeObjectParameters InputA{nullptr, USceneComponent::StaticClass(), FName(*(TEXT("RuntimeA_") + FixtureA.Id)), true};
		FactoryA->ProcessEvent(CreateA, &InputA); ASSERT_THAT(IsNotNull(InputA.ReturnValue));
		TStrongObjectPtr<UObject> CreatedA(InputA.ReturnValue);
		A.Stop();
		FRuntimeNativeObjectParameters InputB{nullptr, USceneComponent::StaticClass(), FName(*(TEXT("RuntimeB_") + FixtureB.Id)), true};
		FactoryB->ProcessEvent(CreateB, &InputB); ASSERT_THAT(IsNotNull(InputB.ReturnValue));
		TStrongObjectPtr<UObject> CreatedB(InputB.ReturnValue);
		ASSERT_THAT(IsTrue(B.IsReady())); ASSERT_THAT(IsTrue(CreatedA.Get() != CreatedB.Get()));
		ASSERT_THAT(AreEqual(InputA.Name, CreatedA->GetFName())); ASSERT_THAT(AreEqual(InputB.Name, CreatedB->GetFName()));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	void NullClassRaisesExceptionWithoutCreatingObjectAndCanRecover()
	{
		FRuntimeNativeObjectFixture Fixture; ASSERT_THAT(IsTrue(Fixture.WriteFactory()));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeFactory")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), Class));
		TStrongObjectPtr<UObject> Outer(NewObject<USceneComponent>());
		UFunction* Create = Class->FindFunctionByName(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		const FName Name(*(TEXT("InvalidNative_") + Fixture.Id));
		TestRunner->AddExpectedError(TEXT("Angelscript: Class was nullptr."), EAutomationExpectedErrorFlags::Exact, 1);
		TestRunner->AddExpectedError(TEXT("Angelscript: "), EAutomationExpectedErrorFlags::Exact, 1);
		TestRunner->AddExpectedError(TEXT("URuntimeNativeFactory::Create"), EAutomationExpectedErrorFlags::Contains, 1);
		FRuntimeNativeObjectParameters Parameters{Outer.Get(), nullptr, Name, false};
		Factory->ProcessEvent(Create, &Parameters);
		ASSERT_THAT(IsNull(Parameters.ReturnValue));
		ASSERT_THAT(IsNull(FindObjectFast<UObject>(Outer.Get(), Name)));
		Parameters.Class = USceneComponent::StaticClass();
		Factory->ProcessEvent(Create, &Parameters);
		ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
		TStrongObjectPtr<UObject> Created(Parameters.ReturnValue);
		ASSERT_THAT(IsTrue(Created->GetOuter() == Outer.Get())); ASSERT_THAT(AreEqual(Name, Created->GetFName()));
		ASSERT_THAT(IsTrue(Runtime.IsReady()));
	}

	void DefaultFactoryArgumentsUseGeneratedNameAndNonTransientFlag()
	{
		FRuntimeNativeObjectFixture Fixture; ASSERT_THAT(IsTrue(Fixture.WriteFactory(TEXT("return NewObject(Outer, Class);"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeFactory")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), Class));
		TStrongObjectPtr<UObject> Outer(NewObject<USceneComponent>());
		UFunction* Create = Class->FindFunctionByName(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		FRuntimeNativeObjectParameters Parameters{Outer.Get(), USceneComponent::StaticClass(), NAME_None, true};
		Factory->ProcessEvent(Create, &Parameters); ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
		TStrongObjectPtr<UObject> Created(Parameters.ReturnValue);
		ASSERT_THAT(IsTrue(Created->GetOuter() == Outer.Get()));
		ASSERT_THAT(IsFalse(Created->GetFName().IsNone()));
		ASSERT_THAT(IsFalse(Created->HasAnyFlags(RF_Transient), TEXT("The omitted bool argument defaults to false")));
	}

	void NativeStaticClassConvertsToSubclassForFactory()
	{
		FRuntimeNativeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.WriteFactory(TEXT("return NewObject(Outer, USceneComponent::StaticClass(), Name, bTransient);"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeFactory")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Create = Class->FindFunctionByName(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		FRuntimeNativeObjectParameters Parameters{nullptr, nullptr, FName(*(TEXT("StaticNative_") + Fixture.Id)), false};
		Factory->ProcessEvent(Create, &Parameters); ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
		TStrongObjectPtr<UObject> Created(Parameters.ReturnValue);
		ASSERT_THAT(IsTrue(Created->GetClass() == USceneComponent::StaticClass()));
		ASSERT_THAT(AreEqual(Parameters.Name, Created->GetFName()));
	}
};

TEST_CASE("AngelscriptBind.Bindings.NativeObjects.NewObjectPreservesNativeClassOuterNameAndFlags", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.NewObjectPreservesNativeClassOuterNameAndFlags();
}
TEST_CASE("AngelscriptBind.Bindings.NativeObjects.ParameterStructInvocationCopiesNativeValuesWithoutChangingCallerStorage", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.ParameterStructInvocationCopiesNativeValuesWithoutChangingCallerStorage();
}
TEST_CASE("AngelscriptBind.Bindings.NativeObjects.NullOuterUsesTransientPackageAndForcesTransient", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.NullOuterUsesTransientPackageAndForcesTransient();
}
TEST_CASE("AngelscriptBind.Bindings.NativeObjects.ReflectedReferenceKeepsNativeObjectAliveUntilCleared", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.ReflectedReferenceKeepsNativeObjectAliveUntilCleared();
}
TEST_CASE("AngelscriptBind.Bindings.NativeObjects.StopPreservesNativeReferencesWithoutKeepingSdkRoutes", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.StopPreservesNativeReferencesWithoutKeepingSdkRoutes();
}
TEST_CASE("AngelscriptBind.Bindings.NativeObjects.StoppingOneRuntimePreservesOtherNativeFactoryCalls", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.StoppingOneRuntimePreservesOtherNativeFactoryCalls();
}
TEST_CASE("AngelscriptBind.Bindings.NativeObjects.NullClassRaisesExceptionWithoutCreatingObjectAndCanRecover", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.NullClassRaisesExceptionWithoutCreatingObjectAndCanRecover();
}
TEST_CASE("AngelscriptBind.Bindings.NativeObjects.DefaultFactoryArgumentsUseGeneratedNameAndNonTransientFlag", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.DefaultFactoryArgumentsUseGeneratedNameAndNonTransientFlag();
}
TEST_CASE("AngelscriptBind.Bindings.NativeObjects.NativeStaticClassConvertsToSubclassForFactory", "[Bindings][NativeObjects]")
{
	FBindFixture_RuntimeNativeObjectTests_NativeObjects_0 FixtureInstance;
	FixtureInstance.NativeStaticClassConvertsToSubclassForFactory();
}

#endif
