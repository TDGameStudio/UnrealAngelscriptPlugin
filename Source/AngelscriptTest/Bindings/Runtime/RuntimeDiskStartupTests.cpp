#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FRuntimeDiskFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/runtime-files") / Id);
		const FString PackageName = TEXT("/Script/AngelscriptRuntimeTest_") + Id;
		bool Write(const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / TEXT("DiskEntry.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true};
			Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = PackageName;
			return Result;
		}
		static FString ValidCode()
		{
			return TEXT("class URuntimeDiskObject\n{\n UFUNCTION()\n int Transform(int Value) { return Value * 3 + 7; }\n}\n");
		}
	};
}

TEST_CLASS_WITH_FLAGS(DiskStartup, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(PublishesDiskFileAndCallsUFunction)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(FRuntimeDiskFixture::ValidCode())));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		ASSERT_THAT(AreEqual(1, Runtime.GetDiscoveredSourceCount()));
		ASSERT_THAT(AreEqual(1, Runtime.GetPublishedModuleCount()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeDiskObject"));
		ASSERT_THAT(IsNotNull(Class));
		ASSERT_THAT(AreEqual(Fixture.PackageName, Class->GetOutermost()->GetName()));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		ASSERT_THAT(IsNotNull(Object.Get()));
		UFunction* Function = Class->FindFunctionByName(TEXT("Transform"));
		ASSERT_THAT(IsNotNull(Function));
		struct FParameters { int32 Value; int32 ReturnValue; } Parameters{11, 0};
		Object->ProcessEvent(Function, &Parameters);
		ASSERT_THAT(AreEqual(40, Parameters.ReturnValue));
		Parameters = {-3, 0};
		Object->ProcessEvent(Function, &Parameters);
		ASSERT_THAT(AreEqual(-2, Parameters.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
		auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
		ASSERT_THAT(IsNotNull(Context));
		ASSERT_THAT(IsNull(Context->GetCacheService()));
		ASSERT_THAT(IsNull(Context->JITCoordinator));
		ASSERT_THAT(IsFalse(Context->bHotReloadThreadStarted));
		ASSERT_THAT(IsFalse(Context->HasDebugServerForTesting()));
	}

	TEST_METHOD(MissingRootFailsWithoutPublication)
	{
		FRuntimeDiskFixture Fixture;
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(Fixture.Root)));
		ASSERT_THAT(IsFalse(Runtime.IsReady()));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeDiskObject"))));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
	}

	TEST_METHOD(CompileFailureKeepsNoPublishedTypes)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT("class URuntimeDiskObject { UFUNCTION() int Transform(int Value) { return MissingFunction(Value); } }"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("DiskEntry.as"))));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeDiskObject"))));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
		ASSERT_THAT(IsNull(FindObject<UPackage>(nullptr, *Fixture.PackageName)));
	}

	TEST_METHOD(PreprocessFailureKeepsSourceDiagnostic)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT("class URuntimeDiskObject : UMissingNativeParent { UFUNCTION() int Transform(int Value) { return Value; } }"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("DiskEntry.as"))));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Preprocess"))));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeDiskObject"))));
	}

	TEST_METHOD(EmptyDirectoryDoesNotClaimReady)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Fixture.Root, true)));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::HostReady, Runtime.GetState()));
		ASSERT_THAT(IsFalse(Runtime.IsReady()));
		ASSERT_THAT(AreEqual(0, Runtime.GetDiscoveredSourceCount()));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
	}

	TEST_METHOD(StopRetiresPublishedCallRoutes)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(FRuntimeDiskFixture::ValidCode())));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UASClass* Class = Cast<UASClass>(Runtime.FindScriptClass(TEXT("URuntimeDiskObject")));
		ASSERT_THAT(IsNotNull(Class));
		UASFunction* Function = Cast<UASFunction>(Class->FindFunctionByName(TEXT("Transform")));
		ASSERT_THAT(IsNotNull(Function));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		Runtime.Stop();
		ASSERT_THAT(IsNull(Class->ScriptTypePtr));
		ASSERT_THAT(IsNull(Class->OwnerScriptEngine));
		ASSERT_THAT(IsNull(Function->ScriptFunction));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeDiskObject"))));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
		struct FParameters { int32 Value; int32 ReturnValue; } Parameters{11, -99};
		Object->ProcessEvent(Function, &Parameters);
		ASSERT_THAT(AreEqual(-99, Parameters.ReturnValue));
	}
	TEST_METHOD(MultipleFilesFailAsOneCandidate)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(FRuntimeDiskFixture::ValidCode())));
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(TEXT("int Broken() { return MissingSymbol(); }"), *(Fixture.Root / TEXT("ZBroken.as")))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(AreEqual(2, Runtime.GetDiscoveredSourceCount()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("ZBroken.as"))));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeDiskObject"))));
		ASSERT_THAT(IsNull(FindObject<UPackage>(nullptr, *Fixture.PackageName)));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
	}

	TEST_METHOD(FailedCandidateCanRestartFromDisk)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT("int Broken() { return MissingSymbol(); }"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(IsTrue(Fixture.Write(FRuntimeDiskFixture::ValidCode())));
		Runtime.Stop();
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().IsEmpty()));
		ASSERT_THAT(IsNotNull(Runtime.FindScriptClass(TEXT("URuntimeDiskObject"))));
		ASSERT_THAT(AreEqual(uint32(2), Runtime.GetNativeEngineCreateCount()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
	}

	TEST_METHOD(StoppingOneOwnerPreservesOtherCalls)
	{
		FRuntimeDiskFixture FixtureA, FixtureB;
		ASSERT_THAT(IsTrue(FixtureA.Write(FRuntimeDiskFixture::ValidCode())));
		ASSERT_THAT(IsTrue(FixtureB.Write(FRuntimeDiskFixture::ValidCode())));
		FAngelscriptRuntime A, B;
		A.Start(FixtureA.Request());
		B.Start(FixtureB.Request());
		ASSERT_THAT(IsTrue(A.IsReady(), *A.GetDiagnostic()));
		ASSERT_THAT(IsTrue(B.IsReady(), *B.GetDiagnostic()));
		ASSERT_THAT(IsTrue(A.GetScriptEngine() != B.GetScriptEngine()));
		UClass* Class = B.FindScriptClass(TEXT("URuntimeDiskObject"));
		ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Function = Class->FindFunctionByName(TEXT("Transform"));
		ASSERT_THAT(IsNotNull(Function));
		A.Stop();
		struct FParameters { int32 Value; int32 ReturnValue; } Parameters{11, 0};
		Object->ProcessEvent(Function, &Parameters);
		ASSERT_THAT(AreEqual(40, Parameters.ReturnValue));
		ASSERT_THAT(IsTrue(B.IsReady()));
		ASSERT_THAT(AreEqual(uint32(0), B.GetNativeEngineReleaseCount()));
	}

	TEST_METHOD(PublicationFailureRetiresPrivateCandidate)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(FRuntimeDiskFixture::ValidCode())));
		FAngelscriptRuntime Runtime;
		Runtime.FailTypePublicationForTesting(TEXT("injected after UE materialization"));
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("injected after UE materialization"))));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(IsNull(FindObject<UPackage>(nullptr, *Fixture.PackageName)));
		int32 RetiredClasses = 0;
		for (UASClass* Class : TObjectRange<UASClass>())
		{
			if (!Class->GetOutermost()->GetName().StartsWith(Fixture.PackageName + TEXT("_Candidate_"))) continue;
			++RetiredClasses;
			ASSERT_THAT(IsNull(Class->ScriptTypePtr));
			ASSERT_THAT(IsNull(Class->OwnerScriptEngine));
			ASSERT_THAT(IsFalse(Class->IsRooted()));
			ASSERT_THAT(IsFalse(Class->GetOutermost()->IsRooted()));
			for (TFieldIterator<UFunction> It(Class, EFieldIteratorFlags::ExcludeSuper); It; ++It)
				if (UASFunction* Function = Cast<UASFunction>(*It)) ASSERT_THAT(IsNull(Function->ScriptFunction));
		}
		ASSERT_THAT(IsTrue(RetiredClasses > 0, TEXT("The failure must follow real UE class materialization")));
	}

	TEST_METHOD(InputValidationRejectsBlankRoot)
	{
		FAngelscriptRuntimeStartupRequest Request;
		Request.SourceRoots.Add(TEXT(" \t "));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Request);
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("empty"))));
		ASSERT_THAT(AreEqual(uint32(0), Runtime.GetNativeEngineCreateCount()));
	}

	TEST_METHOD(InputValidationRejectsInvalidPackage)
	{
		FAngelscriptRuntimeStartupRequest Request;
		Request.ScriptPackageName = TEXT("invalid package");
		FAngelscriptRuntime Runtime;
		Runtime.Start(Request);
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("package"))));
		ASSERT_THAT(AreEqual(uint32(0), Runtime.GetNativeEngineCreateCount()));
	}

	TEST_METHOD(StoppedRuntimeCanRepublishPackageWithSurvivingReflection)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(FRuntimeDiskFixture::ValidCode())));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		TStrongObjectPtr<UClass> OldClass(Runtime.FindScriptClass(TEXT("URuntimeDiskObject")));
		ASSERT_THAT(IsNotNull(OldClass.Get()));
		TStrongObjectPtr<UObject> OldObject(NewObject<UObject>(GetTransientPackage(), OldClass.Get()));
		OldClass->SetMetaData(TEXT("RuntimeRestartMarker"), TEXT("preserved"));
		Runtime.Stop();
		ASSERT_THAT(IsNull(FindObject<UPackage>(nullptr, *Fixture.PackageName)));
		ASSERT_THAT(IsTrue(OldClass->GetOutermost()->GetName().StartsWith(Fixture.PackageName + TEXT("_Retired_"))));
		ASSERT_THAT(AreEqual(FString(TEXT("preserved")), OldClass->GetMetaData(TEXT("RuntimeRestartMarker"))));
		ASSERT_THAT(IsTrue(OldObject->GetClass() == OldClass.Get()));
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT("class URuntimeDiskObject\n{\n UFUNCTION()\n int Transform(int Value) { return Value * 4 + 9; }\n}\n"))));
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* NewClass = Runtime.FindScriptClass(TEXT("URuntimeDiskObject"));
		ASSERT_THAT(IsNotNull(NewClass));
		ASSERT_THAT(IsTrue(NewClass != OldClass.Get()));
		ASSERT_THAT(AreEqual(Fixture.PackageName, NewClass->GetOutermost()->GetName()));
		TStrongObjectPtr<UObject> NewObjectInstance(NewObject<UObject>(GetTransientPackage(), NewClass));
		UFunction* Function = NewClass->FindFunctionByName(TEXT("Transform"));
		ASSERT_THAT(IsNotNull(Function));
		struct FParameters { int32 Value; int32 ReturnValue; } Parameters{11, 0};
		NewObjectInstance->ProcessEvent(Function, &Parameters);
		ASSERT_THAT(AreEqual(53, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(uint32(2), Runtime.GetNativeEngineCreateCount()));
		TestRunner->AddInfo(TEXT("Runtime package restart: oldReflectionAlive=1 metadataPreserved=1 newClass=1 result=53"));
	}

	TEST_METHOD(SecondOwnerCannotClaimAnActiveRuntimePackage)
	{
		FRuntimeDiskFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(FRuntimeDiskFixture::ValidCode())));
		FAngelscriptRuntime First, Second;
		First.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(First.IsReady(), *First.GetDiagnostic()));
		UClass* Class = First.FindScriptClass(TEXT("URuntimeDiskObject"));
		ASSERT_THAT(IsNotNull(Class));
		UPackage* Package = Class->GetOutermost();
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		Second.Start(Fixture.Request());
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Second.GetState()));
		ASSERT_THAT(IsTrue(Second.GetDiagnostic().Contains(TEXT("already exists"))));
		ASSERT_THAT(IsTrue(Second.GetDiagnostic().Contains(Fixture.PackageName)));
		ASSERT_THAT(IsNull(Second.FindScriptClass(TEXT("URuntimeDiskObject"))));
		ASSERT_THAT(IsNull(Second.GetScriptEngine()));
		ASSERT_THAT(IsTrue(First.IsReady()));
		ASSERT_THAT(AreEqual(Class, First.FindScriptClass(TEXT("URuntimeDiskObject"))));
		ASSERT_THAT(AreEqual(Package, FindObject<UPackage>(nullptr, *Fixture.PackageName)));
		UFunction* Function = Class->FindFunctionByName(TEXT("Transform"));
		ASSERT_THAT(IsNotNull(Function));
		struct FParameters { int32 Value; int32 ReturnValue; } Parameters{11, 0};
		Object->ProcessEvent(Function, &Parameters);
		ASSERT_THAT(AreEqual(40, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(uint32(0), First.GetNativeEngineReleaseCount()));
		ASSERT_THAT(AreEqual(uint32(1), Second.GetNativeEngineReleaseCount()));
		TestRunner->AddInfo(TEXT("Runtime package conflict: secondRejected=1 firstOwnerUnchanged=1 result=40"));
	}

};
#endif
