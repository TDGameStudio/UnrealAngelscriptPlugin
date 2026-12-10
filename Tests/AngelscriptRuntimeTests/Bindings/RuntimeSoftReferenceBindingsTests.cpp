#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeSoftReferenceBindingsTests_Private
{
	struct FSoftRefBindFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/softref-bind-tests") / Id);
		FAngelscriptEngine Engine;

		FSoftRefBindFixture()
		{
			IFileManager::Get().MakeDirectory(*SourceRoot, true);
		}

		~FSoftRefBindFixture()
		{
			Engine.Stop();
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		}

		bool Compile(const TCHAR* Code)
		{
			const FString FilePath = SourceRoot / TEXT("SoftRefTests.as");
			if (!FFileHelper::SaveStringToFile(Code, *FilePath))
			{
				return false;
			}
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(SourceRoot);
			Req.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptSoftRefBind_%s"), *Id);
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

namespace AngelscriptBindTests_Bindings_RuntimeSoftReferenceBindingsTests
{
	using namespace RuntimeSoftReferenceBindingsTests_Private;

	TEST_CASE("AngelscriptBind.SoftRef.SoftObjectPathAndSoftClassPath", "[Bindings][SoftRef]")
	{
		FSoftRefBindFixture Fx;
		const bool bCompiled = Fx.Compile(TEXT(
			"class USoftPathTester : UObject {\n"
			"    UFUNCTION() int Run() {\n"
			"        FSoftObjectPath Empty;\n"
			"        if (!Empty.IsNull() || Empty.IsValid()) return -1;\n"
			"\n"
			"        FSoftObjectPath AssetPath(\"/Game/Maps/MainMap.MainMap\");\n"
			"        if (!AssetPath.IsValid() || AssetPath.IsNull()) return -2;\n"
			"        if (!AssetPath.IsAsset() || AssetPath.IsSubobject()) return -3;\n"
			"        if (AssetPath.GetLongPackageName() != \"/Game/Maps/MainMap\") return -4;\n"
			"        if (AssetPath.GetAssetName() != \"MainMap\") return -5;\n"
			"        if (AssetPath.ToString() != \"/Game/Maps/MainMap.MainMap\") return -6;\n"
			"\n"
			"        FSoftObjectPath SamePath(\"/Game/Maps/MainMap.MainMap\");\n"
			"        if (!(AssetPath == SamePath)) return -7;\n"
			"\n"
			"        FSoftObjectPath SubPath(\"/Game/Maps/MainMap.MainMap:PersistentLevel.MyActor\");\n"
			"        if (!SubPath.IsSubobject()) return -8;\n"
			"\n"
			"        FSoftClassPath ClassPath(\"/Script/CoreUObject.Object\");\n"
			"        if (!ClassPath.IsValid() || ClassPath.GetAssetName() != \"Object\") return -9;\n"
			"        if (ClassPath.ResolveClass() == nullptr) return -10;\n"
			"\n"
			"        return 1;\n"
			"    }\n"
			"}\n"));
		ASSERT_THAT(IsTrue(bCompiled, *Fx.Engine.GetDiagnostic()));
		ASSERT_THAT(AreEqual(1, Fx.CallInt(TEXT("USoftPathTester"), TEXT("Run"))));
	}

	TEST_CASE("AngelscriptBind.SoftRef.TSoftObjectPtrPathAssignmentAndReset", "[Bindings][SoftRef]")
	{
		FSoftRefBindFixture Fx;
		const bool bCompiled = Fx.Compile(TEXT(
			"class USoftPtrTester : UObject {\n"
			"    UFUNCTION() int Run() {\n"
			"        TSoftObjectPtr<UObject> Ptr;\n"
			"        if (!Ptr.IsNull() || Ptr.IsValid()) return -1;\n"
			"\n"
			"        FSoftObjectPath Target(\"/Game/Assets/HeroData.HeroData\");\n"
			"        Ptr = Target;\n"
			"        if (Ptr.IsNull() || !Ptr.IsPending()) return -2;\n"
			"        if (Ptr.GetLongPackageName() != \"/Game/Assets/HeroData\") return -3;\n"
			"        if (Ptr.GetAssetName() != \"HeroData\") return -4;\n"
			"        if (!(Ptr.ToSoftObjectPath() == Target)) return -5;\n"
			"\n"
			"        Ptr.Reset();\n"
			"        if (!Ptr.IsNull()) return -6;\n"
			"\n"
			"        return 1;\n"
			"    }\n"
			"}\n"));
		ASSERT_THAT(IsTrue(bCompiled, *Fx.Engine.GetDiagnostic()));
		ASSERT_THAT(AreEqual(1, Fx.CallInt(TEXT("USoftPtrTester"), TEXT("Run"))));
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
