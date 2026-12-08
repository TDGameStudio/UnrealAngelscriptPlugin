#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Net/UnrealNetwork.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeNetworkReloadTests
{
	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}


    struct FRuntimeNetworkReloadFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/network-reload-metadata") / Id);
        FAngelscriptEngine Runtime;
        asIScriptEngine* SDK = nullptr;
        FString Filename;
        FString SourceFile;
        UClass* ActiveClass = nullptr;
        TArray<TStrongObjectPtr<UObject>> Pins;
        bool bStopped = false;
        explicit FRuntimeNetworkReloadFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        bool Write(FName Module, const FString& InFilename, const FString& Source)
        {
            if (FPaths::GetBaseFilename(InFilename) != Module.ToString()) return false;
            Filename = InFilename; SourceFile = FPaths::ConvertRelativePathToFull(Root / Filename); FPaths::NormalizeFilename(SourceFile);
            return FPaths::IsUnderDirectory(SourceFile, Root) && IFileManager::Get().MakeDirectory(*FPaths::GetPath(SourceFile), true)
                && FFileHelper::SaveStringToFile(Source, *SourceFile);
        }
        bool SameOwner()
        {
            return Test.TestTrue(TEXT("Network metadata reload keeps one ready Runtime SDK"), Runtime.IsReady() && SDK && Runtime.GetScriptEngine() == SDK)
                && Test.TestEqual(TEXT("Network metadata source count"), Runtime.GetDiscoveredSourceCount(), 1)
                && Test.TestEqual(TEXT("Network metadata module count"), Runtime.GetPublishedModuleCount(), 1)
                && Test.TestEqual(TEXT("Network metadata SDK creates"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                && Test.TestEqual(TEXT("Network metadata SDK stays alive"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                && Test.TestFalse(TEXT("Legacy Runtime stays dormant"), FAngelscriptEngine::IsInitialized());
        }
        void RetainOldMetadata()
        {
            if (!ActiveClass) return;
            Pins.Emplace(ActiveClass);
            if (UObject* CDO = ActiveClass->GetDefaultObject(false)) Pins.Emplace(CDO);
            for (TFieldIterator<UFunction> It(ActiveClass, EFieldIteratorFlags::ExcludeSuper); It; ++It) Pins.Emplace(*It);
        }
        void DiscardModule(const TCHAR*)
        {
            if (bStopped) return;
            bStopped = true; Pins.Reset(); Runtime.Stop();
            Test.TestEqual(TEXT("Network metadata owner releases every SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("NetworkReloadStopped File=%s Creates=%u Releases=%u"), *Filename, Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        ~FRuntimeNetworkReloadFixture() { DiscardModule(nullptr); }
    };
    static UClass* FindGeneratedClass(FRuntimeNetworkReloadFixture* Fixture, FName Name)
    { Fixture->ActiveClass = Fixture->Runtime.FindScriptClass(Name.ToString()); return Fixture->ActiveClass; }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    { return Class ? Class->FindFunctionByName(FName(Name)) : nullptr; }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeNetworkReloadFixture* Fixture, FName Module, const FString& Filename, const FString& Source)
    {
        if (!Fixture || !Fixture->Write(Module, Filename, Source)) return false;
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Fixture->Root);
        Request.ScriptPackageName = TEXT("/Script/ASNetworkReload_") + Fixture->Id;
        Fixture->Runtime.Start(Request); Fixture->SDK = Fixture->Runtime.GetScriptEngine();
        if (!Fixture->Runtime.IsReady()) { Fixture->Test.AddInfo(TEXT("NetworkReloadStartupFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        Fixture->Test.AddInfo(FString::Printf(TEXT("NetworkReloadInitial File=%s SourceFile=%s Sources=1 Modules=1 Creates=1"), *Filename, *Fixture->SourceFile));
        return Fixture->SameOwner();
    }
    static bool CompileModuleWithResult(FRuntimeNetworkReloadFixture* Fixture, ECompileType Type, FName Module,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || Type != ECompileType::FullReload || !Fixture->Write(Module, Filename, Source)) return false;
        Fixture->RetainOldMetadata();
        if (Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural) != EAngelscriptSourceReloadResult::Applied)
        { Fixture->Test.AddInfo(TEXT("NetworkReloadFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        if (!Fixture->SameOwner()) return false;
        Result = ECompileResult::FullyHandled;
        Fixture->Test.AddInfo(FString::Printf(TEXT("NetworkReloadApplied File=%s Structural=1 SameSDK=1"), *Filename)); return true;
    }
}
using namespace AngelscriptRuntimeNetworkReloadTests;
#define ASTEST_AS(SourceLiteral) AngelscriptRuntimeNetworkReloadTests::NormalizeInlineASSource(TEXT(SourceLiteral))

// Original reflection/validation/lifetime checks do not create network transport.
TEST_CLASS_WITH_FLAGS(NetworkReloadMetadata, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName RpcModuleName = FName(TEXT("HotReloadNetworkingRpc"));
	inline static const FString RpcFilename = FString(TEXT("HotReloadNetworkingRpc.as"));
	inline static const FName RpcClassName = FName(TEXT("AHotReloadNetworkingRpcActor"));

	inline static const FName ReplicationModuleName = FName(TEXT("HotReloadNetworkingReplication"));
	inline static const FString ReplicationFilename = FString(TEXT("HotReloadNetworkingReplication.as"));
	inline static const FName ReplicationClassName = FName(TEXT("AHotReloadNetworkingReplicationActor"));

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static bool HasReplicatedProperty(const UASClass* ScriptClass, const FProperty* ExpectedProperty)
	{
		if (ScriptClass == nullptr || ExpectedProperty == nullptr)
		{
			return false;
		}

		TArray<FLifetimeProperty> LifetimeProperties;
		ScriptClass->GetLifetimeScriptReplicationList(LifetimeProperties);
		for (const FLifetimeProperty& LifetimeProperty : LifetimeProperties)
		{
			if (ExpectedProperty->RepIndex == LifetimeProperty.RepIndex)
			{
				return true;
			}
		}

		return false;
	}

public:
	TEST_METHOD(RpcFlagsAndValidateCacheUpdateAfterFullReload)
	{
		FRuntimeNetworkReloadFixture Engine(*TestRunner);

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*RpcModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class AHotReloadNetworkingRpcActor : AActor
			{
				AHotReloadNetworkingRpcActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Client, Reliable)
				void RoutedAction(int Value)
				{
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, RpcModuleName, RpcFilename, ReloadV1Source),
			TEXT("Initial networking RPC module should compile")));

		UClass* ClassBeforeReload = FindGeneratedClass(&Engine, RpcClassName);
		ASSERT_THAT(IsNotNull(ClassBeforeReload, TEXT("RPC class should exist before reload")));

		UFunction* RoutedActionBeforeReload = AngelscriptRuntimeNetworkReloadTests::FindGeneratedFunction(ClassBeforeReload, TEXT("RoutedAction"));
		ASSERT_THAT(IsNotNull(RoutedActionBeforeReload, TEXT("RoutedAction should exist before reload")));
		ASSERT_THAT(IsTrue(RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_Net), TEXT("Initial RPC should carry FUNC_Net")));
		ASSERT_THAT(IsTrue(RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_NetClient), TEXT("Initial RPC should be a Client RPC")));
		ASSERT_THAT(IsTrue(RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_NetReliable), TEXT("Initial RPC should be reliable")));
		ASSERT_THAT(IsFalse(RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_NetServer), TEXT("Initial RPC should not be a Server RPC")));
		ASSERT_THAT(IsFalse(RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_NetValidate), TEXT("Initial RPC should not carry validation")));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class AHotReloadNetworkingRpcActor : AActor
			{
				AHotReloadNetworkingRpcActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server, Reliable, WithValidation)
				void RoutedAction(int Value)
				{
				}

				UFUNCTION()
				bool RoutedAction_Validate(int Value)
				{
					return Value >= 0;
				}
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, RpcModuleName, RpcFilename, ReloadV2Source, ReloadResult),
			TEXT("Networking RPC full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Networking RPC full reload should be handled")));

		UClass* ClassAfterReload = FindGeneratedClass(&Engine, RpcClassName);
		ASSERT_THAT(IsNotNull(ClassAfterReload, TEXT("RPC class should exist after reload")));
		ASSERT_THAT(AreNotEqual(ClassBeforeReload, ClassAfterReload, TEXT("RPC full reload should replace the generated class")));

		UFunction* RoutedActionAfterReload = AngelscriptRuntimeNetworkReloadTests::FindGeneratedFunction(ClassAfterReload, TEXT("RoutedAction"));
		UFunction* ValidateAfterReload = AngelscriptRuntimeNetworkReloadTests::FindGeneratedFunction(ClassAfterReload, TEXT("RoutedAction_Validate"));
		ASSERT_THAT(IsNotNull(RoutedActionAfterReload, TEXT("RoutedAction should exist after reload")));
		ASSERT_THAT(IsNotNull(ValidateAfterReload, TEXT("RoutedAction_Validate should exist after reload")));
		ASSERT_THAT(AreNotEqual(RoutedActionBeforeReload, RoutedActionAfterReload, TEXT("RPC full reload should replace the routed UFunction")));

		ASSERT_THAT(IsTrue(RoutedActionAfterReload->HasAnyFunctionFlags(FUNC_Net), TEXT("Reloaded RPC should carry FUNC_Net")));
		ASSERT_THAT(IsTrue(RoutedActionAfterReload->HasAnyFunctionFlags(FUNC_NetServer), TEXT("Reloaded RPC should be a Server RPC")));
		ASSERT_THAT(IsTrue(RoutedActionAfterReload->HasAnyFunctionFlags(FUNC_NetReliable), TEXT("Reloaded RPC should be reliable")));
		ASSERT_THAT(IsTrue(RoutedActionAfterReload->HasAnyFunctionFlags(FUNC_NetValidate), TEXT("Reloaded RPC should carry validation")));
		ASSERT_THAT(IsFalse(RoutedActionAfterReload->HasAnyFunctionFlags(FUNC_NetClient), TEXT("Reloaded RPC should not keep the old Client flag")));
		ASSERT_THAT(IsFalse(ValidateAfterReload->HasAnyFunctionFlags(FUNC_Net), TEXT("Validation companion should not be generated as a routed RPC")));

		UASFunction* RoutedASFunction = Cast<UASFunction>(RoutedActionAfterReload);
		ASSERT_THAT(IsNotNull(RoutedASFunction, TEXT("Reloaded routed RPC should be a UASFunction")));
		ASSERT_THAT(AreEqual(ValidateAfterReload, RoutedASFunction->GetRuntimeValidateFunction(), TEXT("Reloaded RPC should resolve its newest validation companion")));

		ASSERT_THAT(IsTrue(RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_NetClient), TEXT("Old RPC should keep its original Client flag")));
		ASSERT_THAT(IsFalse(RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_NetValidate), TEXT("Old RPC should keep its original non-validated state")));
		if (RoutedASFunction && RoutedActionAfterReload && RoutedActionBeforeReload && ValidateAfterReload) TestRunner->AddInfo(FString::Printf(TEXT("NetworkReloadRpc NewClass=%d NewFunction=%d Server=%d Reliable=%d Validate=%d OldClient=%d OldValidate=%d CacheCurrent=%d"), ClassAfterReload != ClassBeforeReload, RoutedActionAfterReload != RoutedActionBeforeReload, RoutedActionAfterReload->HasAnyFunctionFlags(FUNC_NetServer), RoutedActionAfterReload->HasAnyFunctionFlags(FUNC_NetReliable), RoutedActionAfterReload->HasAnyFunctionFlags(FUNC_NetValidate), RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_NetClient), RoutedActionBeforeReload->HasAnyFunctionFlags(FUNC_NetValidate), RoutedASFunction->GetRuntimeValidateFunction() == ValidateAfterReload));
	}

	TEST_METHOD(ReplicationMetadataAndLifetimeListUpdateAfterFullReload)
	{
		FRuntimeNetworkReloadFixture Engine(*TestRunner);

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ReplicationModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class AHotReloadNetworkingReplicationActor : AActor
			{
				AHotReloadNetworkingReplicationActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				int Score = 1;
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, ReplicationModuleName, ReplicationFilename, ReloadV1Source),
			TEXT("Initial networking replication module should compile")));

		UClass* ClassBeforeReload = FindGeneratedClass(&Engine, ReplicationClassName);
		ASSERT_THAT(IsNotNull(ClassBeforeReload, TEXT("Replication class should exist before reload")));

		FProperty* ScoreBeforeReload = FindFProperty<FProperty>(ClassBeforeReload, TEXT("Score"));
		ASSERT_THAT(IsNotNull(ScoreBeforeReload, TEXT("Score should exist before reload")));
		ASSERT_THAT(IsTrue(ScoreBeforeReload->HasAnyPropertyFlags(CPF_Net), TEXT("Initial Score should be replicated")));
		ASSERT_THAT(IsFalse(ScoreBeforeReload->HasAnyPropertyFlags(CPF_RepNotify), TEXT("Initial Score should not be RepNotify")));
		ASSERT_THAT(AreEqual(COND_None, ScoreBeforeReload->GetBlueprintReplicationCondition(), TEXT("Initial Score should use unconditional replication")));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class AHotReloadNetworkingReplicationActor : AActor
			{
				AHotReloadNetworkingReplicationActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(ReplicatedUsing=OnRep_Score, ReplicationCondition=OwnerOnly)
				int Score = 2;

				UFUNCTION()
				void OnRep_Score()
				{
				}
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, ReplicationModuleName, ReplicationFilename, ReloadV2Source, ReloadResult),
			TEXT("Networking replication full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Networking replication full reload should be handled")));

		UClass* ClassAfterReload = FindGeneratedClass(&Engine, ReplicationClassName);
		ASSERT_THAT(IsNotNull(ClassAfterReload, TEXT("Replication class should exist after reload")));
		ASSERT_THAT(AreNotEqual(ClassBeforeReload, ClassAfterReload, TEXT("Replication full reload should replace the generated class")));

		FProperty* ScoreAfterReload = FindFProperty<FProperty>(ClassAfterReload, TEXT("Score"));
		UFunction* RepNotifyFunction = AngelscriptRuntimeNetworkReloadTests::FindGeneratedFunction(ClassAfterReload, TEXT("OnRep_Score"));
		ASSERT_THAT(IsNotNull(ScoreAfterReload, TEXT("Score should exist after reload")));
		ASSERT_THAT(IsNotNull(RepNotifyFunction, TEXT("OnRep_Score should exist after reload")));

		ASSERT_THAT(IsTrue(ScoreAfterReload->HasAnyPropertyFlags(CPF_Net), TEXT("Reloaded Score should remain replicated")));
		ASSERT_THAT(IsTrue(ScoreAfterReload->HasAnyPropertyFlags(CPF_RepNotify), TEXT("Reloaded Score should carry RepNotify")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_Score")), ScoreAfterReload->RepNotifyFunc, TEXT("Reloaded Score should point at the RepNotify function")));
		ASSERT_THAT(AreEqual(COND_OwnerOnly, ScoreAfterReload->GetBlueprintReplicationCondition(), TEXT("Reloaded Score should use the new replication condition")));
		ASSERT_THAT(IsFalse(RepNotifyFunction->HasAnyFunctionFlags(FUNC_Net), TEXT("RepNotify function should not be routed as an RPC")));

		UASClass* ScriptClassAfterReload = Cast<UASClass>(ClassAfterReload);
		ASSERT_THAT(IsNotNull(ScriptClassAfterReload, TEXT("Reloaded replication class should be a UASClass")));
		ASSERT_THAT(IsTrue(HasReplicatedProperty(ScriptClassAfterReload, ScoreAfterReload), TEXT("Reloaded lifetime replication list should include Score")));

		ASSERT_THAT(IsFalse(ScoreBeforeReload->HasAnyPropertyFlags(CPF_RepNotify), TEXT("Old Score property should keep its original non-RepNotify state")));
		ASSERT_THAT(AreEqual(COND_None, ScoreBeforeReload->GetBlueprintReplicationCondition(), TEXT("Old Score property should keep its original replication condition")));
		if (ScriptClassAfterReload && ScoreAfterReload && ScoreBeforeReload) TestRunner->AddInfo(FString::Printf(TEXT("NetworkReloadReplication NewClass=%d Net=%d Notify=%d OwnerOnly=%d Lifetime=%d OldNotify=%d OldUnconditional=%d"), ClassAfterReload != ClassBeforeReload, ScoreAfterReload->HasAnyPropertyFlags(CPF_Net), ScoreAfterReload->HasAnyPropertyFlags(CPF_RepNotify), ScoreAfterReload->GetBlueprintReplicationCondition() == COND_OwnerOnly, HasReplicatedProperty(ScriptClassAfterReload, ScoreAfterReload), ScoreBeforeReload->HasAnyPropertyFlags(CPF_RepNotify), ScoreBeforeReload->GetBlueprintReplicationCondition() == COND_None));
	}
};

#undef ASTEST_AS
#endif
