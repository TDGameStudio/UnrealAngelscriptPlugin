#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

namespace AngelscriptIncrementalHotReloadTest_Private
{
	struct FScopedTempScriptDir
	{
		FString Root;

		explicit FScopedTempScriptDir(const TCHAR* Prefix)
		{
			Root = FPaths::ConvertRelativePathToFull(
				FPaths::ProjectSavedDir() / TEXT("AgentTemp/unified-dep-graph/tests")
				/ FString::Printf(TEXT("%s_%s"), Prefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits)));
			IFileManager::Get().MakeDirectory(*Root, true);
		}

		~FScopedTempScriptDir()
		{
			if (!Root.IsEmpty())
			{
				IFileManager::Get().DeleteDirectory(*Root, false, true);
			}
		}

		bool WriteFile(const TCHAR* RelativePath, const TCHAR* Content) const
		{
			const FString FullPath = Root / RelativePath;
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullPath), true);
			return FFileHelper::SaveStringToFile(FString(Content), *FullPath);
		}

		bool DeleteFile(const TCHAR* RelativePath) const
		{
			const FString FullPath = Root / RelativePath;
			return IFileManager::Get().Delete(*FullPath, false, true, true);
		}

		FAngelscriptEngineStartupRequest MakeRequest(const TCHAR* PackagePrefix) const
		{
			FAngelscriptEngineStartupRequest Request;
			Request.bHostModulesReady = true;
			Request.bEngineInitialized = true;
			Request.bEnableModuleCache = false; // Explicitly verify in-memory index works WITHOUT disk cache!
			Request.SourceRoots.Add(Root);
			Request.ScriptPackageName = FString::Printf(
				TEXT("/Script/%s_%s"), PackagePrefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits));
			return Request;
		}
	};

	int32 InvokeIntFunction(UClass* Class, const TCHAR* FunctionName)
	{
		if (!Class)
		{
			return MIN_int32;
		}
		UObject* Obj = NewObject<UObject>(GetTransientPackage(), Class);
		UFunction* Func = Class->FindFunctionByName(FName(FunctionName));
		if (!Obj || !Func)
		{
			return MIN_int32;
		}
		struct FIntReturnParams
		{
			int32 ReturnValue = 0;
		};
		FIntReturnParams Params;
		Obj->ProcessEvent(Func, &Params);
		return Params.ReturnValue;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptIncrementalHotReloadBodyAndUnusedCutoffTest,
	"Angelscript.UnitTest.Runtime.HotReload.IncrementalDependency.BodyOnlyAndUnusedSymbolEarlyCutoff",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptIncrementalHotReloadBodyAndUnusedCutoffTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptIncrementalHotReloadTest_Private;

	FScopedTempScriptDir Dir(TEXT("BodyUnused"));
	TestTrue(TEXT("Write Prov.as"), Dir.WriteFile(TEXT("Prov.as"), TEXT(
		"int UsedFunc(int X) { return X + 10; }\n"
		"int UnusedFunc(int X) { return X * 2; }\n")));
	TestTrue(TEXT("Write ConsA.as"), Dir.WriteFile(TEXT("ConsA.as"), TEXT(
		"UCLASS()\n"
		"class UIncConsA : UObject\n"
		"{\n"
		"\tUFUNCTION()\n"
		"\tint Eval() const { return UsedFunc(5); }\n"
		"}\n")));
	TestTrue(TEXT("Write ConsB.as"), Dir.WriteFile(TEXT("ConsB.as"), TEXT(
		"UCLASS()\n"
		"class UIncConsB : UObject\n"
		"{\n"
		"\tUFUNCTION()\n"
		"\tint Eval() const { return UsedFunc(7); }\n"
		"}\n")));
	TestTrue(TEXT("Write Unrelated1.as"), Dir.WriteFile(TEXT("Unrelated1.as"), TEXT("int UnrelOne() { return 1; }\n")));
	TestTrue(TEXT("Write Unrelated2.as"), Dir.WriteFile(TEXT("Unrelated2.as"), TEXT("int UnrelTwo() { return 2; }\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("ASIncBody")));
	ON_SCOPE_EXIT { Engine.Stop(); };

	if (!TestTrue(FString::Printf(TEXT("Initial compile succeeded: %s"), *Engine.GetDiagnostic()), Engine.IsReady()))
	{
		return false;
	}
	TestEqual(TEXT("In-memory ModuleDependencyIndex populated for all 5 modules with disk cache disabled"),
		Engine.GetModuleDependencyIndex().Num(), 5);
	TestEqual(TEXT("Initial UIncConsA::Eval() == 15"), InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncConsA")), TEXT("Eval")), 15);
	TestEqual(TEXT("Initial UIncConsB::Eval() == 17"), InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncConsB")), TEXT("Eval")), 17);

	// 1. Body-only edit in Prov.as -> MUST recompile ONLY Prov (1 module, 0 consumers)!
	TestTrue(TEXT("Edit Prov.as body"), Dir.WriteFile(TEXT("Prov.as"), TEXT(
		"int UsedFunc(int X) { return X + 100; }\n"
		"int UnusedFunc(int X) { return X * 2; }\n")));
	TestEqual(TEXT("Body-only HotReload applied"),
		Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible), EAngelscriptSourceReloadResult::Applied);
	TestEqual(TEXT("Body-only edit recompiled exactly 1 module"), Engine.GetLastHotReloadCompiledModuleCount(), 1);
	TestTrue(TEXT("Body-only edit recompiled Prov"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("Prov")));
	TestEqual(TEXT("Post body-only UIncConsA::Eval() == 105"), InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncConsA")), TEXT("Eval")), 105);
	TestEqual(TEXT("Post body-only UIncConsB::Eval() == 107"), InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncConsB")), TEXT("Eval")), 107);

	// 2. Unused exported symbol signature change in Prov.as -> early cutoff MUST recompile ONLY Prov (1 module, 0 consumers)!
	TestTrue(TEXT("Edit Prov.as UnusedFunc signature"), Dir.WriteFile(TEXT("Prov.as"), TEXT(
		"int UsedFunc(int X) { return X + 200; }\n"
		"float UnusedFunc(float X, int Y) { return X + float(Y); }\n")));
	TestEqual(TEXT("Unused-symbol signature HotReload applied"),
		Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible), EAngelscriptSourceReloadResult::Applied);
	TestEqual(TEXT("Unused-symbol signature change recompiled exactly 1 module"), Engine.GetLastHotReloadCompiledModuleCount(), 1);
	TestTrue(TEXT("Unused-symbol signature change recompiled Prov"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("Prov")));
	TestEqual(TEXT("Post unused-sig UIncConsA::Eval() == 205"), InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncConsA")), TEXT("Eval")), 205);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptIncrementalHotReloadSignatureAndLayoutTest,
	"Angelscript.UnitTest.Runtime.HotReload.IncrementalDependency.UsedSymbolSignatureAndTransitiveLayout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptIncrementalHotReloadSignatureAndLayoutTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptIncrementalHotReloadTest_Private;

	FScopedTempScriptDir Dir(TEXT("SigLayout"));
	TestTrue(TEXT("Write ProvApi.as"), Dir.WriteFile(TEXT("ProvApi.as"), TEXT(
		"int ProvFn(int X) { return X + 1; }\n")));
	TestTrue(TEXT("Write DirectCons.as"), Dir.WriteFile(TEXT("DirectCons.as"), TEXT(
		"int MidWrapper() { return ProvFn(10); }\n")));
	TestTrue(TEXT("Write IndirectCons.as"), Dir.WriteFile(TEXT("IndirectCons.as"), TEXT(
		"UCLASS()\n"
		"class UIncIndirect : UObject\n"
		"{\n"
		"\tUFUNCTION()\n"
		"\tint Eval() const { return MidWrapper() + 5; }\n"
		"}\n")));
	TestTrue(TEXT("Write BaseStruct.as"), Dir.WriteFile(TEXT("BaseStruct.as"), TEXT(
		"USTRUCT()\n"
		"struct FIncLayoutBase\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tint A = 3;\n"
		"}\n")));
	TestTrue(TEXT("Write MidStruct.as"), Dir.WriteFile(TEXT("MidStruct.as"), TEXT(
		"USTRUCT()\n"
		"struct FIncLayoutMid\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tFIncLayoutBase Inner;\n\n"
		"\tUPROPERTY()\n"
		"\tint B = 4;\n"
		"}\n")));
	TestTrue(TEXT("Write TopLayout.as"), Dir.WriteFile(TEXT("TopLayout.as"), TEXT(
		"UCLASS()\n"
		"class UIncLayoutTop : UObject\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tFIncLayoutMid Mid;\n\n"
		"\tUFUNCTION()\n"
		"\tint Sum() const { return Mid.Inner.A + Mid.B; }\n"
		"}\n")));
	TestTrue(TEXT("Write Unrelated.as"), Dir.WriteFile(TEXT("Unrelated.as"), TEXT("int UnrelVal() { return 99; }\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("ASIncSigLayout")));
	ON_SCOPE_EXIT { Engine.Stop(); };

	if (!TestTrue(FString::Printf(TEXT("Initial compile succeeded: %s"), *Engine.GetDiagnostic()), Engine.IsReady()))
	{
		return false;
	}
	TestEqual(TEXT("Initial UIncIndirect::Eval() == 16"), InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncIndirect")), TEXT("Eval")), 16);
	TestEqual(TEXT("Initial UIncLayoutTop::Sum() == 7"), InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncLayoutTop")), TEXT("Sum")), 7);

	// 1. Used-symbol signature change in ProvApi.as (int -> float param with implicit int->float promotion):
	//    DirectCons MUST recompile, IndirectCons & Unrelated MUST be skipped by early cutoff!
	TestTrue(TEXT("Change ProvFn signature compatibly"), Dir.WriteFile(TEXT("ProvApi.as"), TEXT(
		"int ProvFn(float X) { return int(X) + 20; }\n")));
	const EAngelscriptSourceReloadResult SigRes = Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
	TestEqual(FString::Printf(TEXT("Used-symbol signature HotReload applied (diag=%s)"), *Engine.GetDiagnostic()),
		SigRes, EAngelscriptSourceReloadResult::Applied);
	TestEqual(TEXT("Used-symbol signature change recompiled exactly 2 modules (ProvApi + DirectCons)"),
		Engine.GetLastHotReloadCompiledModuleCount(), 2);
	TestTrue(TEXT("ProvApi recompiled"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("ProvApi")));
	TestTrue(TEXT("DirectCons recompiled"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("DirectCons")));
	TestFalse(TEXT("IndirectCons skipped by early cutoff"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("IndirectCons")));
	TestEqual(TEXT("Post signature change UIncIndirect::Eval() == 35"),
		InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncIndirect")), TEXT("Eval")), 35);

	// 2. Breaking signature change in ProvApi.as -> DirectCons fails, atomic rollback preserves live VM!
	AddExpectedError(TEXT("Hot reload failed due to script compile errors."), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("Break ProvFn signature"), Dir.WriteFile(TEXT("ProvApi.as"), TEXT(
		"int ProvFn(FString Bad) { return Bad.Len(); }\n")));
	TestEqual(TEXT("Breaking signature HotReload rejected cleanly"),
		Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible), EAngelscriptSourceReloadResult::Failed);
	TestEqual(TEXT("After rollback UIncIndirect::Eval() still returns 35"),
		InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncIndirect")), TEXT("Eval")), 35);

	// Restore ProvApi.as
	TestTrue(TEXT("Restore ProvApi.as"), Dir.WriteFile(TEXT("ProvApi.as"), TEXT(
		"int ProvFn(float X) { return int(X) + 20; }\n")));

	// 3. Struct layout change in BaseStruct.as -> transitive LayoutReverseDeps MUST recompile BaseStruct, MidStruct, TopLayout (and skip Unrelated)!
	TestTrue(TEXT("Add field to FIncLayoutBase"), Dir.WriteFile(TEXT("BaseStruct.as"), TEXT(
		"USTRUCT()\n"
		"struct FIncLayoutBase\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tint A = 13;\n\n"
		"\tUPROPERTY()\n"
		"\tint Extra = 7;\n"
		"}\n")));
	const EAngelscriptSourceReloadResult LayoutRes = Engine.ReloadSources(EAngelscriptSourceReloadMode::Structural);
	TestEqual(FString::Printf(TEXT("Structural layout HotReload applied (diag=%s)"), *Engine.GetDiagnostic()),
		LayoutRes, EAngelscriptSourceReloadResult::Applied);
	TestTrue(TEXT("BaseStruct recompiled"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("BaseStruct")));
	TestTrue(TEXT("MidStruct recompiled transitively"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("MidStruct")));
	TestTrue(TEXT("TopLayout recompiled transitively"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("TopLayout")));
	TestFalse(TEXT("Unrelated skipped during layout reload"), Engine.GetLastHotReloadCompiledModuleNames().Contains(TEXT("Unrelated")));
	TestEqual(TEXT("Post layout reload UIncLayoutTop::Sum() == 17"),
		InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncLayoutTop")), TEXT("Sum")), 17);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptIncrementalHotReloadShadowingAndDeleteTest,
	"Angelscript.UnitTest.Runtime.HotReload.IncrementalDependency.NameShadowingAndDeletedProvider",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptIncrementalHotReloadShadowingAndDeleteTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptIncrementalHotReloadTest_Private;

	FScopedTempScriptDir Dir(TEXT("ShadowDelete"));
	TestTrue(TEXT("Write OrigProv.as"), Dir.WriteFile(TEXT("OrigProv.as"), TEXT(
		"int ShadowTarget() { return 10; }\n")));
	TestTrue(TEXT("Write ShadowCons.as"), Dir.WriteFile(TEXT("ShadowCons.as"), TEXT(
		"UCLASS()\n"
		"class UIncShadowCons : UObject\n"
		"{\n"
		"\tUFUNCTION()\n"
		"\tint Eval() const { return ShadowTarget(); }\n"
		"}\n")));
	TestTrue(TEXT("Write OtherMod.as"), Dir.WriteFile(TEXT("OtherMod.as"), TEXT(
		"int OtherHelper() { return 1; }\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("ASIncShadowDel")));
	ON_SCOPE_EXIT { Engine.Stop(); };

	if (!TestTrue(FString::Printf(TEXT("Initial compile succeeded: %s"), *Engine.GetDiagnostic()), Engine.IsReady()))
	{
		return false;
	}
	TestEqual(TEXT("Initial UIncShadowCons::Eval() == 10"),
		InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncShadowCons")), TEXT("Eval")), 10);

	// 1. Add conflicting top-level symbol ShadowTarget() in OtherMod.as -> HasNameShadowingRisk MUST pull in ShadowCons and reject ambiguity!
	AddExpectedError(TEXT("Hot reload failed due to script compile errors."), EAutomationExpectedErrorFlags::Contains, 2);
	TestTrue(TEXT("Add shadowing ShadowTarget in OtherMod.as"), Dir.WriteFile(TEXT("OtherMod.as"), TEXT(
		"int OtherHelper() { return 1; }\n"
		"int ShadowTarget() { return 99; }\n")));
	TestEqual(TEXT("Name-shadowing conflict detected and rejected cleanly"),
		Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible), EAngelscriptSourceReloadResult::Failed);
	TestEqual(TEXT("After shadowing rollback UIncShadowCons::Eval() still returns 10"),
		InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncShadowCons")), TEXT("Eval")), 10);

	// Restore OtherMod.as
	TestTrue(TEXT("Restore OtherMod.as"), Dir.WriteFile(TEXT("OtherMod.as"), TEXT("int OtherHelper() { return 1; }\n")));

	// 2. Delete OrigProv.as while ShadowCons references it -> MUST fail cleanly with diagnostic, then recover when restored!
	TestTrue(TEXT("Delete OrigProv.as"), Dir.DeleteFile(TEXT("OrigProv.as")));
	TestEqual(TEXT("Deleting referenced provider fails cleanly"),
		Engine.ReloadSources(EAngelscriptSourceReloadMode::Structural), EAngelscriptSourceReloadResult::Failed);
	TestFalse(TEXT("Diagnostic emitted on deleted referenced provider"), Engine.GetDiagnostic().IsEmpty());

	// Restore OrigProv.as with updated value -> recovers cleanly!
	TestTrue(TEXT("Restore OrigProv.as with return 42"), Dir.WriteFile(TEXT("OrigProv.as"), TEXT(
		"int ShadowTarget() { return 42; }\n")));
	const EAngelscriptSourceReloadResult RestoreRes = Engine.ReloadSources(EAngelscriptSourceReloadMode::Structural);
	TestEqual(FString::Printf(TEXT("Restoring provider recovers cleanly (diag=%s)"), *Engine.GetDiagnostic()),
		RestoreRes, EAngelscriptSourceReloadResult::Applied);
	TestEqual(TEXT("Recovered UIncShadowCons::Eval() == 42"),
		InvokeIntFunction(Engine.FindScriptClass(TEXT("UIncShadowCons")), TEXT("Eval")), 42);

	return !HasAnyErrors();
}
#endif
