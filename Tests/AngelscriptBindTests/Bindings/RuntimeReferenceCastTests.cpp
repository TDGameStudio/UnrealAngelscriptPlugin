#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "ClassGenerator/ASFunction.h"
#include "AngelscriptInclude.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRuntimeCastSource
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/reference-casts") / Id);
		bool Write() const
		{
			return IFileManager::Get().MakeDirectory(*Root, true) && FFileHelper::SaveStringToFile(TEXT(
				"class URuntimeCastProduct { UPROPERTY() int Value = 37; }\n"
				"class URuntimeCastOther {}\n"
				"class URuntimeCastFactory {\n"
				" UFUNCTION() UObject Up(URuntimeCastProduct Value) { return Value; }\n"
				" UFUNCTION() URuntimeCastProduct Down(UObject Value) { return Cast<URuntimeCastProduct>(Value); }\n}\n"), *(Root / TEXT("ReferenceCasts.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true}; Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptCasts_") + Id; return Result;
		}
	};
}

struct FBindFixture_RuntimeReferenceCastTests_ReferenceCasts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void VerifyCall(UObject* Factory, const TCHAR* Method, UObject* Input, UObject* Expected)
	{
		UFunction* Function = Factory->FindFunction(Method); ASSERT_THAT(IsNotNull(Function));
		struct FParameters { UObject* Value; UObject* ReturnValue; } Parameters{Input, Factory};
		auto* ScriptFunction = Cast<UASFunction>(Function); ASSERT_THAT(IsNotNull(ScriptFunction));
		ASSERT_THAT(IsNotNull(ScriptFunction->ScriptFunction));
		auto* Context = ScriptFunction->ScriptFunction->GetEngine()->CreateContext(); ASSERT_THAT(IsNotNull(Context));
		ON_SCOPE_EXIT { Context->Release(); };
		ASSERT_THAT(AreEqual(0, Context->Prepare(ScriptFunction->ScriptFunction))); ASSERT_THAT(AreEqual(0, Context->SetObject(Factory)));
		ASSERT_THAT(AreEqual(0, Context->SetArgObject(0, Input))); ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(IsTrue(Context->GetReturnObject() == Expected, *FString::Printf(TEXT("%s direct VM: actual=%p expected=%p input=%p"), Method, Context->GetReturnObject(), Expected, Input)));
		Factory->ProcessEvent(Function, &Parameters);
		ASSERT_THAT(IsTrue(Parameters.ReturnValue == Expected, *FString::Printf(TEXT("%s ProcessEvent: actual=%p expected=%p input=%p"), Method, Parameters.ReturnValue, Expected, Input)));
	}
	void ScriptObjectUpcastsToTheOriginalUObject()
	{
		FRuntimeCastSource Source; ASSERT_THAT(IsTrue(Source.Write())); FAngelscriptRuntime Runtime; Runtime.Start(Source.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* ProductClass = Runtime.FindScriptClass(TEXT("URuntimeCastProduct")); UClass* FactoryClass = Runtime.FindScriptClass(TEXT("URuntimeCastFactory"));
		ASSERT_THAT(IsNotNull(ProductClass)); ASSERT_THAT(IsNotNull(FactoryClass));
		TStrongObjectPtr<UObject> Product(NewObject<UObject>(GetTransientPackage(), ProductClass)), Factory(NewObject<UObject>(GetTransientPackage(), FactoryClass));
		UFunction* Up = Factory->FindFunction(TEXT("Up")); ASSERT_THAT(IsNotNull(Up));
		auto* Parameter = FindFProperty<FObjectProperty>(Up, TEXT("Value")); ASSERT_THAT(IsNotNull(Parameter));
		ASSERT_THAT(IsTrue(Parameter->PropertyClass == ProductClass));
		VerifyCall(Factory.Get(), TEXT("Up"), Product.Get(), Product.Get());
	}
	void CheckedDowncastPreservesTheRealScriptObject()
	{
		FRuntimeCastSource Source; ASSERT_THAT(IsTrue(Source.Write())); FAngelscriptRuntime Runtime; Runtime.Start(Source.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* ProductClass = Runtime.FindScriptClass(TEXT("URuntimeCastProduct")); UClass* FactoryClass = Runtime.FindScriptClass(TEXT("URuntimeCastFactory"));
		ASSERT_THAT(IsNotNull(ProductClass)); ASSERT_THAT(IsNotNull(FactoryClass));
		TStrongObjectPtr<UObject> Product(NewObject<UObject>(GetTransientPackage(), ProductClass)), Factory(NewObject<UObject>(GetTransientPackage(), FactoryClass));
		UFunction* Down = Factory->FindFunction(TEXT("Down")); ASSERT_THAT(IsNotNull(Down));
		auto* Return = CastField<FObjectProperty>(Down->GetReturnProperty()); ASSERT_THAT(IsNotNull(Return));
		ASSERT_THAT(IsTrue(Return->PropertyClass == ProductClass));
		VerifyCall(Factory.Get(), TEXT("Down"), Product.Get(), Product.Get());
		auto* Value = FindFProperty<FIntProperty>(ProductClass, TEXT("Value")); ASSERT_THAT(IsNotNull(Value));
		ASSERT_THAT(AreEqual(37, Value->GetPropertyValue_InContainer(Product.Get())));
	}
	void CheckedDowncastRejectsNullAndWrongUObjects()
	{
		FRuntimeCastSource Source; ASSERT_THAT(IsTrue(Source.Write())); FAngelscriptRuntime Runtime; Runtime.Start(Source.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* OtherClass = Runtime.FindScriptClass(TEXT("URuntimeCastOther")); UClass* FactoryClass = Runtime.FindScriptClass(TEXT("URuntimeCastFactory"));
		ASSERT_THAT(IsNotNull(OtherClass)); ASSERT_THAT(IsNotNull(FactoryClass));
		TStrongObjectPtr<UObject> Other(NewObject<UObject>(GetTransientPackage(), OtherClass)), Native(GetTransientPackage()), Factory(NewObject<UObject>(GetTransientPackage(), FactoryClass));
		VerifyCall(Factory.Get(), TEXT("Down"), nullptr, nullptr); VerifyCall(Factory.Get(), TEXT("Down"), Other.Get(), nullptr); VerifyCall(Factory.Get(), TEXT("Down"), Native.Get(), nullptr);
	}
	void IdenticalSourceRuntimesKeepTheirCastTargetsSeparate()
	{
		FRuntimeCastSource FirstSource, SecondSource; ASSERT_THAT(IsTrue(FirstSource.Write())); ASSERT_THAT(IsTrue(SecondSource.Write()));
		FAngelscriptRuntime First, Second; First.Start(FirstSource.Request()); Second.Start(SecondSource.Request());
		ASSERT_THAT(IsTrue(First.IsReady(), *First.GetDiagnostic())); ASSERT_THAT(IsTrue(Second.IsReady(), *Second.GetDiagnostic()));
		UClass* FirstClass = First.FindScriptClass(TEXT("URuntimeCastProduct")); UClass* SecondClass = Second.FindScriptClass(TEXT("URuntimeCastProduct"));
		UClass* FirstFactory = First.FindScriptClass(TEXT("URuntimeCastFactory")); UClass* SecondFactory = Second.FindScriptClass(TEXT("URuntimeCastFactory"));
		ASSERT_THAT(IsNotNull(FirstClass)); ASSERT_THAT(IsNotNull(SecondClass)); ASSERT_THAT(IsTrue(FirstClass != SecondClass));
		ASSERT_THAT(IsNotNull(FirstFactory)); ASSERT_THAT(IsNotNull(SecondFactory));
		TStrongObjectPtr<UObject> A(NewObject<UObject>(GetTransientPackage(), FirstClass)), B(NewObject<UObject>(GetTransientPackage(), SecondClass));
		TStrongObjectPtr<UObject> FactoryA(NewObject<UObject>(GetTransientPackage(), FirstFactory)), FactoryB(NewObject<UObject>(GetTransientPackage(), SecondFactory));
		VerifyCall(FactoryA.Get(), TEXT("Down"), A.Get(), A.Get()); VerifyCall(FactoryB.Get(), TEXT("Down"), B.Get(), B.Get());
		VerifyCall(FactoryA.Get(), TEXT("Down"), B.Get(), nullptr); VerifyCall(FactoryB.Get(), TEXT("Down"), A.Get(), nullptr);
		First.Stop(); VerifyCall(FactoryB.Get(), TEXT("Down"), B.Get(), B.Get());
	}
};

TEST_CASE("AngelscriptBind.Bindings.ReferenceCasts.ScriptObjectUpcastsToTheOriginalUObject", "[Bindings][ReferenceCasts]")
{
	FBindFixture_RuntimeReferenceCastTests_ReferenceCasts_0 FixtureInstance;
	FixtureInstance.ScriptObjectUpcastsToTheOriginalUObject();
}
TEST_CASE("AngelscriptBind.Bindings.ReferenceCasts.CheckedDowncastPreservesTheRealScriptObject", "[Bindings][ReferenceCasts]")
{
	FBindFixture_RuntimeReferenceCastTests_ReferenceCasts_0 FixtureInstance;
	FixtureInstance.CheckedDowncastPreservesTheRealScriptObject();
}
TEST_CASE("AngelscriptBind.Bindings.ReferenceCasts.CheckedDowncastRejectsNullAndWrongUObjects", "[Bindings][ReferenceCasts]")
{
	FBindFixture_RuntimeReferenceCastTests_ReferenceCasts_0 FixtureInstance;
	FixtureInstance.CheckedDowncastRejectsNullAndWrongUObjects();
}
TEST_CASE("AngelscriptBind.Bindings.ReferenceCasts.IdenticalSourceRuntimesKeepTheirCastTargetsSeparate", "[Bindings][ReferenceCasts]")
{
	FBindFixture_RuntimeReferenceCastTests_ReferenceCasts_0 FixtureInstance;
	FixtureInstance.IdenticalSourceRuntimesKeepTheirCastTargetsSeparate();
}

#endif
