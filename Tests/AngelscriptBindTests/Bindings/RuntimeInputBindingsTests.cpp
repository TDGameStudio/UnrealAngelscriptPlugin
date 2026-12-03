#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeInputBindingsTests_Private
{
	struct FInputBindFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/input-bind-tests") / Id);
		FAngelscriptEngine Engine;

		FInputBindFixture()
		{
			IFileManager::Get().MakeDirectory(*SourceRoot, true);
		}

		~FInputBindFixture()
		{
			Engine.Stop();
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		}

		bool Compile(const TCHAR* Code)
		{
			const FString FilePath = SourceRoot / TEXT("InputTests.as");
			if (!FFileHelper::SaveStringToFile(Code, *FilePath))
			{
				return false;
			}
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(SourceRoot);
			Req.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptInputBind_%s"), *Id);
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

namespace AngelscriptBindTests_Bindings_RuntimeInputBindingsTests
{
	using namespace RuntimeInputBindingsTests_Private;

	TEST_CASE("AngelscriptBind.Input.InputActionValueAxesArithmeticAndConversions", "[Bindings][Input]")
	{
		FInputBindFixture Fx;
		const bool bCompiled = Fx.Compile(TEXT(
			"class UInputActionValueTester : UObject {\n"
			"    UFUNCTION() int Run() {\n"
			"        FInputActionValue Zero(0.0f);\n"
			"        if (Zero.IsNonZero() || Zero.Get()) return -1;\n"
			"\n"
			"        FInputActionValue Axis1(2.5f);\n"
			"        if (!Axis1.IsNonZero() || !Axis1.Get()) return -2;\n"
			"        if (Axis1.GetAxis1D() < 2.49f || Axis1.GetAxis1D() > 2.51f) return -3;\n"
			"\n"
			"        FInputActionValue Axis2(FVector2D(3.0, 4.0));\n"
			"        FVector2D V2 = Axis2.GetAxis2D();\n"
			"        if (V2.X < 2.99 || V2.Y < 3.99) return -4;\n"
			"\n"
			"        Axis2 *= 2.0f;\n"
			"        FVector2D Scaled = Axis2.GetAxis2D();\n"
			"        if (Scaled.X < 5.99 || Scaled.Y < 7.99) return -5;\n"
			"\n"
			"        FInputActionValue Axis3(FVector(1.0, 2.0, 3.0));\n"
			"        FInputActionValue Delta3(FVector(4.0, 5.0, 6.0));\n"
			"        Axis3 += Delta3;\n"
			"        FVector Sum3 = Axis3.GetAxis3D();\n"
			"        if (Sum3.X < 4.99 || Sum3.Y < 6.99 || Sum3.Z < 8.99) return -6;\n"
			"\n"
			"        Axis3.ConvertToType(EInputActionValueType::Axis1D);\n"
			"        if (Axis3.GetAxis1D() < 4.99f || Axis3.GetAxis1D() > 5.01f) return -7;\n"
			"\n"
			"        return int(Sum3.X + Sum3.Y + Sum3.Z);\n"
			"    }\n"
			"}\n"));
		ASSERT_THAT(IsTrue(bCompiled, *Fx.Engine.GetDiagnostic()));
		// 5 + 7 + 9 = 21
		ASSERT_THAT(AreEqual(21, Fx.CallInt(TEXT("UInputActionValueTester"), TEXT("Run"))));
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
