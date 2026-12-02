#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeNativeScriptReloadTests
{
    struct FRuntimeNativeScriptReloadFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/native-script-phases") / Id);
        FAngelscriptRuntime Runtime;
        asIScriptEngine* InitialSDK = nullptr;
        FString SourceFile;
        FString Filename;
        explicit FRuntimeNativeScriptReloadFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        void DiscardModule(const TCHAR*)
        {
            Runtime.Stop();
            Test.TestEqual(TEXT("Every candidate SDK is released by its owning fixture"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("NativeScriptStopped File=%s Creates=%u Releases=%u"), *Filename,
                Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        bool CheckOwner()
        {
            return Test.TestTrue(TEXT("Original script and comment-only reload keep one ready Runtime SDK"), Runtime.IsReady()
                    && Runtime.GetScriptEngine() == InitialSDK && InitialSDK != nullptr)
                && Test.TestEqual(TEXT("One real disk source was loaded"), Runtime.GetDiscoveredSourceCount(), 1)
                && Test.TestEqual(TEXT("One real script module was published"), Runtime.GetPublishedModuleCount(), 1)
                && Test.TestEqual(TEXT("One SDK is created per isolated original source"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                && Test.TestEqual(TEXT("The SDK remains alive during compatible reload"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                && Test.TestFalse(TEXT("The legacy global Runtime remains dormant"), FAngelscriptEngine::IsInitialized());
        }
    };
    static bool CompileModuleWithResult(FRuntimeNativeScriptReloadFixture* Fixture, ECompileType Type,
        FName ModuleName, const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || FPaths::GetBaseFilename(Filename) != ModuleName.ToString()) return false;
        Fixture->Filename = Filename;
        Fixture->SourceFile = FPaths::ConvertRelativePathToFull(Fixture->Root / Filename);
        FPaths::NormalizeFilename(Fixture->SourceFile);
        if (!FPaths::IsUnderDirectory(Fixture->SourceFile, Fixture->Root)
            || !IFileManager::Get().MakeDirectory(*FPaths::GetPath(Fixture->SourceFile), true)
            || !FFileHelper::SaveStringToFile(Source, *Fixture->SourceFile)) return false;
        if (Type == ECompileType::FullReload)
        {
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Fixture->Root);
            Request.ScriptPackageName = TEXT("/Script/ASNativeScriptReload_") + Fixture->Id;
            Fixture->Runtime.Start(Request);
            Fixture->InitialSDK = Fixture->Runtime.GetScriptEngine();
            if (!Fixture->Runtime.IsReady())
            {
                Fixture->Test.AddInfo(TEXT("NativeScriptInitialFailure: ") + Fixture->Runtime.GetDiagnostic());
                return false;
            }
            Fixture->Test.AddInfo(FString::Printf(TEXT("NativeScriptInitial File=%s SourceFile=%s Sources=1 Modules=1 Creates=1"), *Filename, *Fixture->SourceFile));
        }
        else if (Type == ECompileType::SoftReloadOnly)
        {
            const auto Actual = Fixture->Runtime.ReloadSources();
            if (Actual != EAngelscriptSourceReloadResult::Applied && Actual != EAngelscriptSourceReloadResult::NoChanges)
            {
                Fixture->Test.AddInfo(TEXT("NativeScriptReloadFailure: ") + Fixture->Runtime.GetDiagnostic());
                return false;
            }
            Fixture->Test.AddInfo(FString::Printf(TEXT("NativeScriptReload File=%s Outcome=%d SameSDK=1 Sources=1 Modules=1 Creates=1 Releases=0"), *Filename, int32(Actual)));
        }
        else return false;
        if (!Fixture->CheckOwner()) return false;
        Result = ECompileResult::FullyHandled;
        return true;
    }
}
using namespace AngelscriptRuntimeNativeScriptReloadTests;

// Retained NativeScript Phase2A/B/C keep their original scripts and assertions.
// These scenes prove compilation and compatible reload, not PIE dispatch.
TEST_CLASS_WITH_FLAGS(NativeScriptHotReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
static bool VerifyNativeScriptHotReloadInline(
	FAutomationTestBase& Test,
	const TCHAR* GroupLabel,
	const TArray<TPair<FString, FString>>& InlineScripts)
{
	for (int32 Index = 0; Index < InlineScripts.Num(); ++Index)
	{
		const FString& Filename = InlineScripts[Index].Key;
		const FString& Source   = InlineScripts[Index].Value;

		FRuntimeNativeScriptReloadFixture Engine(Test);

		const FName ModuleName(*FPaths::GetBaseFilename(Filename));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		ECompileResult InitialCompileResult = ECompileResult::Error;
		if (!Test.TestTrue(
			FString::Printf(TEXT("%s should compile '%s' before reload"), GroupLabel, *Filename),
			CompileModuleWithResult(&Engine, ECompileType::FullReload, ModuleName, Filename, Source, InitialCompileResult)))
		{
			return false;
		}

		FString ReloadSource = Source;
		ReloadSource += TEXT("\n// hot reload verification marker\n");
		ECompileResult ReloadCompileResult = ECompileResult::Error;
		if (!Test.TestTrue(
			FString::Printf(TEXT("%s should hot reload '%s' through the compile wrapper"), GroupLabel, *Filename),
			CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, ModuleName, Filename, ReloadSource, ReloadCompileResult)))
		{
			return false;
		}

		if (!Test.TestTrue(
			FString::Printf(TEXT("%s should keep '%s' on a handled reload path"), GroupLabel, *Filename),
			ReloadCompileResult == ECompileResult::FullyHandled || ReloadCompileResult == ECompileResult::PartiallyHandled))
		{
			return false;
		}
	}

	return true;
}

static bool NativeScriptHotReloadPhase2A(FAutomationTestBase& Test)
{
return VerifyNativeScriptHotReloadInline(
		Test,
		TEXT("Phase2A"),
		{
			{
				TEXT("HotReloadPhase2AEnum.as"),
				TEXT(R"AS(
UENUM()
enum class ENativeHotReloadPhase2AEnum : uint8
{
	ValueA,
	ValueB,
	ValueC,
};
)AS")
			},
			{
				TEXT("HotReloadPhase2AInheritance.as"),
				TEXT(R"AS(
UCLASS()
class UNativeHotReloadPhase2ABase : UObject
{
	UFUNCTION(BlueprintEvent)
	int GetValue()
	{
		return 10;
	}
};

UCLASS()
class UNativeHotReloadPhase2ADerived : UNativeHotReloadPhase2ABase
{
	UFUNCTION(BlueprintOverride)
	int GetValue()
	{
		return 20;
	}
};
)AS")
			},
			{
				TEXT("HotReloadPhase2AHandles.as"),
				TEXT(R"AS(
UCLASS()
class UNativeHotReloadPhase2AHandleCarrier : UObject
{
	UPROPERTY()
	UObject HandleRef = nullptr;

	UFUNCTION()
	bool HasHandle()
	{
		return HandleRef != nullptr;
	}
};
)AS")
			},
		});
}

static bool NativeScriptHotReloadPhase2B(FAutomationTestBase& Test)
{
return VerifyNativeScriptHotReloadInline(
		Test,
		TEXT("Phase2B"),
		{
			{
				TEXT("HotReloadPhase2BTagCarrier.as"),
				TEXT(R"AS(
UCLASS()
class UNativeHotReloadPhase2BTagCarrier : UObject
{
	UPROPERTY()
	TArray<FName> Tags;

	UFUNCTION()
	void AddTag(FName Tag)
	{
		Tags.Add(Tag);
	}

	UFUNCTION()
	bool HasTag(FName Tag) const
	{
		return Tags.Contains(Tag);
	}
};
)AS")
			},
			{
				TEXT("HotReloadPhase2BSystemUtils.as"),
				TEXT(R"AS(
UCLASS()
class UNativeHotReloadPhase2BSystemUtils : UObject
{
	UFUNCTION()
	int Clamp(int Value, int Min, int Max)
	{
		if (Value < Min) return Min;
		if (Value > Max) return Max;
		return Value;
	}

	UFUNCTION()
	float Lerp(float A, float B, float Alpha)
	{
		return A + (B - A) * Alpha;
	}
};
)AS")
			},
			{
				TEXT("HotReloadPhase2BActorLifecycle.as"),
				TEXT(R"AS(
UCLASS()
class ANativeHotReloadPhase2BActor : AActor
{
	UPROPERTY()
	int LifecycleCounter = 0;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		LifecycleCounter += 1;
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		LifecycleCounter = 0;
	}
};
)AS")
			},
			{
				TEXT("HotReloadPhase2BMathNamespace.as"),
				TEXT(R"AS(
namespace NativeHotReloadMath
{
	float Square(float X) { return X * X; }
	float Cube(float X) { return X * X * X; }
}

UCLASS()
class UNativeHotReloadPhase2BMathCarrier : UObject
{
	UFUNCTION()
	float ComputeSquare(float X)
	{
		return NativeHotReloadMath::Square(X);
	}
};
)AS")
			},
		});
}

static bool NativeScriptHotReloadPhase2C(FAutomationTestBase& Test)
{
const FString RelativeFilename = TEXT("Script/Tests/Test_ExampleActorFixture.as");
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("Angelscript"));
	if (!Test.TestTrue(TEXT("The owning plugin is available for its retained fixture"), Plugin.IsValid())) return false;
	const FString AbsoluteFilename = Plugin->GetBaseDir() / TEXT("Source/AngelscriptTest/Bindings/Fixtures/Test_ExampleActorFixture.as");
	FString Source;
	if (!FFileHelper::LoadFileToString(Source, *AbsoluteFilename))
	{
		Test.AddError(FString::Printf(TEXT("Phase2C should load source from %s"), *RelativeFilename));
		return false;
	}

	return VerifyNativeScriptHotReloadInline(
		Test,
		TEXT("Phase2C"),
		{
			TPair<FString, FString>(RelativeFilename, Source),
		});
}

public:
	TEST_METHOD(Phase2A)
	{
		ASSERT_THAT(IsTrue(NativeScriptHotReloadPhase2A(*TestRunner)));
	}

	TEST_METHOD(Phase2B)
	{
		ASSERT_THAT(IsTrue(NativeScriptHotReloadPhase2B(*TestRunner)));
	}

	TEST_METHOD(Phase2C)
	{
		ASSERT_THAT(IsTrue(NativeScriptHotReloadPhase2C(*TestRunner)));
	}
};

#endif
