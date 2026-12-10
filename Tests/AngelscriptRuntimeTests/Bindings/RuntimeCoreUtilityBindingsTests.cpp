#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeCoreUtilityBindingsTests_Private
{
	struct FCoreUtilBindFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/coreutil-bind-tests") / Id);
		FAngelscriptEngine Engine;

		FCoreUtilBindFixture()
		{
			IFileManager::Get().MakeDirectory(*SourceRoot, true);
		}

		~FCoreUtilBindFixture()
		{
			Engine.Stop();
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		}

		bool Compile(const TCHAR* Code)
		{
			const FString FilePath = SourceRoot / TEXT("CoreUtilTests.as");
			if (!FFileHelper::SaveStringToFile(Code, *FilePath))
			{
				return false;
			}
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(SourceRoot);
			Req.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptCoreUtilBind_%s"), *Id);
			Req.bEnableModuleCache = false;
			Engine.Start(Req);
			return Engine.IsReady();
		}

		int32 CallInt(const TCHAR* ClassName, const TCHAR* FuncName)
		{
			UClass* Class = Engine.FindScriptClass(ClassName);
			if (!Class)
			{
				return -999999;
			}
			TStrongObjectPtr<UObject> Obj(NewObject<UObject>(GetTransientPackage(), Class));
			UFunction* Fn = Class->FindFunctionByName(FuncName);
			if (!Fn)
			{
				return -999998;
			}
			struct FParams
			{
				int32 ReturnValue = -999997;
			} Params;
			Obj->ProcessEvent(Fn, &Params);
			return Params.ReturnValue;
		}
	};
}

namespace AngelscriptBindTests_Bindings_RuntimeCoreUtilityBindingsTests
{
	using namespace RuntimeCoreUtilityBindingsTests_Private;

	TEST_CASE("AngelscriptBind.CoreUtil.FGuidGenerationParseAndComparison", "[Bindings][CoreUtil]")
	{
		FCoreUtilBindFixture Fx;
		const bool bCompiled = Fx.Compile(TEXT(
			"class UGuidTester : UObject {\n"
			"    UFUNCTION() int Run() {\n"
			"        FGuid Empty;\n"
			"        if (Empty.IsValid()) return -1;\n"
			"\n"
			"        FGuid Built(0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00);\n"
			"        if (!Built.IsValid()) return -2;\n"
			"        if (Built[0] != 0x11223344 || Built[3] != 0xDDEEFF00) return -3;\n"
			"\n"
			"        FString Str = Built.ToString(EGuidFormats::DigitsWithHyphens);\n"
			"        FGuid Parsed;\n"
			"        if (!FGuid::ParseExact(Str, EGuidFormats::DigitsWithHyphens, Parsed)) return -4;\n"
			"        if (!(Parsed == Built)) return -5;\n"
			"        if (Parsed.GetTypeHash() != Built.GetTypeHash()) return -6;\n"
			"\n"
			"        FGuid Fresh = FGuid::NewGuid();\n"
			"        if (!Fresh.IsValid() || Fresh == Built) return -7;\n"
			"\n"
			"        Built.Invalidate();\n"
			"        if (Built.IsValid()) return -8;\n"
			"\n"
			"        return 1;\n"
			"    }\n"
			"}\n"));
		ASSERT_THAT(IsTrue(bCompiled, *Fx.Engine.GetDiagnostic()));
		ASSERT_THAT(AreEqual(1, Fx.CallInt(TEXT("UGuidTester"), TEXT("Run"))));
	}

	TEST_CASE("AngelscriptBind.CoreUtil.FRandomStreamDeterminismAndRange", "[Bindings][CoreUtil]")
	{
		FCoreUtilBindFixture Fx;
		const bool bCompiled = Fx.Compile(TEXT(
			"class URandomStreamTester : UObject {\n"
			"    UFUNCTION() int Run() {\n"
			"        FRandomStream A(1337);\n"
			"        FRandomStream B(1337);\n"
			"        if (A.GetInitialSeed() != 1337) return -1;\n"
			"\n"
			"        int32 ValA = A.RandRange(10, 50);\n"
			"        int32 ValB = B.RandRange(10, 50);\n"
			"        if (ValA != ValB) return -2;\n"
			"        if (ValA < 10 || ValA > 50) return -3;\n"
			"\n"
			"        float32 FracA = A.GetFraction();\n"
			"        if (FracA < 0.0f || FracA >= 1.0f) return -4;\n"
			"\n"
			"        A.Reset();\n"
			"        if (A.RandRange(10, 50) != ValA) return -5;\n"
			"\n"
			"        return 1;\n"
			"    }\n"
			"}\n"));
		ASSERT_THAT(IsTrue(bCompiled, *Fx.Engine.GetDiagnostic()));
		ASSERT_THAT(AreEqual(1, Fx.CallInt(TEXT("URandomStreamTester"), TEXT("Run"))));
	}

	TEST_CASE("AngelscriptBind.CoreUtil.FColorAndFLinearColorConversions", "[Bindings][CoreUtil]")
	{
		FCoreUtilBindFixture Fx;
		const bool bCompiled = Fx.Compile(TEXT(
			"class UColorTester : UObject {\n"
			"    UFUNCTION() int Run() {\n"
			"        FColor Red(255, 0, 0, 255);\n"
			"        FColor RedCopy(255, 0, 0, 255);\n"
			"        if (!(Red == RedCopy)) return -1;\n"
			"        if (Red.R != 255 || Red.G != 0 || Red.A != 255) return -2;\n"
			"\n"
			"        FLinearColor Lin(0.5f, 0.25f, 0.75f, 1.0f);\n"
			"        FLinearColor Doubled = Lin * 2.0f;\n"
			"        if (Doubled.R < 0.99f || Doubled.R > 1.01f) return -3;\n"
			"        if (Doubled.G < 0.49f || Doubled.G > 0.51f) return -4;\n"
			"\n"
			"        return 1;\n"
			"    }\n"
			"}\n"));
		ASSERT_THAT(IsTrue(bCompiled, *Fx.Engine.GetDiagnostic()));
		ASSERT_THAT(AreEqual(1, Fx.CallInt(TEXT("UColorTester"), TEXT("Run"))));
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
