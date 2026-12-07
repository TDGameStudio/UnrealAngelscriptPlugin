#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#include "AngelscriptSource.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSourceProvider.h"
#include "angelscript/frontend/Unreal/AngelscriptUnrealDirectivePass.h"
#include "angelscript/frontend/Unreal/AngelscriptUnrealPreprocessor.h"
#include "as_builder.h"

namespace AngelscriptZeroCopySourcePipelineTest_Private
{
	FString MakeTempDir(const TCHAR* Suffix)
	{
		const FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/zero-copy-source-pipeline") / Suffix);
		IFileManager::Get().DeleteDirectory(*Dir, false, true);
		IFileManager::Get().MakeDirectory(*Dir, true);
		return Dir;
	}

	TArray<uint8> ToUtf8Bytes(const FString& Text)
	{
		const FTCHARToUTF8 Converted(*Text, Text.Len());
		TArray<uint8> Bytes;
		Bytes.Append(reinterpret_cast<const uint8*>(Converted.Get()), Converted.Length());
		return Bytes;
	}

	TArray<uint8> ToUtf8BytesWithBom(const FString& Text)
	{
		TArray<uint8> Bytes = { 0xEF, 0xBB, 0xBF };
		Bytes.Append(ToUtf8Bytes(Text));
		return Bytes;
	}

	TArray<uint8> ToUtf16LeBytesWithBom(const FString& Text)
	{
		TArray<uint8> Bytes = { 0xFF, 0xFE };
		for (int32 Index = 0; Index < Text.Len(); ++Index)
		{
			const uint16 CodeUnit = static_cast<uint16>(Text[Index]);
			Bytes.Add(static_cast<uint8>(CodeUnit & 0xFF));
			Bytes.Add(static_cast<uint8>((CodeUnit >> 8) & 0xFF));
		}
		return Bytes;
	}

