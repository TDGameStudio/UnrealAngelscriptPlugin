#include "TestHarness.h"

#include "Async/ParallelFor.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace RuntimeSafetyRegression_Private
{
	struct FScopedScriptDir
	{
		FString Root;

		explicit FScopedScriptDir(const TCHAR* Prefix)
			: Root(FPaths::ConvertRelativePathToFull(
				FPaths::ProjectSavedDir() / TEXT("AgentTemp/safety-tests") / (FString(Prefix) + TEXT("_") + FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8))))
		{
			IFileManager::Get().MakeDirectory(*Root, true);
		}

		~FScopedScriptDir()
		{
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}

		bool Write(const TCHAR* FileName, const TCHAR* Code) const
		{
			return FFileHelper::SaveStringToFile(Code, *(Root / FileName));
		}

		FAngelscriptEngineStartupRequest MakeRequest(const TCHAR* PkgPrefix) const
		{
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(Root);
			Req.ScriptPackageName = FString(PkgPrefix) + TEXT("_") + FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
			Req.bEnableModuleCache = false;
			return Req;
		}
	};
}

TEST_CASE("AngelscriptBind.Safety.UFunctionReturnObjectExceptionDoesNotDoubleFree", "[Bindings][Safety]")
{
	using namespace RuntimeSafetyRegression_Private;

	FScopedScriptDir Dir(TEXT("RetObjEx"));
	REQUIRE(Dir.Write(
		TEXT("RetObjEx.as"),
		TEXT(
			"UCLASS()\n"
			"class URetObjExProbe : UObject\n"
			"{\n"
			"    UFUNCTION()\n"
			"    FString ThrowBeforeReturn(bool bShouldThrow)\n"
			"    {\n"
			"        if (bShouldThrow)\n"
			"        {\n"
			"            Throw(\"intentional-return-object-exception\");\n"
			"        }\n"
			"        return \"healthy-string\";\n"
			"    }\n"
			"}\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("/Script/ASSafetyRetObj")));
	ON_SCOPE_EXIT
	{
		Engine.Stop();
		CollectGarbage(RF_NoFlags, true);
	};
	REQUIRE(Engine.IsReady());

	UClass* ProbeClass = Engine.FindScriptClass(TEXT("URetObjExProbe"));
	REQUIRE(ProbeClass != nullptr);

	TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), ProbeClass));
	UFunction* Fn = ProbeClass->FindFunctionByName(TEXT("ThrowBeforeReturn"));
	REQUIRE(Fn != nullptr);

	// 1. Throwing path must leave ReturnValue valid (default-constructed, no double-free on destructor)
	for (int32 Iter = 0; Iter < 5; ++Iter)
	{
		struct FParams
		{
			bool bShouldThrow = true;
			FString ReturnValue = TEXT("pre-populated");
		} Params;
		Instance->ProcessEvent(Fn, &Params);
		CHECK((Params.ReturnValue.IsEmpty() || Params.ReturnValue == TEXT("pre-populated")));
	}

	// 2. Normal path still returns expected string
	{
		struct FParams
		{
			bool bShouldThrow = false;
			FString ReturnValue;
		} Params;
		Instance->ProcessEvent(Fn, &Params);
		CHECK(Params.ReturnValue == TEXT("healthy-string"));
	}
}

