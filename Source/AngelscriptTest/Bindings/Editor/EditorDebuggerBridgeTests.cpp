// Verifies FAngelscriptEditorDebugBridge delegates and FAngelscriptDebugServer lifecycle in Editor.
#include "CQTest.h"

#include "Core/AngelscriptEditorDebugBridge.h"
#include "Core/AngelscriptEngine.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "Misc/ScopeExit.h"

#include <atomic>

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

namespace EditorDebuggerBridgeTestsPrivate
{
	static int32 AllocEditorDebugTestPort()
	{
		static std::atomic<int32> NextPort{ 38900 };
		return NextPort.fetch_add(1);
	}

	TEST_CLASS_WITH_FLAGS(EditorDebuggerBridge, "Angelscript.UnitTest.Editor",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
	{
		TEST_METHOD(EditorDebugBridgeDelegatesRoundTripAndUnbindCleanly)
		{
			// 1. GetDebugListAssets broadcast
			TArray<FString> CapturedAssets;
			UASClass* CapturedListClass = nullptr;
			int32 ListCallCount = 0;
			const FDelegateHandle ListHandle = FAngelscriptEditorDebugBridge::GetDebugListAssets().AddLambda(
				[&](TArray<FString> InAssets, UASClass* InClass)
				{
					++ListCallCount;
					CapturedAssets = MoveTemp(InAssets);
					CapturedListClass = InClass;
				});
			ON_SCOPE_EXIT
			{
				FAngelscriptEditorDebugBridge::GetDebugListAssets().Remove(ListHandle);
			};

			FAngelscriptEditorDebugBridge::GetDebugListAssets().Broadcast(
				{ TEXT("/Game/TestAssetA"), TEXT("/Game/TestAssetB") },
				nullptr);
			ASSERT_THAT(AreEqual(1, ListCallCount, TEXT("GetDebugListAssets delegate should fire once")));
			ASSERT_THAT(AreEqual(2, CapturedAssets.Num(), TEXT("GetDebugListAssets should deliver both asset paths")));
			ASSERT_THAT(AreEqual(FString(TEXT("/Game/TestAssetA")), CapturedAssets[0]));
			ASSERT_THAT(IsNull(CapturedListClass));

			// 2. GetEditorCreateBlueprint broadcast
			int32 CreateBpCallCount = 0;
			const FDelegateHandle CreateBpHandle = FAngelscriptEditorDebugBridge::GetEditorCreateBlueprint().AddLambda(
				[&](UASClass* InClass)
				{
					(void)InClass;
					++CreateBpCallCount;
				});
			ON_SCOPE_EXIT
			{
				FAngelscriptEditorDebugBridge::GetEditorCreateBlueprint().Remove(CreateBpHandle);
			};

			FAngelscriptEditorDebugBridge::GetEditorCreateBlueprint().Broadcast(nullptr);
			ASSERT_THAT(AreEqual(1, CreateBpCallCount, TEXT("GetEditorCreateBlueprint delegate should fire once")));

			// 3. GetEditorGetCreateBlueprintDefaultAssetPath execute (preserve any existing Editor binding)
			FAngelscriptEditorGetCreateBlueprintDefaultAssetPath SavedDefaultPathDelegate =
				FAngelscriptEditorDebugBridge::GetEditorGetCreateBlueprintDefaultAssetPath();
			ON_SCOPE_EXIT
			{
				FAngelscriptEditorDebugBridge::GetEditorGetCreateBlueprintDefaultAssetPath() = SavedDefaultPathDelegate;
			};

			FAngelscriptEditorDebugBridge::GetEditorGetCreateBlueprintDefaultAssetPath().BindLambda(
				[](UASClass* InClass) -> FString
				{
					(void)InClass;
					return TEXT("/Game/Generated/TestBlueprint");
				});
			ASSERT_THAT(IsTrue(
				FAngelscriptEditorDebugBridge::GetEditorGetCreateBlueprintDefaultAssetPath().IsBound(),
				TEXT("Default asset path delegate should be bound")));
			const FString DefaultPath =
				FAngelscriptEditorDebugBridge::GetEditorGetCreateBlueprintDefaultAssetPath().Execute(nullptr);
			ASSERT_THAT(AreEqual(FString(TEXT("/Game/Generated/TestBlueprint")), DefaultPath));
		}

		TEST_METHOD(DebugServerStartupTickAndCleanTeardownInEditor)
		{
#if WITH_AS_DEBUGSERVER
			const int32 TestPort = AllocEditorDebugTestPort();
			FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine();
			TUniquePtr<FAngelscriptDebugServer> TestServer =
				MakeUnique<FAngelscriptDebugServer>(CurrentEngine, TestPort);

			ASSERT_THAT(IsTrue(TestServer->IsListening(), TEXT("FAngelscriptDebugServer should listen on test port in Editor")));
			ASSERT_THAT(AreEqual(static_cast<uint16>(TestPort), TestServer->GetListeningPort(), TEXT("Listening port should match requested test port")));
			ASSERT_THAT(IsFalse(TestServer->HasAnyClients(), TEXT("Fresh debug server should have no clients")));
			ASSERT_THAT(IsFalse(TestServer->bIsDebugging, TEXT("Fresh debug server should not be in debugging state")));

			// ProcessMessages / Tick should be safe with zero clients
			TestServer->Tick();
			TestServer->ProcessMessages();

			// Clean teardown
			TestServer.Reset();
			ASSERT_THAT(IsNull(TestServer.Get(), TEXT("TestServer should be cleanly destroyed")));
#endif
		}
	};
}

#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
