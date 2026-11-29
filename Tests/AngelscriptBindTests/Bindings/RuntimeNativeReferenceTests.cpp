#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "ClassGenerator/ASClass.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRuntimeReferenceSource
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/native-references") / Id);
		bool Write(const TCHAR* Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true) && FFileHelper::SaveStringToFile(Code, *(Root / TEXT("NativeReferences.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true}; Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptNativeReferences_") + Id; return Result;
		}
	};
}

struct FBindFixture_RuntimeNativeReferenceTests_NativeReferences_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void VerifyPublishedClass(const TCHAR* Code, const TCHAR* Name, int32 Expected)
	{
		FRuntimeReferenceSource Source; ASSERT_THAT(IsTrue(Source.Write(Code)));
		FAngelscriptRuntime Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		auto* Class = Cast<UASClass>(Runtime.FindScriptClass(Name)); ASSERT_THAT(IsNotNull(Class));
		auto* Type = static_cast<asCObjectType*>(Class->ScriptTypePtr); ASSERT_THAT(IsNotNull(Type));
		ASSERT_THAT(IsTrue(bool(Type->flags & asOBJ_IMPLICIT_HANDLE))); ASSERT_THAT(IsTrue(bool(Type->flags & asOBJ_NOCOUNT)));
		asCObjectType* Root = Type; while (Root->derivedFrom) Root = Root->derivedFrom;
		ASSERT_THAT(IsTrue(Root->GetUserData() == UObject::StaticClass()));
		asCObjectProperty* Field = nullptr;
		for (asCObjectType* Current = Type; Current && Current != Root; Current = Current->derivedFrom)
			for (asUINT Index = 0; Index < Current->localProperties.GetLength(); ++Index)
				if (Current->localProperties[Index]->name == "Value") Field = Current->localProperties[Index];
		ASSERT_THAT(IsNotNull(Field));
		auto* Property = FindFProperty<FIntProperty>(Class, TEXT("Value")); ASSERT_THAT(IsNotNull(Property));
		ASSERT_THAT(AreEqual(Property->GetOffset_ForInternal(), Field->byteOffset));
		ASSERT_THAT(IsTrue(Field->byteOffset >= UObject::StaticClass()->GetPropertiesSize()));
		ASSERT_THAT(AreEqual(Expected, Property->GetPropertyValue_InContainer(Class->GetDefaultObject())));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class)); ASSERT_THAT(IsTrue(Object->GetClass() == Class));
		ASSERT_THAT(AreEqual(Expected, Property->GetPropertyValue_InContainer(Object.Get())));
	}
	void ExplicitNativeParentReachesThePublishedScriptType()
	{
		VerifyPublishedClass(TEXT("class URuntimeExplicitReference : UObject { UPROPERTY() int Value = 23; }"), TEXT("URuntimeExplicitReference"), 23);
	}
	void DefaultUObjectParentReachesThePublishedScriptType()
	{
		VerifyPublishedClass(TEXT("class URuntimeImplicitReference { UPROPERTY() int Value = 31; }"), TEXT("URuntimeImplicitReference"), 31);
	}
	void ScriptChildKeepsTheNativeParentAndPropertyLayout()
	{
		VerifyPublishedClass(TEXT("class URuntimeReferenceChild : URuntimeReferenceParent { } class URuntimeReferenceParent { UPROPERTY() int Value = 47; }"), TEXT("URuntimeReferenceChild"), 47);
	}
};

TEST_CASE("AngelscriptBind.Bindings.NativeReferences.ExplicitNativeParentReachesThePublishedScriptType", "[Bindings][NativeReferences]")
{
	FBindFixture_RuntimeNativeReferenceTests_NativeReferences_0 FixtureInstance;
	FixtureInstance.ExplicitNativeParentReachesThePublishedScriptType();
}
TEST_CASE("AngelscriptBind.Bindings.NativeReferences.DefaultUObjectParentReachesThePublishedScriptType", "[Bindings][NativeReferences]")
{
	FBindFixture_RuntimeNativeReferenceTests_NativeReferences_0 FixtureInstance;
	FixtureInstance.DefaultUObjectParentReachesThePublishedScriptType();
}
TEST_CASE("AngelscriptBind.Bindings.NativeReferences.ScriptChildKeepsTheNativeParentAndPropertyLayout", "[Bindings][NativeReferences]")
{
	FBindFixture_RuntimeNativeReferenceTests_NativeReferences_0 FixtureInstance;
	FixtureInstance.ScriptChildKeepsTheNativeParentAndPropertyLayout();
}

#endif
