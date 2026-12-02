// Migrated from Legacy/FunctionLibraries/AngelscriptGameplayFunctionLibraryTests.cpp (all 2 methods).
#include "CQTest.h"
#include "RuntimeGameplayFunctionLibraryTestTypes.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Async/TaskGraphInterfaces.h"
#include "Containers/Ticker.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeGameplayFunctionLibraryTestsPrivate
{
static constexpr double TimeoutSeconds = 5.0;

struct FStartAsyncSaveParams
{
	USaveGame* SaveGameObject = nullptr;
	UObject* Receiver = nullptr;
	FString SlotName;
	int32 UserIndex = 0;
};

struct FStartAsyncLoadParams
{
	UObject* Receiver = nullptr;
	FString SlotName;
	int32 UserIndex = 0;
};

static void PumpAsyncCallbacks()
{
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread_Local);
	FTSTicker::GetCoreTicker().Tick(0.0f);
	FPlatformProcess::Sleep(0.001f);
}

static bool WaitUntil(FAutomationTestBase& Test, TFunctionRef<bool()> Predicate, double Timeout, const TCHAR* Context)
{
	const double Deadline = FPlatformTime::Seconds() + Timeout;
	while (FPlatformTime::Seconds() < Deadline)
	{
		if (Predicate()) return true;
		PumpAsyncCallbacks();
	}
	Test.AddError(FString::Printf(TEXT("%s did not complete within %.2f seconds."), Context, Timeout));
	return false;
}

static bool StartRuntimeModule(FAutomationTestBase& Test, FAngelscriptRuntime& Runtime, const TCHAR* ModuleName, const FString& Source)
{
	const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-gameplay") / Id);
	if (!IFileManager::Get().MakeDirectory(*Root, true)
		|| !FFileHelper::SaveStringToFile(Source, *(Root / (FString(ModuleName) + TEXT(".as")))))
	{
		Test.AddError(TEXT("Failed to write Gameplay FunctionLibrary test script."));
		return false;
	}
	FAngelscriptRuntimeStartupRequest Request{ true, true };
	Request.SourceRoots.Add(Root);
	Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibGameplay_") + Id;
	Runtime.Start(Request);
	if (!Runtime.IsReady())
	{
		Test.AddError(FString::Printf(TEXT("Gameplay module '%s' failed: %s"), ModuleName, *Runtime.GetDiagnostic()));
		return false;
	}
	return true;
}

