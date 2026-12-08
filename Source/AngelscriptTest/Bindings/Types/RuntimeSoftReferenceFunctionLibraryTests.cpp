// Migrated from Legacy/FunctionLibraries/AngelscriptSoftReferenceFunctionLibraryTests.cpp (1 method).
#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Async/TaskGraphInterfaces.h"
#include "Containers/Ticker.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeSoftReferenceFunctionLibraryTestsPrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;

void PumpCallbacks()
{
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread_Local);
	FTSTicker::GetCoreTicker().Tick(0.0f);
	FPlatformProcess::Sleep(0.001f);
}

TEST_CLASS_WITH_FLAGS(SoftReferenceFunctionLibrary, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(AsyncDelegates)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);
		auto* EnginePtr = Fixture.Start();
		ASSERT_THAT(IsNotNull(EnginePtr));
		if (!EnginePtr) return;
		FAngelscriptEngine& Engine = *EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString SuccessTexturePath(TEXT("/Engine/EngineResources/DefaultTexture.DefaultTexture"));
		const FString SuccessClassPath = AActor::StaticClass()->GetPathName();
		const FString MissingObjectName = FString::Printf(TEXT("MissingTexture_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		const FString MissingClassPkg = FString::Printf(TEXT("MissingScriptPackage_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		const FString MissingClassName = FString::Printf(TEXT("MissingActor_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		const FString MissingObjectPath = FString::Printf(TEXT("/Engine/EngineResources/%s.%s"), *MissingObjectName, *MissingObjectName);
		const FString MissingClassPath = FString::Printf(TEXT("/Script/%s.%s"), *MissingClassPkg, *MissingClassName);

		FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class USoftReferenceAsyncScriptHarness : UObject
			{
				UPROPERTY() int ObjectSuccessCallbackCount = 0;
				UPROPERTY() int ObjectFailureCallbackCount = 0;
				UPROPERTY() int ClassSuccessCallbackCount = 0;
				UPROPERTY() int ClassFailureCallbackCount = 0;
				UPROPERTY() int bObjectSuccessWasNonNull = 0;
				UPROPERTY() int bObjectFailureWasNull = 0;
				UPROPERTY() int bClassSuccessWasNonNull = 0;
				UPROPERTY() int bClassFailureWasNull = 0;
				UPROPERTY() int bObjectPayloadMatchesExpectedType = 0;
				UPROPERTY() int bClassPayloadMatchesExpectedType = 0;
				UPROPERTY() FString LastObjectName;
				UPROPERTY() FString LastClassName;

				UFUNCTION() int StartObjectSuccessLoad()
				{
					FOnSoftObjectLoaded Delegate;
					Delegate.BindUFunction(this, FName("HandleObjectSuccess"));
					TSoftObjectPtr<UTexture2D>(FSoftObjectPath("$SUCCESS_TEXTURE_PATH$")).LoadAsync(Delegate);
					return 1;
				}
				UFUNCTION() int StartObjectFailureLoad()
				{
					FOnSoftObjectLoaded Delegate;
					Delegate.BindUFunction(this, FName("HandleObjectFailure"));
					TSoftObjectPtr<UTexture2D>(FSoftObjectPath("$MISSING_OBJECT_PATH$")).LoadAsync(Delegate);
					return 1;
				}
				UFUNCTION() int StartClassSuccessLoad()
				{
					FOnSoftClassLoaded Delegate;
					Delegate.BindUFunction(this, FName("HandleClassSuccess"));
					TSoftClassPtr<AActor>(FSoftObjectPath("$SUCCESS_CLASS_PATH$")).LoadAsync(Delegate);
					return 1;
				}
				UFUNCTION() int StartClassFailureLoad()
				{
					FOnSoftClassLoaded Delegate;
					Delegate.BindUFunction(this, FName("HandleClassFailure"));
					TSoftClassPtr<AActor>(FSoftObjectPath("$MISSING_CLASS_PATH$")).LoadAsync(Delegate);
					return 1;
				}
				UFUNCTION() void HandleObjectSuccess(UObject LoadedObject)
				{
					UTexture2D TypedTexture = Cast<UTexture2D>(LoadedObject);
					ObjectSuccessCallbackCount += 1;
					bObjectSuccessWasNonNull = LoadedObject != nullptr ? 1 : 0;
					bObjectPayloadMatchesExpectedType = TypedTexture != nullptr ? 1 : 0;
					LastObjectName = TypedTexture == nullptr ? FString() : TypedTexture.GetName().ToString();
				}
				UFUNCTION() void HandleObjectFailure(UObject LoadedObject)
				{
					ObjectFailureCallbackCount += 1;
					bObjectFailureWasNull = LoadedObject == nullptr ? 1 : 0;
				}
				UFUNCTION() void HandleClassSuccess(UClass LoadedClass)
				{
					ClassSuccessCallbackCount += 1;
					bClassSuccessWasNonNull = LoadedClass != nullptr ? 1 : 0;
					bClassPayloadMatchesExpectedType = LoadedClass != nullptr && LoadedClass.IsChildOf(AActor::StaticClass()) ? 1 : 0;
					LastClassName = LoadedClass == nullptr ? FString() : LoadedClass.GetName().ToString();
				}
				UFUNCTION() void HandleClassFailure(UClass LoadedClass)
				{
					ClassFailureCallbackCount += 1;
					bClassFailureWasNull = LoadedClass == nullptr ? 1 : 0;
				}
			}
		)AS"));
		ScriptSource.ReplaceInline(TEXT("$SUCCESS_TEXTURE_PATH$"), *SuccessTexturePath);
		ScriptSource.ReplaceInline(TEXT("$MISSING_OBJECT_PATH$"), *MissingObjectPath);
		ScriptSource.ReplaceInline(TEXT("$SUCCESS_CLASS_PATH$"), *SuccessClassPath);
		ScriptSource.ReplaceInline(TEXT("$MISSING_CLASS_PATH$"), *MissingClassPath);

		UClass* HarnessClass = CompileScriptModule(*TestRunner, Fixture, TEXT("ASoftReferenceAsyncDelegates"),
			TEXT("SoftReferenceAsyncDelegates.as"), ScriptSource, TEXT("USoftReferenceAsyncScriptHarness"));
		ASSERT_THAT(IsNotNull(HarnessClass));
		if (!HarnessClass) return;

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), HarnessClass, TEXT("SoftReferenceAsyncHarness"));
		ASSERT_THAT(IsNotNull(Harness));
		if (!Harness) return;
		Harness->AddToRoot();
		ON_SCOPE_EXIT { Harness->RemoveFromRoot(); };

		auto RunLoadAndWait = [&](const TCHAR* StartFn, FName CounterProp) -> bool
		{
			AngelscriptBoundValueTest::FBoundValueUFunctionInvoker Inv(*TestRunner, Harness, StartFn, HarnessClass->FindFunctionByName(StartFn));
			if (!Inv.IsValid()) return false;
			if (Inv.CallAndReturn<int32>(0) != 1) return false;
			const double Deadline = FPlatformTime::Seconds() + 5.0;
			while (FPlatformTime::Seconds() < Deadline)
			{
				int32 Count = 0;
				if (ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, CounterProp, Count) && Count >= 1) return true;
				PumpCallbacks();
			}
			return false;
		};

		ASSERT_THAT(IsTrue(RunLoadAndWait(TEXT("StartObjectSuccessLoad"), TEXT("ObjectSuccessCallbackCount"))));
		ASSERT_THAT(IsTrue(RunLoadAndWait(TEXT("StartObjectFailureLoad"), TEXT("ObjectFailureCallbackCount"))));
		ASSERT_THAT(IsTrue(RunLoadAndWait(TEXT("StartClassSuccessLoad"), TEXT("ClassSuccessCallbackCount"))));
		ASSERT_THAT(IsTrue(RunLoadAndWait(TEXT("StartClassFailureLoad"), TEXT("ClassFailureCallbackCount"))));

		int32 ObjOk = 0, ObjFail = 0, ClsOk = 0, ClsFail = 0, ObjNonNull = 0, ObjWasNull = 0, ClsNonNull = 0, ClsWasNull = 0, ObjType = 0, ClsType = 0;
		FString LastObj, LastCls;
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("ObjectSuccessCallbackCount"), ObjOk)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("ObjectFailureCallbackCount"), ObjFail)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("ClassSuccessCallbackCount"), ClsOk)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("ClassFailureCallbackCount"), ClsFail)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("bObjectSuccessWasNonNull"), ObjNonNull)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("bObjectFailureWasNull"), ObjWasNull)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("bClassSuccessWasNonNull"), ClsNonNull)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("bClassFailureWasNull"), ClsWasNull)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("bObjectPayloadMatchesExpectedType"), ObjType)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty, int32>(*TestRunner, Harness, TEXT("bClassPayloadMatchesExpectedType"), ClsType)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FStrProperty, FString>(*TestRunner, Harness, TEXT("LastObjectName"), LastObj)));
		ASSERT_THAT(IsTrue(ReadPropertyValue<FStrProperty, FString>(*TestRunner, Harness, TEXT("LastClassName"), LastCls)));

		ASSERT_THAT(AreEqual(1, ObjOk));
		ASSERT_THAT(AreEqual(1, ObjFail));
		ASSERT_THAT(AreEqual(1, ClsOk));
		ASSERT_THAT(AreEqual(1, ClsFail));
		ASSERT_THAT(AreEqual(1, ObjNonNull));
		ASSERT_THAT(AreEqual(1, ObjWasNull));
		ASSERT_THAT(AreEqual(1, ClsNonNull));
		ASSERT_THAT(AreEqual(1, ClsWasNull));
		ASSERT_THAT(AreEqual(1, ObjType));
		ASSERT_THAT(AreEqual(1, ClsType));
		ASSERT_THAT(AreEqual(FString(TEXT("DefaultTexture")), LastObj));
		ASSERT_THAT(AreEqual(AActor::StaticClass()->GetName(), LastCls));
	}
};
}
#endif
