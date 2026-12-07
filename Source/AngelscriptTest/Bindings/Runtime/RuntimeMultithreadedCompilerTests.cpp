#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

namespace AngelscriptMultithreadedCompilerTest_Private
{
	FString CreateMultiWaveFixtureDirectory(bool bInjectError)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/mt-wave-compile") / Id);
		IFileManager::Get().MakeDirectory(*Root, true);

		// Wave 0: 16 independent base classes
		for (int32 i = 0; i < 16; ++i)
		{
			const FString File = Root / FString::Printf(TEXT("Wave0_Base%02d.as"), i);
			const FString Source = FString::Printf(
				TEXT("UCLASS()\nclass UWave0Base%02d : UObject\n{\n\tUFUNCTION()\n\tint Value() const { return %d; }\n}\n"),
				i, i + 10);
			FFileHelper::SaveStringToFile(Source, *File);
		}

		// Wave 1: 8 derived classes depending on Wave 0
		for (int32 i = 0; i < 8; ++i)
		{
			const FString File = Root / FString::Printf(TEXT("Wave1_Mid%02d.as"), i);
			const FString Source = FString::Printf(
				TEXT("UCLASS()\nclass UWave1Mid%02d : UWave0Base%02d\n{\n\tUFUNCTION()\n\tint MidValue() const { return Value() + %d; }\n}\n"),
				i, i * 2, i + 1);
			FFileHelper::SaveStringToFile(Source, *File);
		}

		// Wave 2: 1 top-level aggregator + 1 large single-module file (32 functions)
		{
			const FString File = Root / TEXT("Wave2_Top.as");
			const FString Source = bInjectError
				? TEXT("UCLASS()\nclass UWave2Top : UWave1Mid03\n{\n\tUFUNCTION()\n\tint Total() const { return UnknownSymbol + 1; }\n}\n")
				: TEXT("UCLASS()\nclass UWave2Top : UWave1Mid03\n{\n\tUFUNCTION()\n\tint Total() const { return MidValue() * 2; }\n}\n");
			FFileHelper::SaveStringToFile(Source, *File);
		}
		{
			FString LargeSource = TEXT("UCLASS()\nclass UWaveLargeModule : UObject\n{\n");
			for (int32 i = 0; i < 32; ++i)
			{
				LargeSource += FString::Printf(TEXT("\tUFUNCTION()\n\tint Fn%02d(int X) const { return X + %d; }\n"), i, i);
			}
			LargeSource += TEXT("}\n");
			FFileHelper::SaveStringToFile(LargeSource, *(Root / TEXT("Wave0_LargeModule.as")));
		}

