#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRestartIsolationSource
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restart-isolation") / Id);
		bool Write(const TCHAR* Body) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Body, *(Root / TEXT("RestartIsolation.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true}; Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptRestart_") + Id; return Result;
		}
	};
	const TCHAR* ImplicitActor = TEXT("class ARuntimeRestartActor : AActor { UPROPERTY() int Seed = 10; }\n");
	const TCHAR* ExplicitActor = TEXT("class ARuntimeRestartActor : AActor { UPROPERTY() int Seed = 17; ARuntimeRestartActor() { Seed += 5; } }\n");
	const TCHAR* InvalidOverride = TEXT("class ARuntimeRestartActor : AActor { UPROPERTY() int Seed = 10; UFUNCTION(BlueprintOverride) void Tick(int DeltaSeconds) {} }\n");
}

struct FBindFixture_RuntimeRestartIsolationTests_RestartIsolation_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void CheckSeed(FAngelscriptRuntime& Runtime, int32 Expected)
	{
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeRestartActor")); ASSERT_THAT(IsNotNull(Class));
		ASSERT_THAT(IsTrue(Class->IsChildOf(AActor::StaticClass())));
		const auto* Seed = FindFProperty<FIntProperty>(Class, TEXT("Seed")); ASSERT_THAT(IsNotNull(Seed));
		ASSERT_THAT(AreEqual(Expected, Seed->GetPropertyValue_InContainer(Class->GetDefaultObject())));
	}
	void SequentialStartsKeepConstructorDeclarationsIndependent()
	{
		FRestartIsolationSource FirstSource, SecondSource;
		ASSERT_THAT(IsTrue(FirstSource.Write(ImplicitActor))); ASSERT_THAT(IsTrue(SecondSource.Write(ExplicitActor)));
		FAngelscriptRuntime First, Second; First.Start(FirstSource.Request()); CheckSeed(First, 10); First.Stop();
		Second.Start(SecondSource.Request()); CheckSeed(Second, 22);
	}
	void ConcurrentStartsKeepConstructorDeclarationsIndependent()
	{
		FRestartIsolationSource FirstSource, SecondSource;
		ASSERT_THAT(IsTrue(FirstSource.Write(ImplicitActor))); ASSERT_THAT(IsTrue(SecondSource.Write(ExplicitActor)));
		FAngelscriptRuntime First, Second; First.Start(FirstSource.Request()); CheckSeed(First, 10);
		Second.Start(SecondSource.Request()); CheckSeed(Second, 22); CheckSeed(First, 10);
		ASSERT_THAT(IsTrue(First.FindScriptClass(TEXT("ARuntimeRestartActor")) != Second.FindScriptClass(TEXT("ARuntimeRestartActor"))));
	}
	void FailedOverridePublicationDoesNotChangeLaterConstructorDeclarations()
	{
		FRestartIsolationSource FirstSource, SecondSource;
		ASSERT_THAT(IsTrue(FirstSource.Write(InvalidOverride))); ASSERT_THAT(IsTrue(SecondSource.Write(ExplicitActor)));
		TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload."), EAutomationExpectedErrorFlags::Contains, 1);
		FAngelscriptRuntime First, Second; First.Start(FirstSource.Request());
		ASSERT_THAT(IsFalse(First.IsReady()));
		ASSERT_THAT(IsTrue(First.GetDiagnostic().Contains(TEXT("does not match function signature")), *First.GetDiagnostic()));
		Second.Start(SecondSource.Request()); CheckSeed(Second, 22);
	}
};

TEST_CASE("AngelscriptBind.Bindings.RestartIsolation.SequentialStartsKeepConstructorDeclarationsIndependent", "[Bindings][RestartIsolation]")
{
	FBindFixture_RuntimeRestartIsolationTests_RestartIsolation_0 FixtureInstance;
	FixtureInstance.SequentialStartsKeepConstructorDeclarationsIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.RestartIsolation.ConcurrentStartsKeepConstructorDeclarationsIndependent", "[Bindings][RestartIsolation]")
{
	FBindFixture_RuntimeRestartIsolationTests_RestartIsolation_0 FixtureInstance;
	FixtureInstance.ConcurrentStartsKeepConstructorDeclarationsIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.RestartIsolation.FailedOverridePublicationDoesNotChangeLaterConstructorDeclarations", "[Bindings][RestartIsolation]")
{
	FBindFixture_RuntimeRestartIsolationTests_RestartIsolation_0 FixtureInstance;
	FixtureInstance.FailedOverridePublicationDoesNotChangeLaterConstructorDeclarations();
}

#endif