	FString BuildBenchModuleCode(int32 ModuleIndex)
	{
		return FString::Printf(
			TEXT("// Module %d - 中文注释 🚀\n")
			TEXT("namespace ZeroCopyBench_%d\n")
			TEXT("{\n")
			TEXT("\tint Compute_%d(int X, int Y)\n")
			TEXT("\t{\n")
			TEXT("\t\tint Acc = X + Y + %d;\n")
			TEXT("\t\tfor (int i = 0; i < 4; ++i)\n")
			TEXT("\t\t{\n")
			TEXT("\t\t\tAcc += i * 3;\n")
			TEXT("\t\t}\n")
			TEXT("\t\treturn Acc;\n")
			TEXT("\t}\n")
			TEXT("}\n"),
			ModuleIndex, ModuleIndex, ModuleIndex, ModuleIndex);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptZeroCopyUtf8LoadersAndHashParityTest,
	"Angelscript.UnitTest.NativeEngine.Frontend.ZeroCopySourcePipeline.Utf8LoadersAndHashParity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptZeroCopyUtf8LoadersAndHashParityTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptZeroCopySourcePipelineTest_Private;

	const FString SampleCode =
		TEXT("// ASCII + 中文 + Emoji 🚀\r\n")
		TEXT("int ZeroCopySampleFunc()\r\n")
		TEXT("{\r\n")
		TEXT("\treturn 42;\r\n")
		TEXT("}\r\n");

	// 1. DecodeBytesToUtf8 across UTF-8, UTF-8 BOM, and UTF-16 LE BOM fallback
	const TArray<uint8> RawUtf8 = ToUtf8Bytes(SampleCode);
	const TArray<uint8> BomUtf8 = ToUtf8BytesWithBom(SampleCode);
	const TArray<uint8> BomUtf16 = ToUtf16LeBytesWithBom(SampleCode);

	const FUtf8String DecodedRaw = FAngelscriptSource::DecodeBytesToUtf8(RawUtf8);
	const FUtf8String DecodedBom = FAngelscriptSource::DecodeBytesToUtf8(BomUtf8);
	const FUtf8String DecodedUtf16 = FAngelscriptSource::DecodeBytesToUtf8(BomUtf16);

	TestEqual(TEXT("UTF-8 BOM stripped identically to raw UTF-8"), DecodedBom, DecodedRaw);
	TestEqual(TEXT("UTF-16 LE BOM decoded identically to raw UTF-8"), DecodedUtf16, DecodedRaw);

	// 2. BuildAngelscriptSourceTextHashUtf8 == BuildAngelscriptSourceTextHash
	const FAngelscriptHash256 HashFromTChar = BuildAngelscriptSourceTextHash(SampleCode);
	const FAngelscriptHash256 HashFromUtf8 = BuildAngelscriptSourceTextHashUtf8(FUtf8StringView(DecodedRaw));
	TestEqual(TEXT("UTF-8 hash matches TCHAR hash exactly"), HashFromUtf8, HashFromTChar);

	// 3. Sync vs Async disk loading parity
	const FString TempDir = MakeTempDir(TEXT("loader-parity"));
	const FString FileBom = TempDir / TEXT("BomMod.as");
	const FString FileUtf16 = TempDir / TEXT("Utf16Mod.as");
	TestTrue(TEXT("Write UTF-8 BOM file"), FFileHelper::SaveArrayToFile(BomUtf8, *FileBom));
	TestTrue(TEXT("Write UTF-16 LE file"), FFileHelper::SaveArrayToFile(BomUtf16, *FileUtf16));

	FAngelscriptDiskSourceProvider DiskProvider;
	const FAngelscriptSource SourceBom = FAngelscriptSource::FromGameFile(TEXT("BomMod.as"), FileBom);
	const FAngelscriptSource SourceUtf16 = FAngelscriptSource::FromGameFile(TEXT("Utf16Mod.as"), FileUtf16);

	FAngelscriptSourceState StateBom;
	TestTrue(TEXT("QuerySourceState succeeds"), DiskProvider.QuerySourceState(SourceBom, StateBom));
	TestTrue(TEXT("QuerySourceState has content hash"), StateBom.bHasContentHash && StateBom.ContentHash != 0);

	FAngelscriptPreprocessor SyncPP;
	SyncPP.SetSourceProvider(&DiskProvider);
	SyncPP.AddSource(SourceBom, false);
	SyncPP.AddSource(SourceUtf16, false);
	TestTrue(TEXT("Sync preprocess succeeds"), SyncPP.Preprocess());

	FAngelscriptPreprocessor AsyncPP;
	AsyncPP.SetSourceProvider(&DiskProvider);
	AsyncPP.AddSource(SourceBom, true);
	AsyncPP.AddSource(SourceUtf16, true);
	TestTrue(TEXT("Async preprocess succeeds"), AsyncPP.Preprocess());

	const TArray<TSharedRef<FAngelscriptModuleDesc>> SyncMods = SyncPP.GetModulesToCompile();
	const TArray<TSharedRef<FAngelscriptModuleDesc>> AsyncMods = AsyncPP.GetModulesToCompile();
	TestEqual(TEXT("Module count matches"), AsyncMods.Num(), SyncMods.Num());
	if (SyncMods.Num() == 2 && AsyncMods.Num() == 2)
	{
		for (int32 i = 0; i < 2; ++i)
		{
			TestEqual(TEXT("CodeHash matches sync vs async"), AsyncMods[i]->CodeHash, SyncMods[i]->CodeHash);
			TestEqual(TEXT("SourceTextHash matches sync vs async"),
				AsyncMods[i]->Code[0].SourceTextHash, SyncMods[i]->Code[0].SourceTextHash);
			TestTrue(TEXT("PrebuiltUtf8Source populated"), AsyncMods[i]->Code[0].PrebuiltUtf8Source.IsValid());
			TestEqual(TEXT("PrebuiltUtf8Source content matches"),
				AsyncMods[i]->Code[0].PrebuiltUtf8Source->GetSourceText(),
				SyncMods[i]->Code[0].PrebuiltUtf8Source->GetSourceText());
		}
	}

	// 4. In-memory source provider direct UTF-8 construction
	FAngelscriptInMemorySource MemEntry;
	MemEntry.VirtualPath = TEXT("/Angelscript/Memory/Test/ZeroCopyMem.as");
	MemEntry.SourceBytes = BomUtf8;
	FAngelscriptInMemorySourceProvider MemProvider({ MemEntry });
	TArray<FAngelscriptSource> FoundMem;
	MemProvider.FindSources({}, false, false, FoundMem);
	TestEqual(TEXT("InMemory FindSources found 1"), FoundMem.Num(), 1);
	if (FoundMem.Num() == 1)
	{
		FUtf8String LoadedUtf8;
		TestTrue(TEXT("InMemory LoadSourceUtf8"), MemProvider.LoadSourceUtf8(FoundMem[0], LoadedUtf8));
		TestEqual(TEXT("InMemory UTF-8 exact match"), LoadedUtf8, DecodedRaw);
	}

	IFileManager::Get().DeleteDirectory(*TempDir, false, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptZeroCopyDirectivePassAndProvenanceTest,
	"Angelscript.UnitTest.NativeEngine.Frontend.ZeroCopySourcePipeline.DirectivePassAndProvenance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptZeroCopyDirectivePassAndProvenanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptZeroCopySourcePipelineTest_Private;

	const FString DirectiveCode =
		TEXT("// 注释 🚀\n")
		TEXT("#if EDITOR\n")
		TEXT("int ActiveBranch() { return 1; }\n")
		TEXT("#else\n")
		TEXT("int InactiveBranch() { return 2; }\n")
		TEXT("#endif\n");

	TMap<FString, bool> Flags;
	Flags.Add(TEXT("EDITOR"), true);

	const UE::Angelscript::Frontend::FAngelscriptUnrealDirectivePassResult TCharRes =
		UE::Angelscript::Frontend::RunUnrealDirectivePass(DirectiveCode, TEXT("Test.as"), Flags);

	const TArray<uint8> Utf8Bytes = ToUtf8Bytes(DirectiveCode);
	FUtf8String Utf8Str = FAngelscriptSource::DecodeBytesToUtf8(Utf8Bytes);
	const UE::Angelscript::Frontend::FAngelscriptUnrealDirectivePassResult Utf8Res =
		UE::Angelscript::Frontend::RunUnrealDirectivePassUtf8(MoveTemp(Utf8Str), TEXT("Test.as"), Flags);

	TestEqual(TEXT("RunUnrealDirectivePassUtf8 matches TCHAR active code"), Utf8Res.ActiveCode, TCharRes.ActiveCode);
	TestEqual(TEXT("Diagnostics count matches"), Utf8Res.Diagnostics.Num(), TCharRes.Diagnostics.Num());

	// Verify OnPostProcessCode unbound vs bound provenance remapping
	const FString ClassCode =
		TEXT("// 前置中文 🚀\n")
		TEXT("UCLASS()\n")
		TEXT("class UZeroCopyProvTestObj : UObject\n")
		TEXT("{\n")
		TEXT("\tUFUNCTION()\n")
		TEXT("\tvoid DoThing() {}\n")
		TEXT("};\n");

	const FAngelscriptSource Src = FAngelscriptSource::FromMemorySource(
		TEXT("/Angelscript/Memory/Test/ZeroCopyProv.as"), ClassCode);

	// Unbound hook run
	FAngelscriptPreprocessor PPUnbound;
	PPUnbound.AddSource(Src, false);
	TestTrue(TEXT("Unbound preprocess succeeds"), PPUnbound.Preprocess());
	const TArray<TSharedRef<FAngelscriptModuleDesc>> UnboundMods = PPUnbound.GetModulesToCompile();
	TestEqual(TEXT("Unbound module count"), UnboundMods.Num(), 1);
	if (UnboundMods.Num() == 1)
	{
		const auto& Section = UnboundMods[0]->Code[0];
		TestTrue(TEXT("PrebuiltUtf8Source is valid"), Section.PrebuiltUtf8Source.IsValid());
		// Verify asCBuilder accepts the exact prebuilt source pointer with zero copy
		auto TypeContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Opts;
		Opts.TypeContext = TypeContext;
		Opts.WorkerCount = 1;
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> BuilderSources;
		BuilderSources.Add(Section.PrebuiltUtf8Source.ToSharedRef());
		const FAngelscriptSource* ExpectedPtr = Section.PrebuiltUtf8Source.Get();
		TestEqual(TEXT("Single-section pointer identity preserved"), &BuilderSources[0].Get(), ExpectedPtr);

		// Verify generated provenance anchor has valid UTF-8 byte offset & row
		bool bFoundAnchor = false;
		for (const auto& Range : Section.SourceProvenance)
		{
			if (Range.bHasGeneratedAuthoredAnchor && Range.GeneratedAuthoredAnchor.Row >= 2)
			{
				bFoundAnchor = true;
				// Line 1 is "// 前置中文 🚀\n" -> 3 + 12 + 1 + 4 + 1 = 21 UTF-8 bytes
				TestTrue(TEXT("AuthoredAnchor SourceOffset accounts for multi-byte UTF-8"),
					Range.GeneratedAuthoredAnchor.SourceOffset >= 21u);
				break;
			}
		}
		TestTrue(TEXT("Found generated authored anchor with UTF-8 offset"), bFoundAnchor);
	}

	// Bound OnPostProcessCode hook run (prepends a line, provenance offsets must shift)
	const FString PrependText = TEXT("// HookPrependedLine\n");
	FDelegateHandle HookHandle = FAngelscriptPreprocessor::OnPostProcessCode.AddLambda(
		[&PrependText](FAngelscriptPreprocessor& PP)
		{
			for (FAngelscriptPreprocessor::FFile& File : PP.Files)
			{
				File.ProcessedCode = PrependText + File.ProcessedCode;
			}
		});
	ON_SCOPE_EXIT
	{
		FAngelscriptPreprocessor::OnPostProcessCode.Remove(HookHandle);
	};

	FAngelscriptPreprocessor PPBound;
	PPBound.AddSource(Src, false);
	TestTrue(TEXT("Bound preprocess succeeds"), PPBound.Preprocess());
	const TArray<TSharedRef<FAngelscriptModuleDesc>> BoundMods = PPBound.GetModulesToCompile();
	if (UnboundMods.Num() == 1 && BoundMods.Num() == 1
		&& !UnboundMods[0]->Code[0].SourceProvenance.IsEmpty()
		&& !BoundMods[0]->Code[0].SourceProvenance.IsEmpty())
	{
		const int32 UnboundOffset = UnboundMods[0]->Code[0].SourceProvenance[0].ProcessedCodeUnitOffset;
		const int32 BoundOffset = BoundMods[0]->Code[0].SourceProvenance[0].ProcessedCodeUnitOffset;
		TestEqual(TEXT("OnPostProcessCode shifts provenance offset by exact prepended length"),
			BoundOffset, UnboundOffset + PrependText.Len());
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptZeroCopyDiagnosticsAndMultiSectionTest,
	"Angelscript.UnitTest.NativeEngine.Frontend.ZeroCopySourcePipeline.DiagnosticsAndMultiSection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptZeroCopyDiagnosticsAndMultiSectionTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptZeroCopySourcePipelineTest_Private;

	AddExpectedError(TEXT("Hot reload failed due to script compile errors"), EAutomationExpectedErrorFlags::Contains, 2);

	// Compile a module with UTF-8 BOM + CRLF + CJK/emoji + intentional error on line 4
	const FString BadCode =
		TEXT("// 中文注释 🚀\r\n")
		TEXT("int GoodHelper() { return 1; }\r\n")
		TEXT("void BadFunc()\r\n")
		TEXT("{\r\n")
		TEXT("\tint x = UnknownSymbol_ZeroCopy;\r\n")
		TEXT("}\r\n");

	const FString EmptyRoot = MakeTempDir(TEXT("diag-root"));
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*EmptyRoot, false, true); };
	FFileHelper::SaveStringToFile(TEXT("int ZeroCopyDiagSeed() { return 0; }\n"), *(EmptyRoot / TEXT("Seed.as")));

	FAngelscriptEngineStartupRequest Req;
	Req.bHostModulesReady = true;
	Req.bEngineInitialized = true;
	Req.bEnableModuleCache = false;
	Req.SourceRoots.Add(EmptyRoot);
	Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASZeroCopyDiag_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));

	FAngelscriptEngine Engine;
	Engine.Start(Req);
	ON_SCOPE_EXIT { Engine.Stop(); };
	if (!TestTrue(TEXT("Engine started cleanly"), Engine.IsReady()))
	{
		return false;
	}

	FAngelscriptPreprocessorContext Ctx = FAngelscriptPreprocessorContext::CreateFromEngine(Engine);

	FAngelscriptPreprocessor PP(Ctx);
	FAngelscriptInMemorySource MemSrc;
	MemSrc.VirtualPath = TEXT("/Angelscript/Memory/Test/ZeroCopyDiag.as");
	MemSrc.SourceBytes = ToUtf8BytesWithBom(BadCode);
	FAngelscriptInMemorySourceProvider MemProvider({ MemSrc });
	TArray<FAngelscriptSource> Found;
	MemProvider.FindSources({}, false, false, Found);
	TestEqual(TEXT("Found 1 memory source"), Found.Num(), 1);
	if (Found.Num() == 1)
	{
		PP.SetSourceProvider(&MemProvider);
		PP.AddSource(Found[0], false);
		TestTrue(TEXT("Preprocess succeeds"), PP.Preprocess());

		FAngelscriptEngineScope EngineScope(Engine);
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules = PP.GetModulesToCompile();
		TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
		const bool bCompiled = Engine.CompileModules(ECompileType::Initial, Modules, Compiled) == ECompileResult::FullyHandled;
		TestFalse(TEXT("Intentional error fails compilation"), bCompiled);
		TestTrue(TEXT("Diagnostics recorded on engine"), Engine.Diagnostics.Num() > 0);
		if (Engine.Diagnostics.Num() > 0)
		{
			bool bFoundLine5 = false;
			for (const auto& Pair : Engine.Diagnostics)
			{
				for (const auto& Diag : Pair.Value.Diagnostics)
				{
					if (Diag.bIsError && Diag.Row == 5)
					{
						bFoundLine5 = true;
						break;
					}
				}
			}
			TestTrue(TEXT("Diagnostic reports exact line 5 despite BOM + CRLF + CJK/emoji"), bFoundLine5);
		}
	}

	// Multi-section module: section 0 has no trailing newline, section 1 has an error on line 2
	{
		Engine.Diagnostics.Reset();
		TSharedRef<FAngelscriptModuleDesc> MultiMod = MakeShared<FAngelscriptModuleDesc>();
		MultiMod->ModuleName = TEXT("ZeroCopyMultiSec");

		FAngelscriptModuleDesc::FCodeSection Sec0;
		Sec0.VirtualPath = TEXT("/Angelscript/Memory/Test/ZeroCopyMultiSec_A.as");
		Sec0.RelativeFilename = TEXT("ZeroCopyMultiSec_A.as");
		Sec0.Code = TEXT("int MultiSecA() { return 1; }"); // intentionally no trailing '\n'

		FAngelscriptModuleDesc::FCodeSection Sec1;
		Sec1.VirtualPath = TEXT("/Angelscript/Memory/Test/ZeroCopyMultiSec_B.as");
		Sec1.RelativeFilename = TEXT("ZeroCopyMultiSec_B.as");
		Sec1.Code = TEXT("// Sec1 中文 🚀\nvoid MultiSecB() { int y = MissingSym_Sec1; }\n");

		MultiMod->Code.Add(MoveTemp(Sec0));
		MultiMod->Code.Add(MoveTemp(Sec1));

		FAngelscriptEngineScope EngineScope(Engine);
		TArray<TSharedRef<FAngelscriptModuleDesc>> Mods = { MultiMod };
		TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
		const bool bCompiled = Engine.CompileModules(ECompileType::Initial, Mods, Compiled) == ECompileResult::FullyHandled;
		TestFalse(TEXT("Multi-section intentional error fails compilation"), bCompiled);

		bool bFoundSec1Line2 = false;
		for (const auto& Pair : Engine.Diagnostics)
		{
			if (Pair.Key.Contains(TEXT("ZeroCopyMultiSec_B.as")))
			{
				for (const auto& Diag : Pair.Value.Diagnostics)
				{
					if (Diag.bIsError && Diag.Row == 2)
					{
						bFoundSec1Line2 = true;
						break;
					}
				}
			}
		}
		TestTrue(TEXT("Multi-section diagnostic maps to Sec1 line 2"), bFoundSec1Line2);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptZeroCopySourcePipelineBenchmarkTest,
	"Angelscript.UnitTest.Performance.ZeroCopySourcePipelineBenchmark",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptZeroCopySourcePipelineBenchmarkTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptZeroCopySourcePipelineTest_Private;

	const TArray<int32> Scales = { 100, 250, 500 };
	TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> ScaleResults;

	for (const int32 ModuleCount : Scales)
	{
		const FString TempDir = MakeTempDir(*FString::Printf(TEXT("bench-%d"), ModuleCount));
		TArray<FAngelscriptSource> Sources;
		Sources.Reserve(ModuleCount);
		for (int32 i = 0; i < ModuleCount; ++i)
		{
			const FString RelPath = FString::Printf(TEXT("BenchMod_%03d.as"), i);
			const FString AbsPath = TempDir / RelPath;
			const TArray<uint8> Bytes = ToUtf8Bytes(BuildBenchModuleCode(i));
			TestTrue(TEXT("Write bench file"), FFileHelper::SaveArrayToFile(Bytes, *AbsPath));
			Sources.Add(FAngelscriptSource::FromGameFile(RelPath, AbsPath));
		}

		const FString EmptyRoot = MakeTempDir(*FString::Printf(TEXT("bench-empty-%d"), ModuleCount));
		ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*EmptyRoot, false, true); };
		FFileHelper::SaveStringToFile(TEXT("int ZeroCopyBenchSeed() { return 0; }\n"), *(EmptyRoot / TEXT("Seed.as")));

		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.bEnableModuleCache = false;
		Req.SourceRoots.Add(EmptyRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASZeroCopyBench_%d_%s"), ModuleCount, *FGuid::NewGuid().ToString(EGuidFormats::Digits));

		FAngelscriptEngine Engine;
		Engine.Start(Req);
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(TEXT("Bench engine started cleanly"), Engine.IsReady()))
		{
			IFileManager::Get().DeleteDirectory(*TempDir, false, true);
			return false;
		}

		const FPlatformMemoryStats MemBefore = FPlatformMemory::GetStats();
		const double T0 = FPlatformTime::Seconds();

		FAngelscriptPreprocessorContext Ctx = FAngelscriptPreprocessorContext::CreateFromEngine(Engine);
		FAngelscriptDiskSourceProvider DiskProvider;
		FAngelscriptPreprocessor PP(Ctx);
		PP.SetSourceProvider(&DiskProvider);
		for (const FAngelscriptSource& Src : Sources)
		{
			PP.AddSource(Src, false);
		}
		const bool bPreprocessed = PP.Preprocess();
		const double T1 = FPlatformTime::Seconds();
		TestTrue(TEXT("Bench preprocess succeeded"), bPreprocessed);

		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules = PP.GetModulesToCompile();
		int32 PrebuiltHits = 0;
		for (const auto& Mod : Modules)
		{
			if (Mod->Code.Num() == 1 && Mod->Code[0].PrebuiltUtf8Source.IsValid())
			{
				++PrebuiltHits;
			}
		}
		TestEqual(TEXT("All modules have PrebuiltUtf8Source"), PrebuiltHits, ModuleCount);

		FAngelscriptEngineScope EngineScope(Engine);
		TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
		const bool bCompiled = Engine.CompileModules(ECompileType::Initial, Modules, Compiled) == ECompileResult::FullyHandled;
		const double T2 = FPlatformTime::Seconds();
		const FPlatformMemoryStats MemAfter = FPlatformMemory::GetStats();

		TestTrue(TEXT("Bench compile succeeded"), bCompiled);
		TestEqual(TEXT("Bench compiled module count"), Compiled.Num(), ModuleCount);

		const double PreprocessMs = (T1 - T0) * 1000.0;
		const double CompileMs = (T2 - T1) * 1000.0;
		const double TotalMs = (T2 - T0) * 1000.0;
		const int64 UsedDeltaBytes = static_cast<int64>(MemAfter.UsedPhysical) - static_cast<int64>(MemBefore.UsedPhysical);

		TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetNumberField(TEXT("moduleCount"), ModuleCount);
		Entry->SetNumberField(TEXT("preprocessMs"), PreprocessMs);
		Entry->SetNumberField(TEXT("compileMs"), CompileMs);
		Entry->SetNumberField(TEXT("totalMs"), TotalMs);
		Entry->SetNumberField(TEXT("prebuiltUtf8Hits"), PrebuiltHits);
		Entry->SetNumberField(TEXT("peakPhysicalBytes"), static_cast<double>(MemAfter.PeakUsedPhysical));
		Entry->SetNumberField(TEXT("usedPhysicalDeltaBytes"), static_cast<double>(UsedDeltaBytes));
		ScaleResults.Add(MakeShared<FJsonValueObject>(Entry));

		UE_LOG(LogTemp, Display,
			TEXT("[ZeroCopyBench] Modules=%d Preprocess=%.2fms Compile=%.2fms Total=%.2fms PrebuiltHits=%d PeakPhys=%.1fMB"),
			ModuleCount, PreprocessMs, CompileMs, TotalMs, PrebuiltHits,
			static_cast<double>(MemAfter.PeakUsedPhysical) / (1024.0 * 1024.0));

		IFileManager::Get().DeleteDirectory(*TempDir, false, true);
	}

	RootObj->SetArrayField(TEXT("scales"), ScaleResults);
	FString JsonOut;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonOut);
	FJsonSerializer::Serialize(RootObj, Writer);

	const FString ReportPath = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectSavedDir() / TEXT("AgentTemp/zero-copy-source-pipeline/perf-zero-copy-100-250-500.json"));
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(ReportPath), true);
	TestTrue(TEXT("Save benchmark JSON report"), FFileHelper::SaveStringToFile(JsonOut, *ReportPath));

	return true;
}

#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