		return Root;
	}

	int32 InvokeIntFunction(UClass* Class, const TCHAR* FunctionName)
	{
		TStrongObjectPtr<UObject> Obj(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Fn = Obj ? Obj->FindFunction(FunctionName) : nullptr;
		if (!Fn)
		{
			return MIN_int32;
		}
		struct FParams { int32 ReturnValue = MIN_int32; } Params;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptMultithreadedWaveCompileParityTest,
	"Angelscript.UnitTest.Compiler.Multithreaded.WaveParityMatchesSingleThreaded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptMultithreadedWaveCompileParityTest::RunTest(const FString& Parameters)
{
	IConsoleVariable* WorkerCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Compiler.WorkerCount"));
	if (!TestNotNull(TEXT("as.Compiler.WorkerCount CVar exists"), WorkerCVar))
	{
		return false;
	}
	const int32 SavedWorkers = WorkerCVar->GetInt();
	ON_SCOPE_EXIT
	{
		WorkerCVar->Set(SavedWorkers, ECVF_SetByCode);
	};

	const FString Root = AngelscriptMultithreadedCompilerTest_Private::CreateMultiWaveFixtureDirectory(false);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*Root, false, true);
	};

	auto RunWithWorkers = [&](int32 Workers, int32& OutModules, int32& OutResult) -> bool
	{
		WorkerCVar->Set(Workers, ECVF_SetByCode);
		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/ASWaveMT_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Engine.Start(Request);
		if (!Engine.IsReady())
		{
			AddError(FString::Printf(TEXT("Workers=%d failed: %s"), Workers, *Engine.GetDiagnostic()));
			return false;
		}
		OutModules = Engine.GetPublishedModuleCount();
		UClass* TopClass = Engine.FindScriptClass(TEXT("UWave2Top"));
		if (!TopClass)
		{
			AddError(TEXT("UWave2Top was not published."));
			return false;
		}
		OutResult = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(TopClass, TEXT("Total"));
		Engine.Stop();
		return true;
	};

	int32 SingleModules = 0, SingleResult = 0;
	int32 MultiModules = 0, MultiResult = 0;
	if (!RunWithWorkers(1, SingleModules, SingleResult) || !RunWithWorkers(4, MultiModules, MultiResult))
	{
		return false;
	}

	TestEqual(TEXT("Published module count matches (1 vs 4 workers)"), MultiModules, SingleModules);
	TestEqual(TEXT("Expected 26 modules published"), MultiModules, 26);
	TestEqual(TEXT("Top class ProcessEvent result matches (1 vs 4 workers)"), MultiResult, SingleResult);
	TestEqual(TEXT("Expected deterministic result ((6+10)+4)*2 = 40"), MultiResult, 40);

	// Failure diagnostic parity between 1 worker and 4 workers
	const FString ErrorRoot = AngelscriptMultithreadedCompilerTest_Private::CreateMultiWaveFixtureDirectory(true);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*ErrorRoot, false, true);
	};

	auto RunFailure = [&](int32 Workers) -> FString
	{
		WorkerCVar->Set(Workers, ECVF_SetByCode);
		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.SourceRoots.Add(ErrorRoot);
		Request.ScriptPackageName = TEXT("/Script/ASWaveMTErr_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Engine.Start(Request);
		TestEqual(TEXT("Error fixture fails startup"), Engine.GetState(), EAngelscriptEngineState::Failed);
		return Engine.GetDiagnostic();
	};

	const FString SingleErr = RunFailure(1);
	const FString MultiErr = RunFailure(4);
	TestFalse(TEXT("Single-threaded failure has diagnostic"), SingleErr.IsEmpty());
	TestEqual(TEXT("Failure diagnostic matches deterministically (1 vs 4 workers)"), MultiErr, SingleErr);

	return !HasAnyErrors();
}

namespace AngelscriptAutomaticImportsTest_Private
{
	struct FScopedScriptDir
	{
		FString Root;