TEST_CLASS_WITH_FLAGS(GameplayFunctionLibrary, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(AsyncSaveLoadDelegates)
	{
		const FString SlotName = FString::Printf(TEXT("AsyncSaveLoad_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		const FString MissingSlotName = SlotName + TEXT("_Missing");
		constexpr int32 UserIndex = 7;
		constexpr int32 ExpectedMarker = 1337;

		UGameplayStatics::DeleteGameInSlot(SlotName, UserIndex);
		UGameplayStatics::DeleteGameInSlot(MissingSlotName, UserIndex);
		ON_SCOPE_EXIT
		{
			UGameplayStatics::DeleteGameInSlot(SlotName, UserIndex);
			UGameplayStatics::DeleteGameInSlot(MissingSlotName, UserIndex);
		};

		FAngelscriptRuntime Runtime;
		if (!StartRuntimeModule(*TestRunner, Runtime, TEXT("ASGameplayAsyncSaveLoad"), TEXT(R"AS(
			UCLASS()
			class UAsyncSaveLoadScriptHarness : UObject
			{
				UFUNCTION()
				void StartAsyncSave(USaveGame SaveGameObject, UObject Receiver, const FString& SlotName, int32 UserIndex)
				{
					FAsyncSaveGameToSlotDynamicDelegate SaveDelegate;
					SaveDelegate.BindUFunction(Receiver, n"OnSaveComplete");
					UGameplayLibrary::AsyncSaveGameToSlot(SaveGameObject, SlotName, UserIndex, SaveDelegate);
				}

				UFUNCTION()
				void StartAsyncLoad(UObject Receiver, const FString& SlotName, int32 UserIndex)
				{
					FAsyncLoadGameFromSlotDynamicDelegate LoadDelegate;
					LoadDelegate.BindUFunction(Receiver, n"OnLoadComplete");
					UGameplayLibrary::AsyncLoadGameFromSlot(SlotName, UserIndex, LoadDelegate);
				}
			}
		)AS")))
		{
			return;
		}

		UClass* HarnessClass = Runtime.FindScriptClass(TEXT("UAsyncSaveLoadScriptHarness"));
		ASSERT_THAT(IsNotNull(HarnessClass));
		if (!HarnessClass) return;
		UFunction* StartSaveFn = HarnessClass->FindFunctionByName(TEXT("StartAsyncSave"));
		UFunction* StartLoadFn = HarnessClass->FindFunctionByName(TEXT("StartAsyncLoad"));
		ASSERT_THAT(IsNotNull(StartSaveFn));
		ASSERT_THAT(IsNotNull(StartLoadFn));
		if (!StartSaveFn || !StartLoadFn) return;

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), HarnessClass);
		URuntimeAsyncSaveLoadCallbackRecorder* Recorder = NewObject<URuntimeAsyncSaveLoadCallbackRecorder>(GetTransientPackage());
		URuntimeAsyncSaveGameTestObject* SaveObj = NewObject<URuntimeAsyncSaveGameTestObject>(GetTransientPackage());
		ASSERT_THAT(IsNotNull(Harness));
		ASSERT_THAT(IsNotNull(Recorder));
		ASSERT_THAT(IsNotNull(SaveObj));
		if (!Harness || !Recorder || !SaveObj) return;

		Harness->AddToRoot();
		Recorder->AddToRoot();
		SaveObj->AddToRoot();
		ON_SCOPE_EXIT
		{
			SaveObj->RemoveFromRoot();
			Recorder->RemoveFromRoot();
			Harness->RemoveFromRoot();
		};

		SaveObj->Marker = ExpectedMarker;
		Recorder->ResetSaveState();
		Recorder->ResetLoadState();

		FStartAsyncSaveParams SaveParams{ SaveObj, Recorder, SlotName, UserIndex };
		Harness->ProcessEvent(StartSaveFn, &SaveParams);
		if (!WaitUntil(*TestRunner, [Recorder]() { return Recorder->SaveCallbackCount >= 1; }, TimeoutSeconds, TEXT("Async save callback"))) return;

		ASSERT_THAT(AreEqual(1, Recorder->SaveCallbackCount));
		ASSERT_THAT(AreEqual(SlotName, Recorder->SaveSlotName));
		ASSERT_THAT(AreEqual(UserIndex, Recorder->SaveUserIndex));
		ASSERT_THAT(IsTrue(Recorder->bLastSaveSuccess));
		ASSERT_THAT(IsTrue(Recorder->bSaveCallbackOnGameThread));
		ASSERT_THAT(IsTrue(UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex)));

		Recorder->ResetLoadState();
		FStartAsyncLoadParams LoadParams{ Recorder, SlotName, UserIndex };
		Harness->ProcessEvent(StartLoadFn, &LoadParams);
		if (!WaitUntil(*TestRunner, [Recorder]() { return Recorder->LoadCallbackCount >= 1; }, TimeoutSeconds, TEXT("Async load callback"))) return;

		ASSERT_THAT(AreEqual(1, Recorder->LoadCallbackCount));
		ASSERT_THAT(AreEqual(SlotName, Recorder->LoadSlotName));
		ASSERT_THAT(AreEqual(UserIndex, Recorder->LoadUserIndex));
		ASSERT_THAT(IsFalse(Recorder->bLoadReceivedNullObject));
		ASSERT_THAT(IsTrue(Recorder->bLoadCallbackOnGameThread));
		ASSERT_THAT(AreEqual(ExpectedMarker, Recorder->LoadedMarker));

		Recorder->ResetLoadState();
		LoadParams.SlotName = MissingSlotName;
		Harness->ProcessEvent(StartLoadFn, &LoadParams);
		if (!WaitUntil(*TestRunner, [Recorder]() { return Recorder->LoadCallbackCount >= 1; }, TimeoutSeconds, TEXT("Missing-slot async load callback"))) return;

		ASSERT_THAT(AreEqual(1, Recorder->LoadCallbackCount));
		ASSERT_THAT(AreEqual(MissingSlotName, Recorder->LoadSlotName));
		ASSERT_THAT(AreEqual(UserIndex, Recorder->LoadUserIndex));
		ASSERT_THAT(IsTrue(Recorder->bLoadReceivedNullObject));
		ASSERT_THAT(AreEqual(INDEX_NONE, Recorder->LoadedMarker));
		ASSERT_THAT(IsTrue(Recorder->bLoadCallbackOnGameThread));
	}

	TEST_METHOD(ImmediateFailureCallbacks)
	{
		const FString MissingSlotName = FString::Printf(TEXT("AsyncImmediateFailureMissing_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		constexpr int32 UserIndex = 19;
		UGameplayStatics::DeleteGameInSlot(MissingSlotName, UserIndex);
		ON_SCOPE_EXIT { UGameplayStatics::DeleteGameInSlot(MissingSlotName, UserIndex); };

		FAngelscriptRuntime Runtime;
		if (!StartRuntimeModule(*TestRunner, Runtime, TEXT("ASGameplayImmediateFailure"), TEXT(R"AS(
			UCLASS()
			class UAsyncSaveLoadImmediateFailureScriptHarness : UObject
			{
				UFUNCTION()
				void StartAsyncSave(USaveGame SaveGameObject, UObject Receiver, const FString& SlotName, int32 UserIndex)
				{
					FAsyncSaveGameToSlotDynamicDelegate SaveDelegate;
					SaveDelegate.BindUFunction(Receiver, n"OnSaveComplete");
					UGameplayLibrary::AsyncSaveGameToSlot(SaveGameObject, SlotName, UserIndex, SaveDelegate);
				}

				UFUNCTION()
				void StartAsyncLoad(UObject Receiver, const FString& SlotName, int32 UserIndex)
				{
					FAsyncLoadGameFromSlotDynamicDelegate LoadDelegate;
					LoadDelegate.BindUFunction(Receiver, n"OnLoadComplete");
					UGameplayLibrary::AsyncLoadGameFromSlot(SlotName, UserIndex, LoadDelegate);
				}
			}
		)AS")))
		{
			return;
		}

		UClass* HarnessClass = Runtime.FindScriptClass(TEXT("UAsyncSaveLoadImmediateFailureScriptHarness"));
		ASSERT_THAT(IsNotNull(HarnessClass));
		if (!HarnessClass) return;
		UFunction* StartSaveFn = HarnessClass->FindFunctionByName(TEXT("StartAsyncSave"));
		UFunction* StartLoadFn = HarnessClass->FindFunctionByName(TEXT("StartAsyncLoad"));
		ASSERT_THAT(IsNotNull(StartSaveFn));
		ASSERT_THAT(IsNotNull(StartLoadFn));
		if (!StartSaveFn || !StartLoadFn) return;

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), HarnessClass);
		URuntimeAsyncSaveLoadCallbackRecorder* Recorder = NewObject<URuntimeAsyncSaveLoadCallbackRecorder>(GetTransientPackage());
		URuntimeAsyncSaveGameTestObject* SaveObj = NewObject<URuntimeAsyncSaveGameTestObject>(GetTransientPackage());
		Harness->AddToRoot();
		Recorder->AddToRoot();
		SaveObj->AddToRoot();
		ON_SCOPE_EXIT
		{
			SaveObj->RemoveFromRoot();
			Recorder->RemoveFromRoot();
			Harness->RemoveFromRoot();
		};
		SaveObj->Marker = 4242;

		auto CheckInvalidSave = [&](const TCHAR* Label, USaveGame* Obj, const FString& Slot) -> void
		{
			Recorder->ResetSaveState();
			FStartAsyncSaveParams P{ Obj, Recorder, Slot, UserIndex };
			Harness->ProcessEvent(StartSaveFn, &P);
			if (!WaitUntil(*TestRunner, [Recorder]() { return Recorder->SaveCallbackCount >= 1; }, TimeoutSeconds, Label)) return;
			ASSERT_THAT(AreEqual(1, Recorder->SaveCallbackCount));
			ASSERT_THAT(AreEqual(Slot, Recorder->SaveSlotName));
			ASSERT_THAT(AreEqual(UserIndex, Recorder->SaveUserIndex));
			ASSERT_THAT(IsFalse(Recorder->bLastSaveSuccess));
			ASSERT_THAT(IsTrue(Recorder->bSaveCallbackOnGameThread));
		};

		auto CheckInvalidLoad = [&](const TCHAR* Label, const FString& Slot) -> void
		{
			Recorder->ResetLoadState();
			FStartAsyncLoadParams P{ Recorder, Slot, UserIndex };
			Harness->ProcessEvent(StartLoadFn, &P);
			if (!WaitUntil(*TestRunner, [Recorder]() { return Recorder->LoadCallbackCount >= 1; }, TimeoutSeconds, Label)) return;
			ASSERT_THAT(AreEqual(1, Recorder->LoadCallbackCount));
			ASSERT_THAT(AreEqual(Slot, Recorder->LoadSlotName));
			ASSERT_THAT(AreEqual(UserIndex, Recorder->LoadUserIndex));
			ASSERT_THAT(IsTrue(Recorder->bLoadReceivedNullObject));
			ASSERT_THAT(IsTrue(Recorder->bLoadCallbackOnGameThread));
			ASSERT_THAT(AreEqual(INDEX_NONE, Recorder->LoadedMarker));
			ASSERT_THAT(IsTrue(Recorder->LastLoadedSaveGame == nullptr));
		};

		CheckInvalidSave(TEXT("null-save empty-slot"), nullptr, FString());
		CheckInvalidSave(TEXT("valid-save empty-slot"), SaveObj, FString());
		CheckInvalidLoad(TEXT("empty-slot load"), FString());
		CheckInvalidLoad(TEXT("missing-slot load"), MissingSlotName);
	}
};
}
#endif
