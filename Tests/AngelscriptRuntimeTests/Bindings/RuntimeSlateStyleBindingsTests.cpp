#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeSlateStyleBindingsTests_Private
{
	struct FSlateBindFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/slate-bind-tests") / Id);
		FAngelscriptEngine Engine;

		FSlateBindFixture()
		{
			IFileManager::Get().MakeDirectory(*SourceRoot, true);
		}

		~FSlateBindFixture()
		{
			Engine.Stop();
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		}

		bool Compile(const TCHAR* Code)
		{
			const FString FilePath = SourceRoot / TEXT("SlateTests.as");
			if (!FFileHelper::SaveStringToFile(Code, *FilePath))
			{
				return false;
			}
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(SourceRoot);
			Req.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptSlateBind_%s"), *Id);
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

namespace AngelscriptBindTests_Bindings_RuntimeSlateStyleBindingsTests
{
	using namespace RuntimeSlateStyleBindingsTests_Private;

	TEST_CASE("AngelscriptBind.Slate.AnchorsMarginAndSlateColor", "[Bindings][Slate]")
	{
		FSlateBindFixture Fx;
		const bool bCompiled = Fx.Compile(TEXT(
			"class USlateStyleTester : UObject {\n"
			"    UFUNCTION() int Run() {\n"
			"        FAnchors Anchors(0.1f, 0.2f, 0.9f, 0.8f);\n"
			"        FMargin Margin(10.0f, 20.0f, 30.0f, 40.0f);\n"
			"        float32 Horiz = Margin.GetTotalSpaceAlongHorizontal();\n"
			"        float32 Vert = Margin.GetTotalSpaceAlongVertical();\n"
			"        if (Horiz < 39.9f || Horiz > 40.1f) return -2;\n"
			"        if (Vert < 59.9f || Vert > 60.1f) return -3;\n"
			"\n"
			"        FSlateColor Color(EStyleColor::AccentBlue);\n"
			"        return int(Horiz + Vert);\n"
			"    }\n"
			"}\n"));
		ASSERT_THAT(IsTrue(bCompiled, *Fx.Engine.GetDiagnostic()));
		ASSERT_THAT(AreEqual(100, Fx.CallInt(TEXT("USlateStyleTester"), TEXT("Run"))));
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