		explicit FScopedScriptDir(const TCHAR* Prefix)
		{
			const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
			Root = FPaths::ConvertRelativePathToFull(
				FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/auto-imports") / FString::Printf(TEXT("%s_%s"), Prefix, *Id));
			IFileManager::Get().MakeDirectory(*Root, true);
		}

		~FScopedScriptDir()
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

		FAngelscriptEngineStartupRequest MakeRequest(const TCHAR* PackagePrefix) const
		{
			FAngelscriptEngineStartupRequest Request;
			Request.bHostModulesReady = true;
			Request.bEngineInitialized = true;
			Request.bEnableModuleCache = false;
			Request.SourceRoots.Add(Root);
			Request.ScriptPackageName = FString::Printf(
				TEXT("/Script/%s_%s"), PackagePrefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits));
			return Request;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAutomaticImportsRejectSyntaxTest,
	"Angelscript.UnitTest.Runtime.AutomaticImports.ImportSyntaxRejected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAutomaticImportsRejectSyntaxTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAutomaticImportsTest_Private;

	// Case 1: Module-level "import Foo.Bar;"
	{
		FScopedScriptDir Dir(TEXT("RejectModuleImport"));
		TestTrue(TEXT("Write Provider.as"), Dir.WriteFile(TEXT("Foo/Bar.as"), TEXT("int BarValue() { return 7; }\n")));
		TestTrue(TEXT("Write Consumer.as"), Dir.WriteFile(TEXT("Consumer.as"), TEXT("import Foo.Bar;\nint Entry() { return BarValue(); }\n")));

		FAngelscriptEngine Engine;
		Engine.Start(Dir.MakeRequest(TEXT("ASRejectModImport")));
		ON_SCOPE_EXIT { Engine.Stop(); };

		TestFalse(TEXT("'import Foo.Bar;' must fail compilation"), Engine.IsReady());
		TestEqual(TEXT("'import Foo.Bar;' leaves engine Failed"), Engine.GetState(), EAngelscriptEngineState::Failed);
		TestEqual(TEXT("'import Foo.Bar;' publishes 0 modules"), Engine.GetPublishedModuleCount(), 0);
		TestTrue(
			FString::Printf(TEXT("'import Foo.Bar;' emits import-syntax-removed diagnostic (got: %s)"), *Engine.GetDiagnostic()),
			Engine.GetDiagnostic().Contains(TEXT("import-syntax-removed")));
	}

	// Case 2: Legacy function "import void Foo() from \"Bar\";"
	{
		FScopedScriptDir Dir(TEXT("RejectFromImport"));
		TestTrue(TEXT("Write Bar.as"), Dir.WriteFile(TEXT("Bar.as"), TEXT("void Foo() {}\n")));
		TestTrue(TEXT("Write Consumer.as"), Dir.WriteFile(TEXT("Consumer.as"), TEXT("import void Foo() from \"Bar\";\nint Entry() { return 1; }\n")));

		FAngelscriptEngine Engine;
		Engine.Start(Dir.MakeRequest(TEXT("ASRejectFromImport")));
		ON_SCOPE_EXIT { Engine.Stop(); };

		TestFalse(TEXT("'import void Foo() from \"Bar\";' must fail compilation"), Engine.IsReady());
		TestEqual(TEXT("'import void Foo() from \"Bar\";' leaves engine Failed"), Engine.GetState(), EAngelscriptEngineState::Failed);
		TestEqual(TEXT("'import void Foo() from \"Bar\";' publishes 0 modules"), Engine.GetPublishedModuleCount(), 0);
		TestTrue(
			FString::Printf(TEXT("'import void Foo() from \"Bar\";' emits import-syntax-removed diagnostic (got: %s)"), *Engine.GetDiagnostic()),
			Engine.GetDiagnostic().Contains(TEXT("import-syntax-removed")));
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAutomaticImportsIdentifierLiberatedTest,
	"Angelscript.UnitTest.Runtime.AutomaticImports.ImportIdentifierLiberated",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAutomaticImportsIdentifierLiberatedTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAutomaticImportsTest_Private;

	FScopedScriptDir Dir(TEXT("ImportIdent"));
	TestTrue(TEXT("Write ImportIdent.as"), Dir.WriteFile(TEXT("ImportIdent.as"), TEXT(
		"USTRUCT()\n"
		"struct FImportFieldStruct\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tint import = 10;\n"
		"}\n\n"
		"UCLASS()\n"
		"class UImportIdentActor : UObject\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tint import = 20;\n\n"
		"\tint AddParam(int import) const\n"
		"\t{\n"
		"\t\tint localCopy = import;\n"
		"\t\treturn localCopy + this.import;\n"
		"\t}\n\n"
		"\tUFUNCTION()\n"
		"\tint Run() const\n"
		"\t{\n"
		"\t\tint import = 5;\n"
		"\t\tFImportFieldStruct Payload;\n"
		"\t\treturn AddParam(import) + Payload.import;\n"
		"\t}\n"
		"}\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("ASImportIdent")));
	ON_SCOPE_EXIT { Engine.Stop(); };

	if (!TestTrue(FString::Printf(TEXT("'import' as identifier should compile cleanly: %s"), *Engine.GetDiagnostic()), Engine.IsReady()))
	{
		return false;
	}

	UClass* ActorClass = Engine.FindScriptClass(TEXT("UImportIdentActor"));
	if (!TestNotNull(TEXT("UImportIdentActor published"), ActorClass))
	{
		return false;
	}

	const int32 Result = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(ActorClass, TEXT("Run"));
	TestEqual(TEXT("Run() using 'import' as local/param/UPROPERTY/struct field returns (5+20)+10 = 35"), Result, 35);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAutomaticImportsReverseAlphabeticalTest,
	"Angelscript.UnitTest.Runtime.AutomaticImports.ReverseAlphabeticalSiblingReferences",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAutomaticImportsReverseAlphabeticalTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAutomaticImportsTest_Private;

	FScopedScriptDir Dir(TEXT("ReverseAlpha"));
	TestTrue(TEXT("Write Z_Provider.as"), Dir.WriteFile(TEXT("Z_Provider.as"), TEXT(
		"const int GProviderMultiplier = 3;\n\n"
		"UENUM()\n"
		"enum EProviderMode\n"
		"{\n"
		"\tNone = 0,\n"
		"\tBoost = 4\n"
		"}\n\n"
		"USTRUCT()\n"
		"struct FProviderPayload\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tint ExtraBonus = 0;\n"
		"}\n\n"
		"int ProviderBaseValue()\n"
		"{\n"
		"\treturn 10;\n"
		"}\n")));

	TestTrue(TEXT("Write A_Consumer.as"), Dir.WriteFile(TEXT("A_Consumer.as"), TEXT(
		"UCLASS()\n"
		"class UReverseAlphaConsumer : UObject\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tFProviderPayload Payload;\n\n"
		"\tUFUNCTION()\n"
		"\tint Evaluate() const\n"
		"\t{\n"
		"\t\tEProviderMode Mode = EProviderMode::Boost;\n"
		"\t\tint ModeBonus = (Mode == EProviderMode::Boost) ? 4 : 0;\n"
		"\t\treturn ProviderBaseValue() * GProviderMultiplier + ModeBonus + Payload.ExtraBonus;\n"
		"\t}\n"
		"}\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("ASRevAlpha")));
	ON_SCOPE_EXIT { Engine.Stop(); };

	if (!TestTrue(FString::Printf(TEXT("Reverse-alphabetical sibling references should compile cleanly: %s"), *Engine.GetDiagnostic()), Engine.IsReady()))
	{
		return false;
	}
	TestEqual(TEXT("Both Z_Provider and A_Consumer published"), Engine.GetPublishedModuleCount(), 2);

	UClass* ConsumerClass = Engine.FindScriptClass(TEXT("UReverseAlphaConsumer"));
	if (!TestNotNull(TEXT("UReverseAlphaConsumer published"), ConsumerClass))
	{
		return false;
	}
	const int32 Result = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(ConsumerClass, TEXT("Evaluate"));
	TestEqual(TEXT("Evaluate() returns 10 * 3 + 4 = 34"), Result, 34);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAutomaticImportsDistinctNamespacesTest,
	"Angelscript.UnitTest.Runtime.AutomaticImports.DistinctNamespacesSameSymbolName",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAutomaticImportsDistinctNamespacesTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAutomaticImportsTest_Private;

	FScopedScriptDir Dir(TEXT("DistinctNS"));
	TestTrue(TEXT("Write AlphaMod.as"), Dir.WriteFile(TEXT("AlphaMod.as"), TEXT(
		"namespace Alpha\n"
		"{\n"
		"\tint Helper() { return 11; }\n"
		"}\n")));
	TestTrue(TEXT("Write BetaMod.as"), Dir.WriteFile(TEXT("BetaMod.as"), TEXT(
		"namespace Beta\n"
		"{\n"
		"\tint Helper() { return 22; }\n"
		"}\n")));
	TestTrue(TEXT("Write ConsumerMod.as"), Dir.WriteFile(TEXT("ConsumerMod.as"), TEXT(
		"UCLASS()\n"
		"class UNamespaceConsumer : UObject\n"
		"{\n"
		"\tUFUNCTION()\n"
		"\tint Sum() const\n"
		"\t{\n"
		"\t\treturn Alpha::Helper() + Beta::Helper();\n"
		"\t}\n"
		"}\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("ASDistinctNS")));
	ON_SCOPE_EXIT { Engine.Stop(); };

	if (!TestTrue(FString::Printf(TEXT("Distinct namespaces with same symbol name should compile cleanly: %s"), *Engine.GetDiagnostic()), Engine.IsReady()))
	{
		return false;
	}
	TestEqual(TEXT("All 3 modules published"), Engine.GetPublishedModuleCount(), 3);

	UClass* ConsumerClass = Engine.FindScriptClass(TEXT("UNamespaceConsumer"));
	if (!TestNotNull(TEXT("UNamespaceConsumer published"), ConsumerClass))
	{
		return false;
	}
	const int32 Result = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(ConsumerClass, TEXT("Sum"));
	TestEqual(TEXT("Alpha::Helper() + Beta::Helper() == 33"), Result, 33);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAutomaticImportsStringCommentImmunityTest,
	"Angelscript.UnitTest.Runtime.AutomaticImports.StringAndBlockCommentPseudoSymbolImmunity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAutomaticImportsStringCommentImmunityTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAutomaticImportsTest_Private;

	// A_Provider sorts before B_Consumer and mentions ConsumerFunc inside a string literal
	// and a block comment. Dependency scanning must ignore string literals and block comments
	// so A_Provider is not falsely ordered after B_Consumer.
	FScopedScriptDir Dir(TEXT("StringCommentImmunity"));
	TestTrue(TEXT("Write A_Provider.as"), Dir.WriteFile(TEXT("A_Provider.as"), TEXT(
		"/* Pseudo-reference in block comment: ConsumerFunc */\n"
		"int ProviderFunc()\n"
		"{\n"
		"\tFString Label = \"ConsumerFunc\";\n"
		"\treturn Label.Len() > 0 ? 17 : 0;\n"
		"}\n")));
	TestTrue(TEXT("Write B_Consumer.as"), Dir.WriteFile(TEXT("B_Consumer.as"), TEXT(
		"int ConsumerFunc()\n"
		"{\n"
		"\treturn ProviderFunc() + 5;\n"
		"}\n\n"
		"UCLASS()\n"
		"class UStringCommentConsumer : UObject\n"
		"{\n"
		"\tUFUNCTION()\n"
		"\tint Run() const\n"
		"\t{\n"
		"\t\treturn ConsumerFunc();\n"
		"\t}\n"
		"}\n")));

	FAngelscriptEngine Engine;
	Engine.Start(Dir.MakeRequest(TEXT("ASStrComment")));
	ON_SCOPE_EXIT { Engine.Stop(); };

	if (!TestTrue(FString::Printf(TEXT("String/block-comment pseudo-symbols must not invert wave ordering: %s"), *Engine.GetDiagnostic()), Engine.IsReady()))
	{
		return false;
	}
	TestEqual(TEXT("Both modules published"), Engine.GetPublishedModuleCount(), 2);

	UClass* ConsumerClass = Engine.FindScriptClass(TEXT("UStringCommentConsumer"));
	if (!TestNotNull(TEXT("UStringCommentConsumer published"), ConsumerClass))
	{
		return false;
	}
	const int32 Result = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(ConsumerClass, TEXT("Run"));
	TestEqual(TEXT("Run() returns 17 + 5 = 22"), Result, 22);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAutomaticImportsMutualReferenceBaselineTest,
	"Angelscript.UnitTest.Runtime.AutomaticImports.MutualCrossModuleReferenceBaseline",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAutomaticImportsMutualReferenceBaselineTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAutomaticImportsTest_Private;

	// Two-phase declaration-first compilation supports mutual A <-> B cross-module function & method
	// calls (including a class holding a cross-module handle field whose target class calls back into A).
	FScopedScriptDir Dir(TEXT("MutualRef"));
	TestTrue(TEXT("Write MutualA.as"), Dir.WriteFile(TEXT("MutualA.as"), TEXT(
		"int MutualFuncA(int N)\n"
		"{\n"
		"\treturn N <= 0 ? 0 : MutualFuncB(N - 1) + 1;\n"
		"}\n\n"
		"UCLASS()\n"
		"class UMutualCallerA : UObject\n"
		"{\n"
		"\tUMutualPeerB Peer;\n\n"
		"\tUFUNCTION()\n"
		"\tint RunMutual()\n"
		"\t{\n"
		"\t\tUMutualPeerB LocalPeer = Cast<UMutualPeerB>(NewObject(this, UMutualPeerB::StaticClass()));\n"
		"\t\treturn MutualFuncA(4) + LocalPeer.CallBackToA();\n"
		"\t}\n"
		"}\n")));
	TestTrue(TEXT("Write MutualB.as"), Dir.WriteFile(TEXT("MutualB.as"), TEXT(
		"int MutualFuncB(int N)\n"
		"{\n"
		"\treturn N <= 0 ? 0 : MutualFuncA(N - 1) + 2;\n"
		"}\n\n"
		"UCLASS()\n"
		"class UMutualPeerB : UObject\n"
		"{\n"
		"\tint CallBackToA() const { return MutualFuncA(2); }\n"
		"}\n")));

	IConsoleVariable* WorkerCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Compiler.WorkerCount"));
	const int32 SavedWorkers = WorkerCVar ? WorkerCVar->GetInt() : 1;
	ON_SCOPE_EXIT { if (WorkerCVar) WorkerCVar->Set(SavedWorkers, ECVF_SetByCode); };

	for (const int32 Workers : { 1, 4 })
	{
		if (WorkerCVar) WorkerCVar->Set(Workers, ECVF_SetByCode);
		FAngelscriptEngine Engine;
		Engine.Start(Dir.MakeRequest(*FString::Printf(TEXT("ASMutualRefW%d"), Workers)));
		ON_SCOPE_EXIT { Engine.Stop(); };

		if (!TestTrue(FString::Printf(TEXT("Mutual A <-> B compiles cleanly under %d worker(s): %s"), Workers, *Engine.GetDiagnostic()), Engine.IsReady()))
		{
			return false;
		}
		TestEqual(TEXT("Mutual A <-> B publishes both modules"), Engine.GetPublishedModuleCount(), 2);
		UClass* CallerClass = Engine.FindScriptClass(TEXT("UMutualCallerA"));
		if (!TestNotNull(TEXT("UMutualCallerA published"), CallerClass))
		{
			return false;
		}
		// MutualFuncA(4) == 6, LocalPeer.CallBackToA() == MutualFuncA(2) == 3 -> total == 9
		const int32 Result = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(CallerClass, TEXT("RunMutual"));
		TestEqual(FString::Printf(TEXT("MutualFuncA(4) + Peer.CallBackToA() == 9 under %d worker(s)"), Workers), Result, 9);
	}

	// True cyclic inheritance MUST still be rejected cleanly with a diagnostic.
	{
		FScopedScriptDir CycInhDir(TEXT("CyclicInherit"));
		TestTrue(TEXT("Write CycA.as"), CycInhDir.WriteFile(TEXT("CycA.as"), TEXT("class FCycA : FCycB { int X = 1; }\n")));
		TestTrue(TEXT("Write CycB.as"), CycInhDir.WriteFile(TEXT("CycB.as"), TEXT("class FCycB : FCycA { int Y = 2; }\n")));

		FAngelscriptEngine CycEngine;
		CycEngine.Start(CycInhDir.MakeRequest(TEXT("ASCycInh")));
		ON_SCOPE_EXIT { CycEngine.Stop(); };

		TestFalse(TEXT("Cyclic inheritance must fail compilation"), CycEngine.IsReady());
		TestEqual(TEXT("Cyclic inheritance leaves engine Failed"), CycEngine.GetState(), EAngelscriptEngineState::Failed);
		TestFalse(TEXT("Cyclic inheritance emits a diagnostic"), CycEngine.GetDiagnostic().IsEmpty());
	}

	// True cyclic by-value struct embedding MUST still be rejected cleanly with a diagnostic.
	{
		FScopedScriptDir CycValDir(TEXT("CyclicValue"));
		TestTrue(TEXT("Write ValA.as"), CycValDir.WriteFile(TEXT("ValA.as"), TEXT("struct FValA { FValB B; }\n")));
		TestTrue(TEXT("Write ValB.as"), CycValDir.WriteFile(TEXT("ValB.as"), TEXT("struct FValB { FValA A; }\n")));

		FAngelscriptEngine ValEngine;
		ValEngine.Start(CycValDir.MakeRequest(TEXT("ASCycVal")));
		ON_SCOPE_EXIT { ValEngine.Stop(); };

		TestFalse(TEXT("Cyclic by-value struct embedding must fail compilation"), ValEngine.IsReady());
		TestEqual(TEXT("Cyclic by-value struct embedding leaves engine Failed"), ValEngine.GetState(), EAngelscriptEngineState::Failed);
		TestFalse(TEXT("Cyclic by-value struct embedding emits a diagnostic"), ValEngine.GetDiagnostic().IsEmpty());
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptSharedSymbolIndexRuntimeDeterminismAndHotReloadTest,
	"Angelscript.UnitTest.Runtime.SharedSymbolIndex.MultiWaveDeterminismAndHotReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptSharedSymbolIndexRuntimeDeterminismAndHotReloadTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAutomaticImportsTest_Private;

	IConsoleVariable* WorkerCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Compiler.WorkerCount"));
	if (!TestNotNull(TEXT("as.Compiler.WorkerCount exists"), WorkerCVar))
	{
		return false;
	}
	const int32 SavedWorkers = WorkerCVar->GetInt();
	ON_SCOPE_EXIT { WorkerCVar->Set(SavedWorkers, ECVF_SetByCode); };

	FScopedScriptDir Dir(TEXT("SharedIdxDetHR"));
	for (int32 i = 0; i < 10; ++i)
	{
		Dir.WriteFile(*FString::Printf(TEXT("Z_Prov_%02d.as"), i), *FString::Printf(
			TEXT("UENUM()\nenum EDetMode_%02d { Low = %d, High = %d }\n"
			     "USTRUCT()\nstruct FDetItem_%02d { UPROPERTY() int Val = %d; }\n"
			     "int DetHelper_%02d(int X) { return X + %d; }\n"
			     "int DetHelper_%02d(int X, int Y) { return X + Y + %d; }\n"),
			i, i, i + 10, i, i + 1, i, i + 2, i, i + 3));
	}
	Dir.WriteFile(TEXT("A_TopConsumer.as"), TEXT(
		"UCLASS()\n"
		"class USharedIdxTopConsumer : UObject\n"
		"{\n"
		"\tUPROPERTY()\n"
		"\tTArray<int> Numbers;\n\n"
		"\tUPROPERTY()\n"
		"\tFDetItem_02 Item;\n\n"
		"\tUFUNCTION()\n"
		"\tint Compute() const\n"
		"\t{\n"
		"\t\tint M = int(EDetMode_05::High);\n"
		"\t\treturn Item.Val + M + DetHelper_00(1) + DetHelper_00(2, 3) + DetHelper_09(4);\n"
		"\t}\n"
		"}\n"));

	auto RunWithWorkers = [&](int32 Workers, int32& OutResult) -> bool
	{
		WorkerCVar->Set(Workers, ECVF_SetByCode);
		FAngelscriptEngine Engine;
		Engine.Start(Dir.MakeRequest(*FString::Printf(TEXT("ASSharedIdxW%d"), Workers)));
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(FString::Printf(TEXT("Workers=%d ready: %s"), Workers, *Engine.GetDiagnostic()), Engine.IsReady()))
		{
			return false;
		}
		if (!TestEqual(TEXT("Published 11 modules"), Engine.GetPublishedModuleCount(), 11))
		{
			return false;
		}
		UClass* Cls = Engine.FindScriptClass(TEXT("USharedIdxTopConsumer"));
		if (!TestNotNull(TEXT("USharedIdxTopConsumer found"), Cls)) return false;
		OutResult = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(Cls, TEXT("Compute"));
		return true;
	};

	int32 Result1W = 0, Result4W = 0;
	if (!RunWithWorkers(1, Result1W) || !RunWithWorkers(4, Result4W)) return false;
	// Expected: Item.Val(3) + EDetMode_05::High(15) + DetHelper_00(1)->3 + DetHelper_00(2,3)->8 + DetHelper_09(4)->15 = 44
	TestEqual(TEXT("1-worker result is 44"), Result1W, 44);
	TestEqual(TEXT("4-worker matches 1-worker deterministically"), Result4W, Result1W);

	// Verify HotReload of Z_Prov_00 updates result cleanly with no stale pointers
	WorkerCVar->Set(4, ECVF_SetByCode);
	FAngelscriptEngine ReloadEngine;
	ReloadEngine.Start(Dir.MakeRequest(TEXT("ASSharedIdxReload")));
	ON_SCOPE_EXIT { ReloadEngine.Stop(); };
	if (!TestTrue(TEXT("ReloadEngine ready"), ReloadEngine.IsReady())) return false;

	Dir.WriteFile(TEXT("Z_Prov_00.as"), TEXT(
		"UENUM()\nenum EDetMode_00 { Low = 0, High = 10 }\n"
		"USTRUCT()\nstruct FDetItem_00 { UPROPERTY() int Val = 1; }\n"
		"int DetHelper_00(int X) { return X + 102; }\n"
		"int DetHelper_00(int X, int Y) { return X + Y + 3; }\n"));
	const EAngelscriptSourceReloadResult ReloadRes = ReloadEngine.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
	TestEqual(TEXT("HotReload Z_Prov_00 applied cleanly"), ReloadRes, EAngelscriptSourceReloadResult::Applied);

	UClass* ClsAfter = ReloadEngine.FindScriptClass(TEXT("USharedIdxTopConsumer"));
	if (!TestNotNull(TEXT("USharedIdxTopConsumer valid after reload"), ClsAfter)) return false;
	const int32 ReloadedResult = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(ClsAfter, TEXT("Compute"));
	TestEqual(TEXT("HotReloaded result updated by +100 to 144"), ReloadedResult, 144);

	return !HasAnyErrors();
}
#endif
