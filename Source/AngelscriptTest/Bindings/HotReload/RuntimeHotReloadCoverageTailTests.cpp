// HotReload coverage tail: Actor DefaultComponent structural reload, Delegate/BlueprintEvent reload, and .as file removal retirement.
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Components/ActorTestSpawner.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeHotReloadCoverageTailTestsPrivate
{
static bool WriteScriptFile(const FString& Path, const FString& Source)
{
	return IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)
		&& FFileHelper::SaveStringToFile(Source, *Path);
}

TEST_CLASS_WITH_FLAGS(HotReloadTail, "Angelscript.UnitTest.Editor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ActorDefaultComponentStructuralReload)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/editor-hot-reload/comp-reload") / Id);
		const FString FilePath = Root / TEXT("CompReloadActor.as");
		const FString ClassName = TEXT("ACompReloadActor_") + Id;

		FString SourceV1 = TEXT(R"AS(
UCLASS()
class __CLASS__ : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UFUNCTION()
	int CountComponents()
	{
		return Root != nullptr ? 1 : 0;
	}
}
)AS");
		SourceV1.ReplaceInline(TEXT("__CLASS__"), *ClassName);

		FString SourceV2 = TEXT(R"AS(
UCLASS()
class __CLASS__ : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USceneComponent ExtraChild;

	UFUNCTION()
	int CountComponents()
	{
		return (Root != nullptr && ExtraChild != nullptr) ? 2 : 0;
	}
}
)AS");
		SourceV2.ReplaceInline(TEXT("__CLASS__"), *ClassName);

		ASSERT_THAT(IsTrue(WriteScriptFile(FilePath, SourceV1)));
		ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root, false, true); };

		FAngelscriptRuntime Runtime;
		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptCompReload_") + Id;
		Runtime.Start(Request);
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		if (!Runtime.IsReady()) return;

		UClass* ClassV1 = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(ClassV1));
		if (!ClassV1) return;

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		UWorld* World = &Spawner.GetWorld();
		ASSERT_THAT(IsNotNull(World));
		if (!World) return;

		AActor* ActorV1 = World->SpawnActor<AActor>(ClassV1);
		ASSERT_THAT(IsNotNull(ActorV1));
		if (!ActorV1) return;
		{
			UFunction* Fn = ClassV1->FindFunctionByName(TEXT("CountComponents"));
			ASSERT_THAT(IsNotNull(Fn));
			int32 Out = 0;
			ActorV1->ProcessEvent(Fn, &Out);
			ASSERT_THAT(AreEqual(1, Out));
		}

		ASSERT_THAT(IsTrue(WriteScriptFile(FilePath, SourceV2)));
		TestRunner->AddExpectedError(TEXT("Full Reload is required"), EAutomationExpectedErrorFlags::Contains, 1);
		EAngelscriptSourceReloadResult ReloadRes = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		ASSERT_THAT(AreEqual(static_cast<int32>(EAngelscriptSourceReloadResult::RequiresStructuralReload), static_cast<int32>(ReloadRes)));
		ReloadRes = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
		ASSERT_THAT(AreEqual(static_cast<int32>(EAngelscriptSourceReloadResult::Applied), static_cast<int32>(ReloadRes), *Runtime.GetDiagnostic()));

		UClass* ClassV2 = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(ClassV2));
		ASSERT_THAT(IsNotNull(FindFProperty<FObjectPropertyBase>(ClassV2, TEXT("ExtraChild"))));
		if (!ClassV2) return;

		AActor* ActorV2 = World->SpawnActor<AActor>(ClassV2);
		ASSERT_THAT(IsNotNull(ActorV2));
		if (!ActorV2) return;
		{
			UFunction* Fn = ClassV2->FindFunctionByName(TEXT("CountComponents"));
			ASSERT_THAT(IsNotNull(Fn));
			int32 Out = 0;
			ActorV2->ProcessEvent(Fn, &Out);
			ASSERT_THAT(AreEqual(2, Out));
		}
	}

	TEST_METHOD(BlueprintEventCompatibleHotReload)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/editor-hot-reload/bpevent-reload") / Id);
		const FString FilePath = Root / TEXT("BlueprintEventReload.as");
		const FString ClassName = TEXT("UBlueprintEventReloadHost_") + Id;

		FString SourceV1 = TEXT(R"AS(
UCLASS()
class __CLASS__ : UObject
{
	UPROPERTY()
	int Total = 0;

	UFUNCTION()
	void Trigger(int Value)
	{
		HandleSignal(Value);
	}

	UFUNCTION(BlueprintEvent)
	void HandleSignal(int Delta)
	{
		Total += Delta;
	}
}
)AS");
		SourceV1.ReplaceInline(TEXT("__CLASS__"), *ClassName);

		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("Total += Delta;"), TEXT("Total += Delta * 10;"));

		ASSERT_THAT(IsTrue(WriteScriptFile(FilePath, SourceV1)));
		ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root, false, true); };

		FAngelscriptRuntime Runtime;
		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptBPEventReload_") + Id;
		Runtime.Start(Request);
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		if (!Runtime.IsReady()) return;

		UClass* Class = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(Class));
		if (!Class) return;
		UObject* Host = NewObject<UObject>(GetTransientPackage(), Class);
		ASSERT_THAT(IsNotNull(Host));
		FIntProperty* TotalProp = FindFProperty<FIntProperty>(Class, TEXT("Total"));
		UFunction* TriggerFn = Class->FindFunctionByName(TEXT("Trigger"));
		ASSERT_THAT(IsNotNull(TotalProp));
		ASSERT_THAT(IsNotNull(TriggerFn));
		if (!Host || !TotalProp || !TriggerFn) return;

		int32 Input = 3;
		Host->ProcessEvent(TriggerFn, &Input);
		ASSERT_THAT(AreEqual(3, TotalProp->GetPropertyValue_InContainer(Host)));

		ASSERT_THAT(IsTrue(WriteScriptFile(FilePath, SourceV2)));
		EAngelscriptSourceReloadResult ReloadRes = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		ASSERT_THAT(AreEqual(static_cast<int32>(EAngelscriptSourceReloadResult::Applied), static_cast<int32>(ReloadRes), *Runtime.GetDiagnostic()));

		ASSERT_THAT(AreEqual(3, TotalProp->GetPropertyValue_InContainer(Host), TEXT("Live instance state should be preserved across BlueprintEvent compatible reload")));
		Input = 4;
		Host->ProcessEvent(TriggerFn, &Input);
		ASSERT_THAT(AreEqual(43, TotalProp->GetPropertyValue_InContainer(Host), TEXT("Updated BlueprintEvent body should execute on live instance")));
	}

	TEST_METHOD(FileRemovalRetiresClassAndPreservesSiblings)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/editor-hot-reload/file-removal") / Id);
		const FString KeepPath = Root / TEXT("KeepSibling.as");
		const FString RemovePath = Root / TEXT("RemoveTarget.as");
		const FString KeepClass = TEXT("UKeepSibling_") + Id;
		const FString RemoveClass = TEXT("URemoveTarget_") + Id;

		FString KeepSource = FString::Printf(TEXT("UCLASS()\nclass %s : UObject\n{\n\tUFUNCTION()\n\tint Ping() { return 77; }\n}\n"), *KeepClass);
		FString RemoveSource = FString::Printf(TEXT("UCLASS()\nclass %s : UObject\n{\n\tUFUNCTION()\n\tint Ping() { return 99; }\n}\n"), *RemoveClass);

		ASSERT_THAT(IsTrue(WriteScriptFile(KeepPath, KeepSource)));
		ASSERT_THAT(IsTrue(WriteScriptFile(RemovePath, RemoveSource)));
		ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root, false, true); };

		FAngelscriptRuntime Runtime;
		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptFileRemove_") + Id;
		Runtime.Start(Request);
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		if (!Runtime.IsReady()) return;

		ASSERT_THAT(IsNotNull(Runtime.FindScriptClass(*KeepClass)));
		ASSERT_THAT(IsNotNull(Runtime.FindScriptClass(*RemoveClass)));

		ASSERT_THAT(IsTrue(IFileManager::Get().Delete(*RemovePath, false, true, true)));
		EAngelscriptSourceReloadResult ReloadRes = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		if (ReloadRes == EAngelscriptSourceReloadResult::RequiresStructuralReload)
		{
			ReloadRes = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
		}
		ASSERT_THAT(AreEqual(static_cast<int32>(EAngelscriptSourceReloadResult::Applied), static_cast<int32>(ReloadRes), *Runtime.GetDiagnostic()));

		ASSERT_THAT(IsNull(Runtime.FindScriptClass(*RemoveClass), TEXT("Deleted .as file class should be retired")));
		UClass* Surviving = Runtime.FindScriptClass(*KeepClass);
		ASSERT_THAT(IsNotNull(Surviving, TEXT("Sibling .as file class should survive removal")));
		if (!Surviving) return;

		UObject* Obj = NewObject<UObject>(GetTransientPackage(), Surviving);
		UFunction* PingFn = Surviving->FindFunctionByName(TEXT("Ping"));
		ASSERT_THAT(IsNotNull(Obj));
		ASSERT_THAT(IsNotNull(PingFn));
		if (!Obj || !PingFn) return;
		int32 Val = 0;
		Obj->ProcessEvent(PingFn, &Val);
		ASSERT_THAT(AreEqual(77, Val));
	}
};
}
#endif
