#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRuntimeClassValueFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/class-values") / Id);
		bool Write(const TCHAR* Code = TEXT("class URuntimeClassValue { UFUNCTION() UClass Read() { return URuntimeClassValue::StaticClass(); } }")) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true) && FFileHelper::SaveStringToFile(Code, *(Root / TEXT("ClassValues.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true}; Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptClassValues_") + Id; return Result;
		}
	};
}

struct FBindFixture_RuntimeClassValueTests_ClassValues_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void VerifyRead(UObject* Object, UClass* Expected)
	{
		UFunction* Read = Object->FindFunction(TEXT("Read")); ASSERT_THAT(IsNotNull(Read));
		struct FParameters { UClass* ReturnValue = UObject::StaticClass(); } Parameters;
		Object->ProcessEvent(Read, &Parameters); ASSERT_THAT(IsTrue(Parameters.ReturnValue == Expected));
	}
	void StaticClassReturnsThePublishedScriptClass()
	{
		FRuntimeClassValueFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Write()));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeClassValue")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		VerifyRead(Object.Get(), Class);
	}
	void IdenticalSourceUsesEachRuntimesOwnClassValue()
	{
		FRuntimeClassValueFixture FixtureA, FixtureB; ASSERT_THAT(IsTrue(FixtureA.Write())); ASSERT_THAT(IsTrue(FixtureB.Write()));
		FAngelscriptRuntime A, B; A.Start(FixtureA.Request()); B.Start(FixtureB.Request());
		ASSERT_THAT(IsTrue(A.IsReady(), *A.GetDiagnostic())); ASSERT_THAT(IsTrue(B.IsReady(), *B.GetDiagnostic()));
		UClass* ClassA = A.FindScriptClass(TEXT("URuntimeClassValue")); UClass* ClassB = B.FindScriptClass(TEXT("URuntimeClassValue"));
		ASSERT_THAT(IsNotNull(ClassA)); ASSERT_THAT(IsNotNull(ClassB)); ASSERT_THAT(IsTrue(ClassA != ClassB));
		TStrongObjectPtr<UObject> ObjectA(NewObject<UObject>(GetTransientPackage(), ClassA)), ObjectB(NewObject<UObject>(GetTransientPackage(), ClassB));
		VerifyRead(ObjectA.Get(), ClassA); VerifyRead(ObjectB.Get(), ClassB);
		A.Stop(); VerifyRead(ObjectB.Get(), ClassB);
	}
	void ScriptStaticClassCreatesTheGeneratedNativeObject()
	{
		FRuntimeClassValueFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeClassProduct { UPROPERTY() int Value = 37; }"
			"class URuntimeClassFactory { UFUNCTION() UObject Create() { return NewObject(nullptr, URuntimeClassProduct::StaticClass()); } }"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* FactoryClass = Runtime.FindScriptClass(TEXT("URuntimeClassFactory")); UClass* ProductClass = Runtime.FindScriptClass(TEXT("URuntimeClassProduct"));
		ASSERT_THAT(IsNotNull(FactoryClass)); ASSERT_THAT(IsNotNull(ProductClass));
		TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), FactoryClass));
		UFunction* Create = FactoryClass->FindFunctionByName(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		struct FParameters { UObject* ReturnValue = nullptr; } Parameters;
		Factory->ProcessEvent(Create, &Parameters); ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
		TStrongObjectPtr<UObject> Product(Parameters.ReturnValue); ASSERT_THAT(IsTrue(Product->GetClass() == ProductClass));
		FIntProperty* Value = FindFProperty<FIntProperty>(ProductClass, TEXT("Value")); ASSERT_THAT(IsNotNull(Value));
		ASSERT_THAT(AreEqual(37, Value->GetPropertyValue_InContainer(Product.Get())));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ClassValues.StaticClassReturnsThePublishedScriptClass", "[Bindings][ClassValues]")
{
	FBindFixture_RuntimeClassValueTests_ClassValues_0 FixtureInstance;
	FixtureInstance.StaticClassReturnsThePublishedScriptClass();
}
TEST_CASE("AngelscriptBind.Bindings.ClassValues.IdenticalSourceUsesEachRuntimesOwnClassValue", "[Bindings][ClassValues]")
{
	FBindFixture_RuntimeClassValueTests_ClassValues_0 FixtureInstance;
	FixtureInstance.IdenticalSourceUsesEachRuntimesOwnClassValue();
}
TEST_CASE("AngelscriptBind.Bindings.ClassValues.ScriptStaticClassCreatesTheGeneratedNativeObject", "[Bindings][ClassValues]")
{
	FBindFixture_RuntimeClassValueTests_ClassValues_0 FixtureInstance;
	FixtureInstance.ScriptStaticClassCreatesTheGeneratedNativeObject();
}

#endif