TEST_CASE("AngelscriptBind.Safety.BlueprintEventMapSurvivesEngineRestartAndGC", "[Bindings][Safety]")
{
	using namespace RuntimeSafetyRegression_Private;

	const TCHAR* EventSource = TEXT(
		"UCLASS()\n"
		"class UBlueprintEventGcProbe : UObject\n"
		"{\n"
		"    UFUNCTION(BlueprintEvent)\n"
		"    int32 ComputeEventScore(int32 Input) const\n"
		"    {\n"
		"        return Input * 3;\n"
		"    }\n"
		"}\n");

	// Generation 1: create BlueprintEvent class, invoke it, then destroy engine & force GC
	{
		FScopedScriptDir Dir1(TEXT("BpEventGc1"));
		REQUIRE(Dir1.Write(TEXT("BpEventGc.as"), EventSource));
		FAngelscriptEngine Engine1;
		Engine1.Start(Dir1.MakeRequest(TEXT("/Script/ASBpEventGc1")));
		REQUIRE(Engine1.IsReady());

		UClass* Cls1 = Engine1.FindScriptClass(TEXT("UBlueprintEventGcProbe"));
		REQUIRE(Cls1 != nullptr);
		TStrongObjectPtr<UObject> Obj1(NewObject<UObject>(GetTransientPackage(), Cls1));
		UFunction* Fn1 = Cls1->FindFunctionByName(TEXT("ComputeEventScore"));
		REQUIRE(Fn1 != nullptr);
		struct FParams { int32 Input = 7; int32 ReturnValue = 0; } P1;
		Obj1->ProcessEvent(Fn1, &P1);
		CHECK(P1.ReturnValue == 21);

		Obj1.Reset();
		Engine1.Stop();
		CollectGarbage(RF_NoFlags, true);
	}

	// Generation 2: fresh engine after GC must not hit stale UFunction* in GBlueprintEventsByScriptName
	{
		FScopedScriptDir Dir2(TEXT("BpEventGc2"));
		REQUIRE(Dir2.Write(TEXT("BpEventGc.as"), EventSource));
		FAngelscriptEngine Engine2;
		Engine2.Start(Dir2.MakeRequest(TEXT("/Script/ASBpEventGc2")));
		ON_SCOPE_EXIT
		{
			Engine2.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		REQUIRE(Engine2.IsReady());

		UClass* Cls2 = Engine2.FindScriptClass(TEXT("UBlueprintEventGcProbe"));
		REQUIRE(Cls2 != nullptr);
		TStrongObjectPtr<UObject> Obj2(NewObject<UObject>(GetTransientPackage(), Cls2));
		UFunction* Fn2 = Cls2->FindFunctionByName(TEXT("ComputeEventScore"));
		REQUIRE(Fn2 != nullptr);
		struct FParams { int32 Input = 9; int32 ReturnValue = 0; } P2;
		Obj2->ProcessEvent(Fn2, &P2);
		CHECK(P2.ReturnValue == 27);
	}
}

TEST_CASE("AngelscriptBind.Safety.ModuleCacheStoreConcurrentOverlayCommitIsSerialized", "[Bindings][Safety][Concurrency]")
{
	using namespace UE::Angelscript::ModuleCache;

	const FString TempDir = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectSavedDir() / TEXT("AgentTemp/safety-tests") / (TEXT("CacheLock_") + FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8)));
	IFileManager::Get().MakeDirectory(*TempDir, true);
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*TempDir, false, true); };

	FModuleCacheStoreConfig Config;
	Config.WritableOverlayRoot = TempDir;
	Config.bAllowWrites = true;
	Config.Compat = FModuleCacheStore::ComputeCompatFingerprint(FCompatFingerprintInput{});

	FModuleCacheStore Store(Config);

	// Launch concurrent overlay commits against the same ModuleCache.aspack
	TAtomic<int32> SuccessCount{ 0 };
	ParallelFor(8, [&](int32 WorkerIdx)
	{
		FModuleCacheArtifact Artifact;
		Artifact.Header.Compat = Config.Compat;
		Artifact.Header.ModuleName = FString::Printf(TEXT("ConcurrentMod_%d"), WorkerIdx);
		Artifact.ByteCodeImageBytes = { 1, 2, 3, static_cast<uint8>(WorkerIdx) };
		Artifact.ModuleDescBytes = { 4, 5, 6, static_cast<uint8>(WorkerIdx) };
		if (Store.CommitOverlayBatch(MakeArrayView(&Artifact, 1), {}))
		{
			++SuccessCount;
		}
	});

	CHECK(SuccessCount.Load() == 8);

	// Reloading the merged index must succeed with all 8 entries intact
	const FModuleCacheIndex LoadedIndex = Store.LoadMergedIndex();
	CHECK(LoadedIndex.Modules.Num() == 8);
}

TEST_CASE("AngelscriptBind.Safety.BytecodePeepholeSetV4AndScriptStructOps", "[Bindings][Safety]")
{
	using namespace RuntimeSafetyRegression_Private;

	FScopedScriptDir Dir(TEXT("PeepholeStruct"));
	REQUIRE(Dir.Write(
		TEXT("PeepholeStruct.as"),
		TEXT(
			"USTRUCT()\n"
			"struct FSafetyPair\n"
			"{\n"
			"    UPROPERTY()\n"
			"    int32 A = 10;\n"
			"    UPROPERTY()\n"
			"    FString Label = \"init\";\n"
			"}\n"
			"UCLASS()\n"
			"class USafetyPeepholeProbe : UObject\n"
			"{\n"
			"    UFUNCTION()\n"
			"    int32 CheckBranchAndStruct(int32 Flag)\n"
			"    {\n"
			"        int32 Acc = 0;\n"
			"        for (int32 i = 0; i < 4; ++i)\n"
			"        {\n"
			"            bool Cond = (Flag != 0) && (i >= 2);\n"
			"            if (Cond)\n"
			"            {\n"
			"                Acc += 10;\n"
			"            }\n"
			"            else\n"
			"            {\n"
			"                Acc += 1;\n"
			"            }\n"
			"        }\n"
			"        FSafetyPair P;\n"
			"        P.A = Acc;\n"
			"        FSafetyPair Copy = P;\n"
			"        return Copy.A;\n"
			"    }\n"
			"}\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("/Script/ASSafetyPeephole")));
	ON_SCOPE_EXIT
	{
		Engine.Stop();
		CollectGarbage(RF_NoFlags, true);
	};
	REQUIRE(Engine.IsReady());

	UClass* ProbeClass = Engine.FindScriptClass(TEXT("USafetyPeepholeProbe"));
	REQUIRE(ProbeClass != nullptr);
	TStrongObjectPtr<UObject> Obj(NewObject<UObject>(GetTransientPackage(), ProbeClass));
	UFunction* Fn = ProbeClass->FindFunctionByName(TEXT("CheckBranchAndStruct"));
	REQUIRE(Fn != nullptr);

	struct FParams { int32 Flag = 0; int32 ReturnValue = 0; };
	FParams P0{ 0, 0 };
	Obj->ProcessEvent(Fn, &P0);
	CHECK(P0.ReturnValue == 4);

	FParams P1{ 1, 0 };
	Obj->ProcessEvent(Fn, &P1);
	CHECK(P1.ReturnValue == 22);
}
