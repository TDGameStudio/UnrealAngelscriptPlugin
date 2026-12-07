#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"
#include "Async/ParallelFor.h"
#include "frontend/Unreal/AngelscriptUnrealDirectivePass.h"
#include "frontend/Unreal/AngelscriptUnrealSugarLowering.h"

#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "GameFramework/Actor.h"
#include "UObject/Interface.h"
#include "Misc/ScopedSlowTask.h"

#include "frontend/Unreal/Helper_CommentFormat.h"

#include "AngelscriptSettings.h"
#include "FunctionBinding/NativeBindingTableBridge.h"
#include "AngelscriptType.h"
#include "AngelscriptMemoryTags.h"
#include "AngelscriptSourceProvider.h"

#include "Internationalization/Regex.h"
#include "Misc/FileHelper.h"

#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_generic.h"
#include "EndAngelscriptHeaders.h"

#include "Subsystems/Subsystem.h"
#include "Subsystems/EngineSubsystem.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "Subsystems/GameInstanceSubsystem.h"
#if WITH_EDITOR
#include "EditorSubsystem.h"
#endif

#define XXH_PRIVATE_API
#include "Hash/xxhash.h"

FOnAngelscriptPreprocessHook FAngelscriptPreprocessor::OnProcessChunks;
FOnAngelscriptPreprocessHook FAngelscriptPreprocessor::OnPostProcessCode;

namespace AngelscriptPreprocessor_Private
{
	struct FProcessedSourceEdit
	{
		int32 OldStart = 0;
		int32 OldEnd = 0;
		int32 NewStart = 0;
		int32 NewEnd = 0;
	};

	FString SourceSectionName(const FAngelscriptPreprocessor::FFile& File)
	{
		if (!File.AbsoluteFilename.IsEmpty())
		{
			return File.AbsoluteFilename;
		}
		if (!File.VirtualPath.IsEmpty())
		{
			return File.VirtualPath;
		}
		return File.RelativeFilename;
	}

	static uint32 CountUtf8BytesForTCharRange(const TCHAR* Data, int32 Start, int32 Length)
	{
		uint32 ByteCount = 0;
		const int32 End = Start + Length;
		for (int32 Index = Start; Index < End; ++Index)
		{
			const uint32 CodeUnit = static_cast<uint32>(Data[Index]);
			if (CodeUnit <= 0x7Fu)
			{
				ByteCount += 1;
			}
			else if (CodeUnit <= 0x7FFu)
			{
				ByteCount += 2;
			}
			else if (CodeUnit >= 0xD800u && CodeUnit <= 0xDBFFu
				&& (Index + 1) < End)
			{
				const uint32 Low = static_cast<uint32>(Data[Index + 1]);
				if (Low >= 0xDC00u && Low <= 0xDFFFu)
				{
					ByteCount += 4;
					++Index;
					continue;
				}
				ByteCount += 3;
			}
			else
			{
				ByteCount += 3;
			}
		}
		return ByteCount;
	}

	FAngelscriptSourceProvenanceAnchor MakeAuthoredAnchor(
		const FAngelscriptPreprocessor::FFile& File,
		const int32 SourceOffset,
		const int32 SourceLength)
	{
		FAngelscriptSourceProvenanceAnchor Anchor;
		if (SourceOffset < 0 || SourceLength <= 0
			|| SourceOffset > File.RawCode.Len()
			|| SourceLength > File.RawCode.Len() - SourceOffset)
		{
			return Anchor;
		}

		Anchor.Section = SourceSectionName(File);
		const TCHAR* RawData = File.RawCode.GetCharArray().GetData();

		uint32 PrefixUtf8Bytes = 0;
		Anchor.Row = 1;
		Anchor.Column = 1;
		for (int32 Index = 0; Index < SourceOffset; ++Index)
		{
			const uint32 CodeUnit = static_cast<uint32>(RawData[Index]);
			if (CodeUnit == static_cast<uint32>(TEXT('\n')))
			{
				++Anchor.Row;
				Anchor.Column = 1;
				PrefixUtf8Bytes += 1;
			}
			else
			{
				++Anchor.Column;
				if (CodeUnit <= 0x7Fu)
				{
					PrefixUtf8Bytes += 1;
				}
				else if (CodeUnit <= 0x7FFu)
				{
					PrefixUtf8Bytes += 2;
				}
				else if (CodeUnit >= 0xD800u && CodeUnit <= 0xDBFFu
					&& (Index + 1) < SourceOffset)
				{
					const uint32 Low = static_cast<uint32>(RawData[Index + 1]);
					if (Low >= 0xDC00u && Low <= 0xDFFFu)
					{
						PrefixUtf8Bytes += 4;
						++Anchor.Column;
						++Index;
						continue;
					}
					PrefixUtf8Bytes += 3;
				}
				else
				{
					PrefixUtf8Bytes += 3;
				}
			}
		}

		Anchor.SourceOffset = PrefixUtf8Bytes;
		Anchor.SourceLength = CountUtf8BytesForTCharRange(RawData, SourceOffset, SourceLength);
		return Anchor;
	}

	void AddGeneratedRange(
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges,
		const int32 Start,
		const int32 Length,
		const EAngelscriptGeneratedSourceKind Kind,
		const FString& GeneratorName,
		const FAngelscriptSourceProvenanceAnchor* const AuthoredAnchor = nullptr)
	{
		if (Start < 0 || Length <= 0)
		{
			return;
		}
		FAngelscriptProcessedSourceProvenanceRange& Range =
			Ranges.Emplace_GetRef();
		Range.ProcessedCodeUnitOffset = Start;
		Range.ProcessedCodeUnitLength = Length;
		Range.bHasGeneratedOrigin = true;
		Range.GeneratedKind = Kind;
		Range.GeneratorName = GeneratorName;
		if (AuthoredAnchor != nullptr && !AuthoredAnchor->Section.IsEmpty()
			&& AuthoredAnchor->SourceLength != 0)
		{
			Range.bHasGeneratedAuthoredAnchor = true;
			Range.GeneratedAuthoredAnchor = *AuthoredAnchor;
		}
	}

	int32 RemapBoundary(
		const int32 Position,
		const bool bEndBoundary,
		const TArray<FProcessedSourceEdit>& Edits)
	{
		int32 Delta = 0;
		for (const FProcessedSourceEdit& Edit : Edits)
		{
			if (Position < Edit.OldStart)
			{
				return Position + Delta;
			}
			if (Position == Edit.OldStart)
			{
				return Edit.NewStart;
			}
			if (Position < Edit.OldEnd)
			{
				return bEndBoundary ? Edit.NewEnd : Edit.NewStart;
			}
			if (Position == Edit.OldEnd)
			{
				return Edit.NewEnd;
			}
			Delta += (Edit.NewEnd - Edit.NewStart)
				- (Edit.OldEnd - Edit.OldStart);
		}
		return Position + Delta;
	}

	void RemapProvenanceRanges(
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges,
		const TArray<FProcessedSourceEdit>& Edits)
	{
		if (Edits.IsEmpty())
		{
			return;
		}
		for (FAngelscriptProcessedSourceProvenanceRange& Range : Ranges)
		{
			const int32 OldStart = Range.ProcessedCodeUnitOffset;
			const int32 OldEnd = OldStart + Range.ProcessedCodeUnitLength;
			const int32 NewStart = RemapBoundary(OldStart, false, Edits);
			const int32 NewEnd = RemapBoundary(OldEnd, true, Edits);
			Range.ProcessedCodeUnitOffset = NewStart;
			Range.ProcessedCodeUnitLength = FMath::Max(0, NewEnd - NewStart);
		}
		Ranges.RemoveAll([](const FAngelscriptProcessedSourceProvenanceRange& Range)
		{
			return Range.ProcessedCodeUnitLength <= 0;
		});
		Ranges.Sort([](
			const FAngelscriptProcessedSourceProvenanceRange& Left,
			const FAngelscriptProcessedSourceProvenanceRange& Right)
		{
			return Left.ProcessedCodeUnitOffset < Right.ProcessedCodeUnitOffset;
		});
	}

	void RemapProvenanceAfterProcessedCodeRewrite(
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges,
		const FString& OldCode,
		const FString& NewCode)
	{
		if (Ranges.IsEmpty() || OldCode.Equals(NewCode, ESearchCase::CaseSensitive))
		{
			return;
		}

		const int32 OldLen = OldCode.Len();
		const int32 NewLen = NewCode.Len();
		int32 Prefix = 0;
		const int32 MaxPrefix = FMath::Min(OldLen, NewLen);
		while (Prefix < MaxPrefix && OldCode[Prefix] == NewCode[Prefix])
		{
			++Prefix;
		}

		int32 OldSuffix = OldLen;
		int32 NewSuffix = NewLen;
		while (OldSuffix > Prefix && NewSuffix > Prefix
			&& OldCode[OldSuffix - 1] == NewCode[NewSuffix - 1])
		{
			--OldSuffix;
			--NewSuffix;
		}

		TArray<FProcessedSourceEdit> Edits;
		Edits.Add({Prefix, OldSuffix, Prefix, NewSuffix});
		RemapProvenanceRanges(Ranges, Edits);
		Ranges.RemoveAll([&NewCode](
			const FAngelscriptProcessedSourceProvenanceRange& Range)
		{
			return Range.ProcessedCodeUnitOffset < 0
				|| Range.ProcessedCodeUnitLength <= 0
				|| Range.ProcessedCodeUnitOffset > NewCode.Len()
				|| Range.ProcessedCodeUnitLength
					> NewCode.Len() - Range.ProcessedCodeUnitOffset;
		});
	}

	void BroadcastPreprocessorCompilationEvent(
		EAngelscriptCompilationEventType EventType,
		FName Phase,
		const FAngelscriptPreprocessor& Preprocessor)
	{
		if (!FAngelscriptCompilationEvents::HasListeners())
		{
			return;
		}

		const FAngelscriptPreprocessorSummary Summary = Preprocessor.GetSummary();

		FAngelscriptCompilationEvent Event;
		Event.Type = EventType;
		Event.Phase = Phase;
		Event.bSucceeded = Summary.bSucceeded;
		Event.bFailed = Summary.bHasError;
		Event.FileCount = Summary.FileCount;
		Event.ModuleCount = Summary.ModuleCount;
		Event.ImportCount = Summary.ImportCount;
		Event.ClassCount = Summary.ClassCount + Summary.StructCount;
		Event.FunctionCount = Summary.FunctionCount;
		Event.ModuleNames = Summary.ModuleNames;
		Event.FileNames.Reserve(Summary.Files.Num());
		for (const FAngelscriptPreprocessorFileSummary& FileSummary : Summary.Files)
		{
			Event.FileNames.AddUnique(FileSummary.RelativeFilename);
		}
		Event.PreprocessorSummary = Summary;

		FAngelscriptCompilationEvents::Broadcast(Event);
	}
}

FAngelscriptPreprocessorContext FAngelscriptPreprocessorContext::CreateFromEngine(FAngelscriptEngine& InEngine)
{
	FAngelscriptPreprocessorContext Context;
	const bool bUseEditor = InEngine.bUseEditorScripts;
	Context.PreprocessorFlags.Add(TEXT("EDITOR"), bUseEditor);
	Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), WITH_EDITORONLY_DATA && ((!IsRunningGame() && !IsRunningDedicatedServer()) || bUseEditor));
	Context.PreprocessorFlags.Add(TEXT("COOK_COMMANDLET"), IsRunningCookCommandlet());
	Context.PreprocessorFlags.Add(TEXT("RELEASE"), UE_BUILD_SHIPPING || UE_BUILD_TEST);
	Context.PreprocessorFlags.Add(TEXT("TEST"), !UE_BUILD_SHIPPING);
#if !UE_BUILD_SHIPPING
	Context.PreprocessorFlags.Add(TEXT("WITH_ENGINE_NATIVE_API"), GAngelscriptHasLoadedEngineNativeBindingTables());
#else
	Context.PreprocessorFlags.Add(TEXT("WITH_ENGINE_NATIVE_API"), false);
#endif
	Context.PreprocessorFlags.Add(TEXT("WITH_SERVER_CODE"), WITH_SERVER_CODE);

	const UAngelscriptSettings* AngelscriptSettings = InEngine.ConfigSettings != nullptr
		? InEngine.ConfigSettings
		: GetDefault<UAngelscriptSettings>();

	for (const FString& Flag : AngelscriptSettings->PreprocessorFlags)
	{
		Context.PreprocessorFlags.Add(Flag, true);
	}

	Context.bDefaultFunctionBlueprintCallable = AngelscriptSettings->bDefaultFunctionBlueprintCallable;
	Context.DefaultPropertyEditSpecifier = AngelscriptSettings->DefaultPropertyEditSpecifier;
	Context.DefaultPropertyEditSpecifierForStructs = AngelscriptSettings->DefaultPropertyEditSpecifierForStructs;
	Context.DefaultPropertyBlueprintSpecifier = AngelscriptSettings->DefaultPropertyBlueprintSpecifier;
	Context.StaticClassDeprecation = AngelscriptSettings->StaticClassDeprecation;
	Context.bScriptFloatIsFloat64 = AngelscriptSettings->bScriptFloatIsFloat64;

	if (InEngine.bOverrideTargetPreprocessorFlags)
	{
		Context.PreprocessorFlags.Add(TEXT("EDITOR"), InEngine.bTargetEditor);
		Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), InEngine.bTargetEditorOnlyData);
	}

	Context.TypeDatabase = InEngine.GetTypeDatabase();
	Context.ClassLookup = [&InEngine](const FString& ClassName, TSharedPtr<FAngelscriptModuleDesc>* OutModule)
	{
		return InEngine.GetClass(ClassName, OutModule);
	};
	Context.DiagnosticSink = [&InEngine](const FString& Filename, const FAngelscriptEngine::FDiagnostic& Diagnostic)
	{
		InEngine.ScriptCompileError(Filename, Diagnostic);
	};
	return Context;
}

FAngelscriptPreprocessorContext FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext()
{
	FAngelscriptPreprocessorContext Context;
	Context.PreprocessorFlags.Add(TEXT("EDITOR"), FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext());
	Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), WITH_EDITORONLY_DATA && ((!IsRunningGame() && !IsRunningDedicatedServer()) || FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext()));
	Context.PreprocessorFlags.Add(TEXT("COOK_COMMANDLET"), IsRunningCookCommandlet());
	Context.PreprocessorFlags.Add(TEXT("RELEASE"), UE_BUILD_SHIPPING || UE_BUILD_TEST);
	Context.PreprocessorFlags.Add(TEXT("TEST"), !UE_BUILD_SHIPPING);
#if !UE_BUILD_SHIPPING
	Context.PreprocessorFlags.Add(TEXT("WITH_ENGINE_NATIVE_API"), GAngelscriptHasLoadedEngineNativeBindingTables());
#else
	Context.PreprocessorFlags.Add(TEXT("WITH_ENGINE_NATIVE_API"), false);
#endif
	Context.PreprocessorFlags.Add(TEXT("WITH_SERVER_CODE"), WITH_SERVER_CODE);

	const UAngelscriptSettings* AngelscriptSettings = GetDefault<UAngelscriptSettings>();
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		if (CurrentEngine->ConfigSettings != nullptr)
		{
			AngelscriptSettings = CurrentEngine->ConfigSettings;
		}
	}

	for (auto& Flag : AngelscriptSettings->PreprocessorFlags)
	{
		Context.PreprocessorFlags.Add(Flag, true);
	}

	Context.bDefaultFunctionBlueprintCallable = AngelscriptSettings->bDefaultFunctionBlueprintCallable;
	Context.DefaultPropertyEditSpecifier = AngelscriptSettings->DefaultPropertyEditSpecifier;
	Context.DefaultPropertyEditSpecifierForStructs = AngelscriptSettings->DefaultPropertyEditSpecifierForStructs;
	Context.DefaultPropertyBlueprintSpecifier = AngelscriptSettings->DefaultPropertyBlueprintSpecifier;
	Context.StaticClassDeprecation = AngelscriptSettings->StaticClassDeprecation;
	Context.bScriptFloatIsFloat64 = AngelscriptSettings->bScriptFloatIsFloat64;

#if WITH_EDITOR
	if (FAngelscriptEngine::IsSimulatingCookedForCurrentContext())
	{
		Context.PreprocessorFlags.Add(TEXT("EDITOR"), false);
		Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), false);
		Context.PreprocessorFlags.Add(TEXT("RELEASE"), true);
		Context.PreprocessorFlags.Add(TEXT("TEST"), false);
	}

	if (FAngelscriptEngine::IsForcingPreprocessEditorCodeForCurrentContext())
	{
		Context.PreprocessorFlags.Add(TEXT("EDITOR"), true);
		Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), true);
	}
#endif

	if (FAngelscriptEngine* CurrentEngine =
		FAngelscriptEngine::TryGetCurrentEngine();
		CurrentEngine != nullptr
		&& CurrentEngine->bOverrideTargetPreprocessorFlags)
	{
		Context.PreprocessorFlags.Add(
			TEXT("EDITOR"), CurrentEngine->bTargetEditor);
		Context.PreprocessorFlags.Add(
			TEXT("EDITORONLY_DATA"), CurrentEngine->bTargetEditorOnlyData);
		Context.PreprocessorFlags.Add(
			TEXT("RELEASE"), CurrentEngine->bTargetRelease);
		Context.PreprocessorFlags.Add(
			TEXT("TEST"), CurrentEngine->bTargetTest);
	}

	return Context;
}

FAngelscriptPreprocessor::FAngelscriptPreprocessor()
	: FAngelscriptPreprocessor(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext())
{
}

FAngelscriptPreprocessor::FAngelscriptPreprocessor(const FAngelscriptPreprocessorContext& InContext)
{
	PreprocessorFlags = InContext.PreprocessorFlags;
	bDefaultFunctionBlueprintCallable = InContext.bDefaultFunctionBlueprintCallable;
	DefaultPropertyEditSpecifier = InContext.DefaultPropertyEditSpecifier;
	DefaultPropertyEditSpecifierForStructs = InContext.DefaultPropertyEditSpecifierForStructs;
	DefaultPropertyBlueprintSpecifier = InContext.DefaultPropertyBlueprintSpecifier;
	StaticClassDeprecation = InContext.StaticClassDeprecation;
	bScriptFloatIsFloat64 = InContext.bScriptFloatIsFloat64;
	TypeDatabase = InContext.TypeDatabase;
	ClassLookup = InContext.ClassLookup;
	DiagnosticSink = InContext.DiagnosticSink;
	StaticNameInterner = InContext.StaticNameInterner;
	ThreadingOptions = InContext.ThreadingOptions;
}

bool FAngelscriptPreprocessor::ShouldUseParallelPreprocess() const
{
	return Files.Num() >= MinParallelPreprocessFiles
		&& FAngelscriptThreadingPolicy::ShouldParallelPreprocess(ThreadingOptions.GetPtrOrNull());
}

TArray<TSharedRef<FAngelscriptModuleDesc>> FAngelscriptPreprocessor::GetModulesToCompile()
{
	ensureMsgf(bIsPreprocessed, TEXT("Must preprocess before retrieving modules."));

	TArray<TSharedRef<FAngelscriptModuleDesc>> OutArray;
	for (auto& File : Files)
		OutArray.AddUnique(File.Module.ToSharedRef());

	return OutArray;
}

FAngelscriptPreprocessorSummary FAngelscriptPreprocessor::GetSummary() const
{
	FAngelscriptPreprocessorSummary Summary;
	Summary.Stage = CurrentSummaryStage;
	Summary.bHasError = bHasError;
	Summary.bSucceeded = bIsPreprocessed && !bHasError;
	Summary.FileCount = Files.Num();

	for (const FFile& File : Files)
	{
		FAngelscriptPreprocessorFileSummary& FileSummary = Summary.Files.AddDefaulted_GetRef();
		FileSummary.VirtualPath = File.VirtualPath;
		FileSummary.RelativeFilename = File.RelativeFilename;
		FileSummary.AbsoluteFilename = File.AbsoluteFilename;
		FileSummary.RawCodeCharacterCount = File.RawCode.Len();
		FileSummary.ChunkCount = File.ChunkedCode.Num();
		FileSummary.ImportCount = 0;
		FileSummary.DelegateCount = File.Delegates.Num();
		FileSummary.GeneratedCodeSectionCount = File.GeneratedCode.Num();
		FileSummary.ProcessedCodeCharacterCount = File.ProcessedCode.Len();
		if (FileSummary.ProcessedCodeCharacterCount == 0 && File.Module.IsValid() && !File.Module->Code.IsEmpty())
		{
			for (const FAngelscriptModuleDesc::FCodeSection& Section : File.Module->Code)
			{
				if (Section.VirtualPath == File.VirtualPath && Section.RelativeFilename == File.RelativeFilename)
				{
					FileSummary.ProcessedCodeCharacterCount = Section.Code.Len();
					break;
				}
			}
		}

		for (const FGeneratedCode& GeneratedCode : File.GeneratedCode)
		{
			FileSummary.GeneratedCodeCharacterCount += GeneratedCode.Code.Len();
		}

		Summary.ChunkCount += FileSummary.ChunkCount;
		Summary.ImportCount += FileSummary.ImportCount;
		Summary.GeneratedCodeSectionCount += FileSummary.GeneratedCodeSectionCount;
		Summary.GeneratedCodeCharacterCount += FileSummary.GeneratedCodeCharacterCount;
		Summary.ProcessedCodeCharacterCount += FileSummary.ProcessedCodeCharacterCount;

		if (File.Module.IsValid())
		{
			FileSummary.ModuleName = File.Module->ModuleName;
			Summary.ModuleNames.AddUnique(File.Module->ModuleName);

			for (const FString& ImportedModuleName : File.Module->ImportedModules)
			{
				FileSummary.ImportedModuleNames.AddUnique(ImportedModuleName);
				Summary.ImportedModuleNames.AddUnique(ImportedModuleName);
			}

			for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : File.Module->Classes)
			{
				FileSummary.ClassNames.AddUnique(ClassDesc->ClassName);
				Summary.ClassNames.AddUnique(ClassDesc->ClassName);

				if (ClassDesc->bIsStruct)
				{
					++FileSummary.StructCount;
					++Summary.StructCount;
				}
				else
				{
					++FileSummary.ClassCount;
					++Summary.ClassCount;
				}

				for (const TSharedRef<FAngelscriptFunctionDesc>& FunctionDesc : ClassDesc->Methods)
				{
					FileSummary.FunctionNames.AddUnique(FunctionDesc->FunctionName);
					Summary.FunctionNames.AddUnique(FunctionDesc->FunctionName);
					++FileSummary.FunctionCount;
					++Summary.FunctionCount;
				}

				for (const TSharedRef<FAngelscriptPropertyDesc>& PropertyDesc : ClassDesc->Properties)
				{
					FileSummary.PropertyNames.AddUnique(PropertyDesc->PropertyName);
					Summary.PropertyNames.AddUnique(PropertyDesc->PropertyName);
					++FileSummary.PropertyCount;
					++Summary.PropertyCount;
				}
			}

			for (const TSharedRef<FAngelscriptEnumDesc>& EnumDesc : File.Module->Enums)
			{
				FileSummary.EnumNames.AddUnique(EnumDesc->EnumName);
				Summary.EnumNames.AddUnique(EnumDesc->EnumName);
				++FileSummary.EnumCount;
				++Summary.EnumCount;
			}

			for (const TSharedRef<FAngelscriptDelegateDesc>& DelegateDesc : File.Module->Delegates)
			{
				FileSummary.DelegateNames.AddUnique(DelegateDesc->DelegateName);
				Summary.DelegateNames.AddUnique(DelegateDesc->DelegateName);
				++FileSummary.DelegateCount;
				++Summary.DelegateCount;
			}
		}
	}

	Summary.ModuleCount = Summary.ModuleNames.Num();
	return Summary;
}

FString FAngelscriptPreprocessor::FilenameToModuleName(const FString& Filename)
{
	FString NormalizedFilename = Filename.Replace(TEXT("\\"), TEXT("/"));
	NormalizedFilename.RemoveFromEnd(TEXT(".as"));
	return NormalizedFilename.Replace(TEXT("/"), TEXT("."));
}

void FAngelscriptPreprocessor::AddFile(const FString& RelativeFilename, const FString& AbsoluteFilename, bool bLoadAsynchronous, bool bTreatAsDeleted)
{
	AddSource(FAngelscriptSource::FromGameFile(RelativeFilename, AbsoluteFilename), bLoadAsynchronous, bTreatAsDeleted);
}

void FAngelscriptPreprocessor::SetSourceProvider(IAngelscriptSourceProvider* InSourceProvider)
{
	SourceProvider = InSourceProvider;
}

void FAngelscriptPreprocessor::AddSource(const FAngelscriptSource& Source, bool bLoadAsynchronous, bool bTreatAsDeleted)
{
	if (!ensureMsgf(!bIsPreprocessed, TEXT("Cannot add files after preprocessing is done.")))
		return;

	if (!Source.VirtualPath.IsValid())
	{
		bHasError = true;
		UE_LOG(Angelscript, Error, TEXT("Invalid Angelscript source descriptor: virtual path is missing or invalid."));
		return;
	}

	FFile& File = Files.AddDefaulted_GetRef();

	TSharedRef<FAngelscriptModuleDesc> Module = MakeShared<FAngelscriptModuleDesc>();
	Module->ModuleName = Source.ModuleName.IsEmpty()
		? FilenameToModuleName(Source.RelativeFilename)
		: Source.ModuleName;

	File.Module = Module;
	File.VirtualPath = Source.VirtualPath.ToString();
	File.AbsoluteFilename = Source.AbsoluteFilename;
	File.RelativeFilename = Source.RelativeFilename;

	if (bTreatAsDeleted)
	{
		File.RawCode.Reset();
		File.RawCodeUtf8.Reset();
		File.bHasRawCodeUtf8 = true;
	}
	else if (Source.bHasSourceText)
	{
		File.RawCodeUtf8 = Source.GetSourceText();
		File.bHasRawCodeUtf8 = true;
	}
	else if (bLoadAsynchronous)
	{
		File.bLoadAsynchronous = true;
		bLoadingAnyFilesAsynchronous = true;
	}
	else
	{
		IAngelscriptSourceProvider* EffectiveSourceProvider = SourceProvider;
		FAngelscriptDiskSourceProvider DefaultSourceProvider;
		if (EffectiveSourceProvider == nullptr)
		{
			EffectiveSourceProvider = &DefaultSourceProvider;
		}

		bool bLoaded = false;

		int32 Tries = 0;
		for (; Tries < 6; ++Tries)
		{
			if (EffectiveSourceProvider->LoadSourceUtf8(Source, File.RawCodeUtf8))
			{
				bLoaded = true;
				break;
			}

			if (Tries >= 4)
				FPlatformProcess::Sleep(0.2f);
			else if (Tries >= 3)
				FPlatformProcess::Sleep(0.1f);
			else if (Tries >= 2)
				FPlatformProcess::Sleep(0.01f);
		}

		if (!bLoaded)
		{
			File.RawCodeUtf8.Reset();
			UE_LOG(Angelscript, Warning, TEXT("Unable to open script file %s after several retries. Treating file as deleted."), *File.AbsoluteFilename);
		}
		File.bHasRawCodeUtf8 = true;
	}

}

void FAngelscriptPreprocessor::PerformAsynchronousLoads()
{
	FAngelscriptScopeTimer ReadTimer(TEXT("asynchronous load script files from disk"));
	for (FFile& File : Files)
	{
		if (!File.bLoadAsynchronous)
			continue;

		auto* AsyncReadHandle = FPlatformFileManager::Get().GetPlatformFile().OpenAsyncRead(*File.AbsoluteFilename);
		File.AsyncReadHandle = AsyncReadHandle;
		if (AsyncReadHandle == nullptr)
		{
			File.RawCodeUtf8.Reset();
			File.bHasRawCodeUtf8 = true;
			FPlatformMisc::MemoryBarrier();
			File.bLoadAsynchronous = false;
			continue;
		}

		FAsyncFileCallBack SizeCallback = [&File, AsyncReadHandle](bool bCancelled, IAsyncReadRequest* Request)
		{
			if (bCancelled || Request == nullptr || Request->GetSizeResults() <= 0)
			{
				File.RawCodeUtf8.Reset();
				File.bHasRawCodeUtf8 = true;

				FPlatformMisc::MemoryBarrier();
				File.bLoadAsynchronous = false;
			}
			else
			{
				int64 AsyncFileSize = Request->GetSizeResults();
				FAsyncFileCallBack ReadCallback = [&File, AsyncFileSize](bool bCancelled, IAsyncReadRequest* Request)
				{
					if (!bCancelled && Request != nullptr)
					{
						uint8* Buffer = Request->GetReadResults();
						if (Buffer != nullptr)
						{
							File.RawCodeUtf8 = FAngelscriptSource::DecodeBytesToUtf8(
								TConstArrayView<uint8>(Buffer, static_cast<int32>(AsyncFileSize)));
							FMemory::Free(Buffer);
						}
						else
						{
							File.RawCodeUtf8.Reset();
						}
					}
					else
					{
						File.RawCodeUtf8.Reset();
					}
					File.bHasRawCodeUtf8 = true;

					FPlatformMisc::MemoryBarrier();
					File.bLoadAsynchronous = false;
				};

				File.AsyncReadRequest = AsyncReadHandle->ReadRequest(
					0, AsyncFileSize,
					EAsyncIOPriorityAndFlags::AIOP_High,
					&ReadCallback
				);
				if (File.AsyncReadRequest == nullptr)
				{
					File.RawCodeUtf8.Reset();
					File.bHasRawCodeUtf8 = true;
					FPlatformMisc::MemoryBarrier();
					File.bLoadAsynchronous = false;
				}
			}
		};

		File.AsyncSizeRequest = AsyncReadHandle->SizeRequest(&SizeCallback);
		if (File.AsyncSizeRequest == nullptr)
		{
			File.RawCodeUtf8.Reset();
			File.bHasRawCodeUtf8 = true;
			FPlatformMisc::MemoryBarrier();
			File.bLoadAsynchronous = false;
		}
	}

	bool bHasPendingAsyncLoads = true;
	while (bHasPendingAsyncLoads)
	{
		bHasPendingAsyncLoads = false;
		FPlatformMisc::MemoryBarrier();
		for (FFile& File : Files)
		{
			if (File.bLoadAsynchronous)
			{
				bHasPendingAsyncLoads = true;
				break;
			}
		}

		if (bHasPendingAsyncLoads)
			FPlatformProcess::Sleep(0.001f);
	}

	for (FFile& File : Files)
	{
		delete File.AsyncReadRequest;
		File.AsyncReadRequest = nullptr;

		delete File.AsyncSizeRequest;
		File.AsyncSizeRequest = nullptr;

		delete File.AsyncReadHandle;
		File.AsyncReadHandle = nullptr;
		File.bLoadAsynchronous = false;
	}

	bLoadingAnyFilesAsynchronous = false;
}

bool FAngelscriptPreprocessor::Preprocess()
{
	LLM_SCOPE_BYTAG(Angelscript);
	FScopedSlowTask SlowTask(1.f, FText::FromString("Script Preprocessing"));
	SlowTask.EnterProgressFrame(1.f);

	FAngelscriptScopeTimer Timer(TEXT("preprocessing"));
	if (!ensureMsgf(!bIsPreprocessed, TEXT("Can only preprocess once.")))
		return false;
	bIsPreprocessed = true;

	// Do asynchronous loads if we queued them
	if (bLoadingAnyFilesAsynchronous)
		PerformAsynchronousLoads();

	const bool bUseParallel = ShouldUseParallelPreprocess();
	bLastPreprocessUsedParallel = bUseParallel;

	auto RunPerFileStage = [this, bUseParallel](auto&& Fn)
	{
		bDeferDiagnosticsAndStaticNames = true;
		ON_SCOPE_EXIT { bDeferDiagnosticsAndStaticNames = false; };
		if (bUseParallel)
		{
			ParallelFor(Files.Num(), [this, &Fn](int32 FileIndex)
			{
				Fn(Files[FileIndex]);
			});
		}
		else
		{
			for (int32 FileIndex = 0; FileIndex < Files.Num(); ++FileIndex)
			{
				Fn(Files[FileIndex]);
			}
		}
	};

	// Stage 1 (Parallel): SourceTextHash + ParseIntoChunks
	RunPerFileStage([this](FFile& File)
	{
		File.SourceTextHash = File.bHasRawCodeUtf8
			? BuildAngelscriptSourceTextHashUtf8(FUtf8StringView(File.RawCodeUtf8))
			: BuildAngelscriptSourceTextHash(File.RawCode);
		ParseIntoChunks(File);
	});

	// Sync 1 (Serial): Deterministic static-name interning + FileIndex-ordered diagnostic flush
	ResolveDeferredStaticNames();
	FlushPendingDiagnostics();
	if (bHasError)
		return false;

	// Stage 2a (Parallel): Per-file DetectClasses + DetectEnum extraction
	RunPerFileStage([this](FFile& File)
	{
		DetectClasses(File);
	});

	// Sync 2 (Serial): Cross-file duplicate class check, PreprocessingClasses registration, StaticClassHelper generation
	for (FFile& File : Files)
		FinalizeDetectedClasses(File);
	FlushPendingDiagnostics();
	if (bHasError)
		return false;

	// Stage 3 (Serial): Cross-file inheritance & struct analysis
	for (FFile& File : Files)
		AnalyzeClasses(File);

	// Stage 4 (Parallel): Per-file macro lowering
	RunPerFileStage([this](FFile& File)
	{
		ProcessMacros(File);
	});

	// Sync 3 (Serial): Register deferred StaticsClass, intern deferred static names, flush diagnostics, run hooks
	for (FFile& File : Files)
	{
		if (File.StaticsClass.IsValid())
		{
			PreprocessingClasses.Add(File.StaticsClass->ClassName, File.StaticsClass);
		}
	}
	ResolveDeferredStaticNames();
	FlushPendingDiagnostics();

	CurrentSummaryStage = EAngelscriptPreprocessorSummaryStage::ProcessChunks;
	AngelscriptPreprocessor_Private::BroadcastPreprocessorCompilationEvent(
		EAngelscriptCompilationEventType::PreprocessProcessChunks,
		TEXT("Preprocess.ProcessChunks"),
		*this);
	OnProcessChunks.Broadcast(*this);

	// Stage 5a (Parallel): Process any class default statements
	RunPerFileStage([this](FFile& File)
	{
		for (FChunk& Chunk : File.ChunkedCode)
		{
			ProcessDefaults(File, Chunk);
		}
	});
	FlushPendingDiagnostics();

	// Fail closed after macro/default processing so callers don't receive
	// partially generated code sections for invalid reflected declarations.
	if (bHasError)
		return false;

	// Stage 5b (Parallel): CondenseFromChunks + PostProcessRangeBasedFor + RejectRetiredLiteralAssets
	RunPerFileStage([this](FFile& File)
	{
		CondenseFromChunks(File);
		PostProcessRangeBasedFor(File);
		RejectRetiredLiteralAssets(File);
	});
	FlushPendingDiagnostics();

	if (bHasError)
		return false;

	CurrentSummaryStage = EAngelscriptPreprocessorSummaryStage::PostProcessCode;
	AngelscriptPreprocessor_Private::BroadcastPreprocessorCompilationEvent(
		EAngelscriptCompilationEventType::PreprocessPostProcessCode,
		TEXT("Preprocess.PostProcessCode"),
		*this);
	if (OnPostProcessCode.IsBound())
	{
		TArray<FString, TInlineAllocator<8>> ProcessedCodeBeforeHook;
		ProcessedCodeBeforeHook.Reserve(Files.Num());
		for (const FFile& File : Files)
		{
			ProcessedCodeBeforeHook.Add(File.ProcessedCode);
		}
		OnPostProcessCode.Broadcast(*this);
		for (int32 FileIndex = 0; FileIndex < Files.Num(); ++FileIndex)
		{
			AngelscriptPreprocessor_Private::RemapProvenanceAfterProcessedCodeRewrite(
				Files[FileIndex].ProcessedSourceProvenance,
				ProcessedCodeBeforeHook[FileIndex],
				Files[FileIndex].ProcessedCode);
		}
	}

	// Add the processed code into the module
	for (FFile& File : Files)
	{
		FAngelscriptModuleDesc::FCodeSection Section;
		Section.VirtualPath = File.VirtualPath;
		Section.RelativeFilename = File.RelativeFilename;
		Section.AbsoluteFilename = File.AbsoluteFilename;
		Section.SourceTextHash = File.SourceTextHash;
		Section.CodeHash = 0;

		if (File.ProcessedCode.Len() > 0)
		{
			Section.CodeHash = XXH64(&File.ProcessedCode[0], File.ProcessedCode.Len() * sizeof(TCHAR), 0);
			File.Module->CodeHash ^= Section.CodeHash;
		}

		// Pre-build owned UTF-8 source once so single-section Builder handoff is zero-copy.
		FUtf8String ProcessedUtf8;
		if (File.ProcessedCode.Len() > 0)
		{
			const FTCHARToUTF8 Converted(*File.ProcessedCode, File.ProcessedCode.Len());
			const bool bNeedsTrailingNewline = Converted.Length() > 0
				&& Converted.Get()[Converted.Length() - 1] != '\n';
			ProcessedUtf8.Reserve(Converted.Length() + (bNeedsTrailingNewline ? 1 : 0));
			if (Converted.Length() > 0)
			{
				ProcessedUtf8.AppendChars(
					reinterpret_cast<const UTF8CHAR*>(Converted.Get()),
					Converted.Length());
			}
			if (bNeedsTrailingNewline)
			{
				ProcessedUtf8.AppendChar(UTF8CHAR('\n'));
			}
		}
		Section.PrebuiltUtf8Source = MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(
			File.Module->ModuleName,
			MoveTemp(ProcessedUtf8));
		Section.Code = MoveTemp(File.ProcessedCode);
		Section.SourceProvenance = MoveTemp(File.ProcessedSourceProvenance);

		File.Module->Code.Emplace(MoveTemp(Section));
	}

	CurrentSummaryStage = EAngelscriptPreprocessorSummaryStage::Completed;
	return !bHasError;
}

void FAngelscriptPreprocessor::ParseIntoChunks(FFile& File)
{
	UE::Angelscript::Frontend::FAngelscriptUnrealDirectivePassResult DirectiveResult = File.bHasRawCodeUtf8
		? UE::Angelscript::Frontend::RunUnrealDirectivePassUtf8(
			MoveTemp(File.RawCodeUtf8),
			AngelscriptPreprocessor_Private::SourceSectionName(File),
			PreprocessorFlags)
		: UE::Angelscript::Frontend::RunUnrealDirectivePass(
			File.RawCode,
			AngelscriptPreprocessor_Private::SourceSectionName(File),
			PreprocessorFlags);
	File.bHasRawCodeUtf8 = false;
	for (const UE::Angelscript::Frontend::FAngelscriptUnrealDirectiveDiagnostic& Diag : DirectiveResult.Diagnostics)
	{
		if (Diag.bIsError)
		{
			LineError(File, Diag.LineNumber, Diag.Message);
			RecordFileError(File);
		}
		else
		{
			LineWarning(File, Diag.LineNumber, Diag.Message);
		}
	}
	File.RawCode = MoveTemp(DirectiveResult.ActiveCode);
#if WITH_EDITOR
	for (const UE::Angelscript::Frontend::FAngelscriptUnrealUsageRestriction& R : DirectiveResult.UsageRestrictions)
	{
		FAngelscriptModuleDesc::FUsageRestriction OutR;
		OutR.bIsAllow = R.bIsAllow;
		OutR.Pattern = R.Pattern;
		File.Module->UsageRestrictions.Add(MoveTemp(OutR));
	}
	for (const TPair<int32, int32>& Span : DirectiveResult.EditorOnlyBlockLines)
	{
		File.Module->EditorOnlyBlockLines.Add(TPair<int, int>(Span.Key, Span.Value));
	}
#endif

	// Parse out all the classes from the file into chunks
	int32 ChunkStart = 0;
	int32 ChunkEnd = 0;
	int32 ChunkLine = 0;
	EChunkType ChunkType = EChunkType::Global;
	int32 RawSize = File.RawCode.Len();
	FString ChunkComment;

	bool bInComment = false;
	bool bInLineComment = false;
	bool bInBlockComment = false;
	bool bInString = false;

	TArray<FMacro> PendingMacros;
	TArray<FStreamReplace> PendingReplaces;
	TArray<FDefaultsCode> PendingDefaults;

	int32 ClassStartPos = 0;

	FMacro ParsingMacro;
	bool bIsParsingMacro = false;

	FMacro PendingClassMacro;
	bool bHasClassMacro = false;

	int32 ScopeCount = 0;
	int32 ClassExitScope = 0;
	int32 BracketCount = 0;
	int32 MacroExitScope = -1;
	int32 PrevCommentStart = -1;
	int32 PrevCommentEnd = -1;
	int32 NameLiteralStart = -1;
	int32 FormatStringStart = -1;
	int32 LineNumber = 1;
	int32 EnumValueIndex = 0;

	TArray<FString> NamespaceStack;
	auto IsTopLevelScope = [&]() -> bool
	{
		return ScopeCount <= NamespaceStack.Num();
	};
	auto FindNextNamespaceToken = [&](int32 SearchPos) -> int32
	{
		int32 Pos = SearchPos;
		while (Pos < RawSize)
		{
			const TCHAR Char = File.RawCode[Pos];
			if (IsWhitespace(Char))
			{
				++Pos;
				continue;
			}

			if (Char == '/' && (Pos + 1) < RawSize)
			{
				const TCHAR NextChar = File.RawCode[Pos + 1];
				if (NextChar == '/')
				{
					Pos += 2;
					while (Pos < RawSize && File.RawCode[Pos] != '\n')
						++Pos;
					continue;
				}

				if (NextChar == '*')
				{
					Pos += 2;
					while ((Pos + 1) < RawSize && !(File.RawCode[Pos] == '*' && File.RawCode[Pos + 1] == '/'))
						++Pos;

					if ((Pos + 1) < RawSize)
						Pos += 2;
					else
						Pos = RawSize;
					continue;
				}
			}

			return Pos;
		}

		return INDEX_NONE;
	};

	auto IsStartOfIdentifier = [&]() -> bool
	{
		if (ChunkEnd == 0)
			return true;
		auto PrevChar = File.RawCode[ChunkEnd-1];
		if (PrevChar >= 'a' && PrevChar <= 'z')
			return false;
		if (PrevChar >= 'A' && PrevChar <= 'Z')
			return false;
		if (PrevChar >= '0' && PrevChar <= '1')
			return false;
		if (PrevChar == '_')
			return false;
		return true;
	};

	auto SubmitChunk = [&](bool bIncludeCurrentCharInChunk)
	{
		int SubmitEnd = ChunkEnd;
		if (bIncludeCurrentCharInChunk)
			SubmitEnd += 1;

		if (ChunkStart == SubmitEnd)
			return;

		int32 ChunkIndex = File.ChunkedCode.Add();
		FChunk& Chunk = File.ChunkedCode[ChunkIndex];

		Chunk.Type = ChunkType;
		Chunk.Content = File.RawCode.Mid(ChunkStart, SubmitEnd-ChunkStart);
		Chunk.FileLineNumber = ChunkLine;
		Chunk.ChunkStartPos = ChunkStart;
		Chunk.ChunkEndPos = SubmitEnd;

		if (NamespaceStack.Num() > 0)
		{
			Chunk.Namespace = TOptional<FString>(FString::Join(NamespaceStack, TEXT("::")));
		}
		else
		{
			Chunk.Namespace = TOptional<FString>();
		}

		Chunk.Comment = ChunkComment.TrimStartAndEnd();
		ChunkComment = TEXT("");

		if (bHasClassMacro && (ChunkType == EChunkType::Class || ChunkType == EChunkType::Struct || ChunkType == EChunkType::Enum))
		{
			Chunk.Macros.Add(PendingClassMacro);
			bHasClassMacro = false;
		}

		Chunk.Macros.Append(PendingMacros);
		for (auto& Macro : Chunk.Macros)
		{
			Macro.NameStartPos -= ChunkStart;
			Macro.NameEndPos -= ChunkStart;
			Macro.MacroStartPos -= ChunkStart;
			Macro.MacroEndPos -= ChunkStart;
		}
		PendingMacros.Empty();

		Chunk.Replacements.Append(PendingReplaces);
		PendingReplaces.Empty();

		Chunk.Defaults.Append(PendingDefaults);
		PendingDefaults.Empty();

		ChunkStart = SubmitEnd;
		if (ChunkType == EChunkType::Class || ChunkType == EChunkType::Struct)
			ClassStartPos = 0;

		EnumValueIndex = 0;
	};

	auto FinishMacro = [&]()
	{
		// Read arguments between brackets
		ParsingMacro.Arguments = File.RawCode.Mid(ParsingMacro.MacroStartPos + 10, ParsingMacro.MacroEndPos - ParsingMacro.MacroStartPos - 11);

		// Read backwards from end to get name, we are currently on the ; or ( that ends the variable/function name
		int32 EndOfWord = ChunkEnd-1;
		while (EndOfWord > 0 && (File.RawCode[EndOfWord] == ' ' || File.RawCode[EndOfWord] == '\t'))
			EndOfWord -= 1;
		int32 StartOfWord = EndOfWord;
		while (StartOfWord > 0 && File.RawCode[StartOfWord] != ' ' && File.RawCode[StartOfWord] != '\t')
			StartOfWord -= 1;

		ParsingMacro.NameStartPos = StartOfWord + 1;
		ParsingMacro.NameEndPos = EndOfWord + 1;
		ParsingMacro.Name = File.RawCode.Mid(StartOfWord+1, EndOfWord - StartOfWord);
		if (ParsingMacro.FileLineNumber == 0)
		{
			ParsingMacro.FileLineNumber = LineNumber;
		}

		// Read backwards to parse the type of the property if it is a property
		if (ParsingMacro.Type == EMacroType::Property)
		{
			int32 EndOfType = ParsingMacro.NameStartPos - 1;
			int32 StartOfType = EndOfType;
			while (StartOfType > 0 && File.RawCode[StartOfType] != '\n' && File.RawCode[StartOfType] != ')')
				StartOfType -= 1;

			ParsingMacro.SubjectType = File.RawCode.Mid(StartOfType+1, EndOfType - StartOfType).TrimStartAndEnd();
		}

		PendingMacros.Add(ParsingMacro);
		ParsingMacro = FMacro();
		bIsParsingMacro = false;
	};

	auto ParseEnumValue = [&]()
	{
		EnumValueIndex += 1;

		// Don't need to parse anything if we don't have a comment, since that's all we're using this for
		if (PrevCommentStart == -1)
			return;

		FMacro Macro;
		Macro.Type = EMacroType::EnumValue;
		Macro.Comment = File.RawCode.Mid(PrevCommentStart, PrevCommentEnd-PrevCommentStart);
		Macro.SubjectIndex = EnumValueIndex - 1;
		Macro.FileLineNumber = LineNumber;

		PrevCommentStart = -1;

		PendingMacros.Add(Macro);
	};

	while (ChunkEnd < RawSize)
	{
		int16 Char = File.RawCode[ChunkEnd];

		// Handle other preprocessor features
		switch (Char)
		{
		case 'c':
			//[UE++]: Skip class keyword detection inside enum chunks (handles "enum class" syntax)
			if (ChunkType == EChunkType::Enum)
				break;
			//[UE--]
			// Does this start a class?
			if ((RawSize - ChunkEnd) >= 6
				&& FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("class"), 5) == 0
				&& IsWhitespace(File.RawCode[ChunkEnd+5])
				&& IsTopLevelScope()
				&& !bInString
				&& !bInComment
				&& IsStartOfIdentifier())
			{
				SubmitChunk(false);

				// Record the comment that we should add to this chunk
				if (PrevCommentStart != -1)
				{
					ChunkComment = File.RawCode.Mid(PrevCommentStart, PrevCommentEnd-PrevCommentStart);
					PrevCommentStart = -1;
				}

				// Class chunk has started
				ClassStartPos = ChunkEnd;
				ChunkType = EChunkType::Class;
				ChunkLine = LineNumber;
				ClassExitScope = ScopeCount;
			}
		break;
		case 's':
			// Does this start a struct?
			if ((RawSize - ChunkEnd) >= 7
				&& FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("struct"), 6) == 0
				&& IsWhitespace(File.RawCode[ChunkEnd+6])
				&& IsTopLevelScope()
				&& !bInComment
				&& !bInString
				&& IsStartOfIdentifier())
			{
				SubmitChunk(false);

				// Record the comment that we should add to this chunk
				if (PrevCommentStart != -1)
				{
					ChunkComment = File.RawCode.Mid(PrevCommentStart, PrevCommentEnd-PrevCommentStart);
					PrevCommentStart = -1;
				}

				// Class chunk has started
				ClassStartPos = ChunkEnd;
				ChunkType = EChunkType::Struct;
				ChunkLine = LineNumber;
				ClassExitScope = ScopeCount;
			}
		break;
		case 'U':
			if ((RawSize - ChunkEnd) >= 10
				&& ((IsTopLevelScope() && ChunkType == EChunkType::Global)
					|| (ScopeCount == ClassExitScope + 1 && (ChunkType == EChunkType::Class || ChunkType == EChunkType::Struct || ChunkType == EChunkType::Enum)))
				&& !bInComment
				&& !bInString
				&& !bIsParsingMacro
				&& IsStartOfIdentifier())
			{
				if (FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("UPROPERTY("), 10) == 0
					&& (ChunkType == EChunkType::Class || ChunkType == EChunkType::Struct))
				{
					bIsParsingMacro = true;
					ParsingMacro.Type = EMacroType::Property;
				}
				else if (FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("UFUNCTION("), 10) == 0
					&& (ChunkType != EChunkType::Enum))
				{
					bIsParsingMacro = true;
					ParsingMacro.Type = EMacroType::Function;
				}
				else if (ChunkType == EChunkType::Enum
					&& FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("UMETA("), 6) == 0)
				{
					ParsingMacro.Type = EMacroType::EnumMeta;

					int32 CloseBracket = FindScopeCloseBracket(File.RawCode, ChunkEnd + 6 - 1);
					if (CloseBracket != -1)
					{
						ParsingMacro.MacroStartPos = ChunkEnd;
						ParsingMacro.MacroEndPos = CloseBracket + 1;
						ParsingMacro.FileLineNumber = LineNumber;
						ParsingMacro.Arguments = File.RawCode.Mid(ChunkEnd + 6, CloseBracket - ChunkEnd - 6);
						ParsingMacro.SubjectIndex = EnumValueIndex;
						PendingMacros.Add(ParsingMacro);

						ChunkEnd = CloseBracket;
					}

					ParsingMacro = FMacro();
					bIsParsingMacro = false;
				}
				else if (ChunkType == EChunkType::Global)
				{
					bool bIsClass = FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("UCLASS("), 7) == 0;
					bool bIsStruct = FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("USTRUCT("), 8) == 0;
					bool bIsEnum = FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("UENUM("), 6) == 0;

					if (bIsClass || bIsStruct)
					{
						// Immediately parse this macro, since we don't want to parse the name
						// following it.
						PendingClassMacro = FMacro();
						PendingClassMacro.Type = EMacroType::Class;

						int32 Offset = bIsClass ? 7 : 8;

						int32 CloseBracket = FindScopeCloseBracket(File.RawCode, ChunkEnd + Offset - 1);
						if (CloseBracket != -1)
						{
							PendingClassMacro.MacroStartPos = ChunkEnd;
							PendingClassMacro.MacroEndPos = CloseBracket + 1;
							PendingClassMacro.FileLineNumber = LineNumber;
							PendingClassMacro.Arguments = File.RawCode.Mid(ChunkEnd + Offset, CloseBracket - ChunkEnd - Offset);
							bHasClassMacro = true;

							ChunkEnd = CloseBracket;
						}

						bIsParsingMacro = false;
					}
					else if (bIsEnum)
					{
						// Immediately parse this macro, since we don't want to parse the name
						// following it.
						PendingClassMacro = FMacro();
						PendingClassMacro.Type = EMacroType::Enum;

						int32 CloseBracket = FindScopeCloseBracket(File.RawCode, ChunkEnd + 6 - 1);
						if (CloseBracket != -1)
						{
							PendingClassMacro.MacroStartPos = ChunkEnd;
							PendingClassMacro.MacroEndPos = CloseBracket + 1;
							PendingClassMacro.FileLineNumber = LineNumber;
							PendingClassMacro.Arguments = File.RawCode.Mid(ChunkEnd + 6, CloseBracket - ChunkEnd - 6);
							bHasClassMacro = true;

							ChunkEnd = CloseBracket;
						}

						bIsParsingMacro = false;
					}
				}

				if (bIsParsingMacro)
				{
					if (PrevCommentStart != -1)
					{
						ParsingMacro.Comment = File.RawCode.Mid(PrevCommentStart, PrevCommentEnd-PrevCommentStart).TrimStartAndEnd();
						PrevCommentStart = -1;
					}
					MacroExitScope = -1;
					ParsingMacro.MacroStartPos = ChunkEnd;
					ParsingMacro.FileLineNumber = LineNumber;

					if (ParsingMacro.Type == EMacroType::Property || ParsingMacro.Type == EMacroType::Function)
					{
						bool bMacroEditorOnly = false;
						bool bDisallowedCond = false;
						DirectiveResult.EvaluateMacroConditionals(ChunkEnd, ClassStartPos, bMacroEditorOnly, bDisallowedCond);
						if (bDisallowedCond)
						{
							LineError(File, LineNumber, TEXT("Cannot put a UPROPERTY or UFUNCTION inside preprocessor conditions other than EDITOR or flags declared in configuration."));
							RecordFileError(File);
						}
						if (bMacroEditorOnly)
						{
							ParsingMacro.bEditorOnly = true;
						}
					}
				}
			}
		break;
		case 'd':
			if (ChunkType == EChunkType::Class
				&& ScopeCount == ClassExitScope + 1
				&& !bInComment
				&& !bInString
				&& !bIsParsingMacro
				&& IsStartOfIdentifier())
			{
				if ((RawSize - ChunkEnd) >= 8
					&& FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("default"), 7) == 0
					&& IsWhitespace(File.RawCode[ChunkEnd + 7]))
				{
					FDefaultsCode Code;
					Code.StartPos = ChunkEnd - ChunkStart;
					PendingDefaults.Add(Code);
					break;
				}
			}
		case 'e':
			if (IsTopLevelScope()
				&& ChunkType == EChunkType::Global
				&& !bInComment
				&& !bInString
				&& IsStartOfIdentifier())
			{
				if ((RawSize - ChunkEnd) >= 5
					&& FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("enum"), 4) == 0
					&& IsWhitespace(File.RawCode[ChunkEnd + 4]))
				{
					SubmitChunk(false);

					// Record the comment that we should add to this chunk
					if (PrevCommentStart != -1)
					{
						ChunkComment = File.RawCode.Mid(PrevCommentStart, PrevCommentEnd-PrevCommentStart);
						PrevCommentStart = -1;
					}

					// Class chunk has started
					ChunkType = EChunkType::Enum;
					ChunkLine = LineNumber;
					ClassExitScope = ScopeCount;
				}
			}
		break;
		case ',':
			if (ChunkType == EChunkType::Enum
				&& !bInComment
				&& !bInString
				&& !bIsParsingMacro
				&& BracketCount == 0)
			{
				ParseEnumValue();
			}
		break;
		case 'n':
			// Name literals
			if ((RawSize - ChunkEnd) >= 3
				&& !bInComment
				&& !bInString
				&& IsStartOfIdentifier()
				&& File.RawCode[ChunkEnd+1] == '"')
			{
				NameLiteralStart = ChunkEnd;
			}
			else if ((RawSize - ChunkEnd) >= 10
				&& FCString::Strncmp(&File.RawCode[ChunkEnd], TEXT("namespace"), 9) == 0
				&& IsWhitespace(File.RawCode[ChunkEnd+9])
				&& IsTopLevelScope()
				&& !bInString
				&& !bInComment)
			{
				int32 NamespaceIdentifierStart = ChunkEnd + 10;
				while (NamespaceIdentifierStart < RawSize && IsWhitespace(File.RawCode[NamespaceIdentifierStart]))
					++NamespaceIdentifierStart;

				int32 NamespaceIdentifierEnd = NamespaceIdentifierStart;
				while (NamespaceIdentifierEnd < RawSize)
				{
					const TCHAR NamespaceChar = File.RawCode[NamespaceIdentifierEnd];
					if (IsWhitespace(NamespaceChar) || NamespaceChar == '/' || NamespaceChar == '{')
						break;
					++NamespaceIdentifierEnd;
				}

				const FString NamespaceName = File.RawCode.Mid(
					NamespaceIdentifierStart,
					NamespaceIdentifierEnd - NamespaceIdentifierStart).TrimStartAndEnd();
				const int32 NamespaceTokenPos = FindNextNamespaceToken(NamespaceIdentifierEnd);
				if (NamespaceName.IsEmpty()
					|| NamespaceTokenPos == INDEX_NONE
					|| File.RawCode[NamespaceTokenPos] != '{')
				{
					LineError(File, LineNumber, TEXT("Invalid namespace declaration, expected '{' after namespace name."));
					RecordFileError(File);
				}
				else
				{
					NamespaceStack.Add(NamespaceName);
				}
			}
		break;
		case 'f':
			// F-Strings
			if ((RawSize - ChunkEnd) >= 3
				&& !bInComment
				&& !bInString
				&& IsStartOfIdentifier()
				&& File.RawCode[ChunkEnd+1] == '"')
			{
				FormatStringStart = ChunkEnd;
			}
		break;
		case '(':
			if (bInString || bInComment)
				break;
			if (bIsParsingMacro)
			{
				if (MacroExitScope == -1)
					MacroExitScope = BracketCount;
				else if (MacroExitScope == BracketCount)
					FinishMacro();
			}
			BracketCount += 1;
		break;
		case ')':
			if (bInString || bInComment)
				break;
			BracketCount -= 1;
			if (BracketCount < 0)
				BracketCount = 0;
			if (bIsParsingMacro && MacroExitScope == BracketCount && ParsingMacro.MacroEndPos == -1)
				ParsingMacro.MacroEndPos = ChunkEnd + 1;
		break;
		case ';':
			if (bInString || bInComment)
				break;
			if (bIsParsingMacro && MacroExitScope == BracketCount)
				FinishMacro();
			PrevCommentStart = -1;
		break;
		case '=':
			if (bInString || bInComment)
				break;
			if (bIsParsingMacro && MacroExitScope == BracketCount)
				FinishMacro();
		break;
		case '{':
			if (bInString || bInComment)
				break;
			PrevCommentStart = -1;
			ScopeCount += 1;
		break;
		case '}':
			if (bInString || bInComment)
				break;
			if (ChunkType == EChunkType::Enum)
				ParseEnumValue();
			if (IsTopLevelScope() && NamespaceStack.Num() != 0)
				NamespaceStack.Pop();
			PrevCommentStart = -1;
			ScopeCount -= 1;
			if (ScopeCount < 0)
				ScopeCount = 0;
			if (ScopeCount == ClassExitScope
				&& (ChunkType == EChunkType::Class || ChunkType == EChunkType::Struct || ChunkType == EChunkType::Enum))
			{
				// Class chunk is now over, include the closing brace 
				SubmitChunk(true);
				ChunkLine = LineNumber;
				ChunkType = EChunkType::Global;
			}
		break;
		case '/':
			// Deal with comment starts
			if ((RawSize - ChunkEnd) >= 2 && !bInComment && !bInString)
			{
				int64 NextChar = File.RawCode[ChunkEnd + 1];
				if(NextChar == '/')
				{
					bInLineComment = true;
					bInComment = true;

					PrevCommentStart = ChunkEnd;

					// Skip next slash
					ChunkEnd += 1;
				}
				else if(NextChar == '*')
				{
					bInBlockComment = true;
					bInComment = true;

					PrevCommentStart = ChunkEnd;

					// Skip next star
					ChunkEnd += 1;
				}
			}
		break;
		case '*':
			if ((RawSize - ChunkEnd) >= 2 && bInBlockComment)
			{
				int64 NextChar = File.RawCode[ChunkEnd + 1];
				if(NextChar == '/')
				{
					bInBlockComment = false;
					bInComment = false;

					PrevCommentEnd = ChunkEnd+2;

					// Skip next slash
					ChunkEnd += 1;
				}
			}
		break;
		case '"':
			if (!bInComment)
			{
				bool bInEscapeSequence = false;
				if (bInString)
				{
					int CheckEscape = ChunkEnd-1;
					while (CheckEscape >= 0 && File.RawCode[CheckEscape] == '\\')
					{
						bInEscapeSequence = !bInEscapeSequence;
						CheckEscape -= 1;
					}
				}

				if (!bInEscapeSequence)
				{
					bInString = !bInString;

					if (!bInString && NameLiteralStart != -1 && NameLiteralStart >= ChunkStart)
					{
						PendingReplaces.Add({NameLiteralStart-ChunkStart, ChunkEnd-ChunkStart+1,
							GenerateStaticName(File, File.RawCode.Mid(NameLiteralStart+2, ChunkEnd - NameLiteralStart - 2))});
						NameLiteralStart = -1;
					}
					else if (!bInString && FormatStringStart != -1 && FormatStringStart >= ChunkStart)
					{
						FString FormatStr = File.RawCode.Mid(FormatStringStart + 2, ChunkEnd - FormatStringStart - 2);
						FString GeneratedCode = GenerateFormatString(File, FormatStr);
						PendingReplaces.Add({FormatStringStart-ChunkStart, ChunkEnd-ChunkStart+1, GeneratedCode});
						FormatStringStart = -1;
					}
				}
			}
		break;
		case '\n':
			if (bInLineComment)
			{
				bInLineComment = false;
				bInComment = false;
				PrevCommentEnd = ChunkEnd;
			}

			NameLiteralStart = -1;
			FormatStringStart = -1;
			++LineNumber;
		break;
		}
		ChunkEnd += 1;
	}

	// Submit the last chunk in the file
	SubmitChunk(false);

	// Show an error if we never closed our preprocessor condition


}

void FAngelscriptPreprocessor::ProcessReplacements(FFile& File, FChunk& Chunk)
{
	// Deal with stream replaces in the chunk
	if (Chunk.Replacements.Num() == 0)
		return;

	Chunk.Replacements.Sort();

	int32 NewCodeSize = Chunk.Content.Len();
	for (const FStreamReplace& Repl : Chunk.Replacements)
	{
		NewCodeSize += Repl.Replacement.Len() - (Repl.EndPos - Repl.StartPos);
	}
	FString NewCode;
	NewCode.Reset(FMath::Max(0, NewCodeSize));

	for (auto& Def : Chunk.Defaults)
		Def.NewStartPos = Def.StartPos;

	const TCHAR* ContentPtr = &Chunk.Content[0];
	int32 StartPos = 0;
	for (auto& Repl : Chunk.Replacements)
	{
		if (Repl.StartPos > StartPos)
			NewCode.Append(ContentPtr + StartPos, Repl.StartPos - StartPos);
		NewCode += Repl.Replacement;
		StartPos = Repl.EndPos;

		for(auto& Def : Chunk.Defaults)
		{
			if (Def.StartPos >= Repl.StartPos)
				Def.NewStartPos += (Repl.Replacement.Len()) - (Repl.EndPos - Repl.StartPos);
		}
	}

	for (auto& Def : Chunk.Defaults)
		Def.StartPos = Def.NewStartPos;

	if (Chunk.Content.Len() > StartPos)
		NewCode.Append(ContentPtr + StartPos, Chunk.Content.Len() - StartPos);

	Chunk.Content = MoveTemp(NewCode);
	Chunk.Replacements.Empty();
}

void FAngelscriptPreprocessor::CondenseFromChunks(FFile& File)
{
	// Pre-allocate string size for all chunks including exact replacement length deltas
	int32 CodeSize = 0;
	for (const auto& Chunk : File.ChunkedCode)
	{
		CodeSize += Chunk.Content.Len();
		for (const FStreamReplace& Repl : Chunk.Replacements)
		{
			CodeSize += Repl.Replacement.Len() - (Repl.EndPos - Repl.StartPos);
		}
	}
	for (const FGeneratedCode& Generated : File.GeneratedCode)
		CodeSize += Generated.Code.Len() + 2;
	File.ProcessedCode.Reset(FMath::Max(0, CodeSize));
	File.ProcessedSourceProvenance.Reset();

	// Concat all chunks into final code
	for (auto& Chunk : File.ChunkedCode)
	{
		ProcessReplacements(File, Chunk);
		File.ProcessedCode += Chunk.Content;
	}

	// Concat generated code at the end
	for (const FGeneratedCode& Generated : File.GeneratedCode)
	{
		File.ProcessedCode += TEXT("\n\n");
		const int32 GeneratedStart = File.ProcessedCode.Len();
		File.ProcessedCode += Generated.Code;
		AngelscriptPreprocessor_Private::AddGeneratedRange(
			File.ProcessedSourceProvenance,
			GeneratedStart,
			Generated.Code.Len(),
			Generated.Kind,
			Generated.GeneratorName,
			Generated.bHasAuthoredAnchor ? &Generated.AuthoredAnchor : nullptr);
	}
}

void FAngelscriptPreprocessor::PostProcessRangeBasedFor(FFile& File)
{
	UE::Angelscript::Frontend::LowerRangeBasedForTokens(
		File.ProcessedCode,
		File.ProcessedSourceProvenance);
}

void FAngelscriptPreprocessor::RejectRetiredLiteralAssets(FFile& File)
{
	const TArray<int32> RetiredLines =
		UE::Angelscript::Frontend::FindRetiredLiteralAssetLines(File.ProcessedCode);
	for (const int32 Line : RetiredLines)
	{
		LineError(
			File,
			Line,
			TEXT("Literal asset syntax ('asset <Name> of <Class>') has been retired; use UDataAsset assets instead."));
		RecordFileError(File);
	}
}

int32 FAngelscriptPreprocessor::FindScopeCloseBracket(const FString& InString, int32 OpenBracketPos)
{
	int32 Len = InString.Len();
	int32 Pos = OpenBracketPos + 1;
	int32 BracketDepth = 1;
	bool bInString = false;
	bool bInLineComment = false;
	bool bInBlockComment = false;

	auto IsEscapedQuote = [&InString](int32 QuotePos)
	{
		bool bEscaped = false;
		for (int32 CheckPos = QuotePos - 1; CheckPos >= 0 && InString[CheckPos] == '\\'; --CheckPos)
		{
			bEscaped = !bEscaped;
		}
		return bEscaped;
	};

	while (Pos < Len)
	{
		auto Char = InString[Pos];

		if (bInLineComment)
		{
			if (Char == '\n')
			{
				bInLineComment = false;
			}
			Pos += 1;
			continue;
		}

		if (bInBlockComment)
		{
			if (Char == '*' && Pos + 1 < Len && InString[Pos + 1] == '/')
			{
				bInBlockComment = false;
				Pos += 2;
				continue;
			}
			Pos += 1;
			continue;
		}

		if (bInString)
		{
			if (Char == '"' && !IsEscapedQuote(Pos))
			{
				bInString = false;
			}
			Pos += 1;
			continue;
		}

		if (Char == '/' && Pos + 1 < Len)
		{
			if (InString[Pos + 1] == '/')
			{
				bInLineComment = true;
				Pos += 2;
				continue;
			}

			if (InString[Pos + 1] == '*')
			{
				bInBlockComment = true;
				Pos += 2;
				continue;
			}
		}

		if (Char == '"' && !IsEscapedQuote(Pos))
		{
			bInString = true;
			Pos += 1;
			continue;
		}

		if (Char == '(')
			BracketDepth += 1;
		if (Char == ')')
		{
			BracketDepth -= 1;
			if (BracketDepth == 0)
			{
				return Pos;
			}
		}
		Pos += 1;
	}

	return -1;
}

int32 FAngelscriptPreprocessor::FindSemicolonDirectlyAfter(const FString& InString, int32 AfterPos)
{
	int32 Len = InString.Len();
	int32 Pos = AfterPos + 1;

	while (Pos < Len)
	{
		auto Char = InString[Pos];
		if (Char == ';')
		{
			return Pos;
		}
		else if (Char == '\t' || Char == ' ' || Char == '\n' || Char == '\r')
		{
			Pos += 1;
			continue;
		}
		else if (Char == '/' && (Pos + 1) < Len && InString[Pos + 1] == '*')
		{
			Pos += 2;
			while ((Pos + 1) < Len)
			{
				if (InString[Pos] == '*' && InString[Pos + 1] == '/')
				{
					Pos += 2;
					break;
				}

				Pos += 1;
			}

			if (Pos >= Len)
			{
				return -1;
			}

			continue;
		}
		else
		{
			return -1;
		}
	}

	return -1;
}

FAngelscriptPreprocessor::FChunk& FAngelscriptPreprocessor::ResolveFilePos(FFile& File, int32 FilePos, int32& OutChunkPos)
{
	for (FChunk& Chunk : File.ChunkedCode)
	{
		if (FilePos >= Chunk.ChunkStartPos && FilePos < Chunk.ChunkEndPos)
		{
			OutChunkPos = FilePos - Chunk.ChunkStartPos;
			return Chunk;
		}
	}

	OutChunkPos = -1;
	return File.ChunkedCode[0];
}

void FAngelscriptPreprocessor::ReplaceWithBlankFilePos(FFile& File, int32 StartPos, int32 EndPos)
{
	int32 StartInChunk;
	FChunk& Chunk = ResolveFilePos(File, StartPos, StartInChunk);

	int32 EndInChunk;
	FChunk& ChunkEnd = ResolveFilePos(File, EndPos, EndInChunk);

	if (!ensure(&Chunk == &ChunkEnd))
		return;

	ReplaceWithBlank(Chunk, StartInChunk, EndInChunk);
}

TSharedPtr<FAngelscriptType> FAngelscriptPreprocessor::LookupAngelscriptType(const FString& TypeName) const
{
	if (TypeDatabase != nullptr)
	{
		if (const TSharedRef<FAngelscriptType>* Found = TypeDatabase->TypesByAngelscriptName.Find(TypeName))
		{
			return *Found;
		}
		return nullptr;
	}
	if (FAngelscriptEngine::TryGetCurrentEngine() != nullptr)
	{
		return FAngelscriptType::GetByAngelscriptTypeName(TypeName);
	}
	return nullptr;
}

void FAngelscriptPreprocessor::EmitDiagnostic(const FString& Filename, const FAngelscriptEngine::FDiagnostic& Diagnostic)
{
	if (DiagnosticSink)
	{
		DiagnosticSink(Filename, Diagnostic);
		return;
	}
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		CurrentEngine->ScriptCompileError(Filename, Diagnostic);
	}
}

TSharedPtr<FAngelscriptClassDesc> FAngelscriptPreprocessor::LookupExistingClass(
	const FString& ClassName,
	TSharedPtr<FAngelscriptModuleDesc>* OutModule) const
{
	if (ClassLookup)
	{
		return ClassLookup(ClassName, OutModule);
	}
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		return CurrentEngine->GetClass(ClassName, OutModule);
	}
	return nullptr;
}

int32 FAngelscriptPreprocessor::InternStaticName(const FName& Name) const
{
	if (StaticNameInterner)
	{
		return StaticNameInterner(Name);
	}
	return FAngelscriptEngine::GetOrAddStaticName(Name);
}

void FAngelscriptPreprocessor::RecordFileError(FFile& File)
{
	if (bDeferDiagnosticsAndStaticNames)
	{
		File.bHasError = true;
	}
	else
	{
		bHasError = true;
	}
}

void FAngelscriptPreprocessor::RecordFileDiagnostic(FFile& File, const FAngelscriptEngine::FDiagnostic& Diagnostic)
{
	if (bDeferDiagnosticsAndStaticNames)
	{
		if (Diagnostic.bIsError)
		{
			File.bHasError = true;
		}
		File.PendingDiagnostics.Add(FPendingDiagnostic{ File.AbsoluteFilename, Diagnostic });
		return;
	}
	EmitDiagnostic(File.AbsoluteFilename, Diagnostic);
}

void FAngelscriptPreprocessor::FlushPendingDiagnostics()
{
	for (FFile& File : Files)
	{
		for (const FPendingDiagnostic& Pending : File.PendingDiagnostics)
		{
			EmitDiagnostic(Pending.Filename, Pending.Diagnostic);
		}
		File.PendingDiagnostics.Reset();
		if (File.bHasError)
		{
			bHasError = true;
		}
	}
}

void FAngelscriptPreprocessor::ResolveDeferredStaticNames()
{
	for (FFile& File : Files)
	{
		if (File.DeferredStaticNames.IsEmpty())
		{
			continue;
		}
		TArray<TPair<FString, FString>> ResolvedPairs;
		ResolvedPairs.Reserve(File.DeferredStaticNames.Num());
		for (const FDeferredStaticName& Deferred : File.DeferredStaticNames)
		{
			const int32 Index = InternStaticName(Deferred.Name);
			const FString EscapedCanonicalName =
				Deferred.Name.ToString().ReplaceCharWithEscapedChar();
			ResolvedPairs.Emplace(
				Deferred.Placeholder,
				FString::Printf(TEXT("__STATIC_NAME(%d, \"%s\")"), Index, *EscapedCanonicalName));
		}
		for (FChunk& Chunk : File.ChunkedCode)
		{
			for (FStreamReplace& Repl : Chunk.Replacements)
			{
				if (Repl.Replacement.Contains(TEXT("__AS_DEFERRED_STATIC_NAME_")))
				{
					for (const TPair<FString, FString>& Pair : ResolvedPairs)
					{
						Repl.Replacement.ReplaceInline(*Pair.Key, *Pair.Value, ESearchCase::CaseSensitive);
					}
				}
			}
			if (Chunk.Content.Contains(TEXT("__AS_DEFERRED_STATIC_NAME_")))
			{
				for (const TPair<FString, FString>& Pair : ResolvedPairs)
				{
					Chunk.Content.ReplaceInline(*Pair.Key, *Pair.Value, ESearchCase::CaseSensitive);
				}
			}
		}
		File.DeferredStaticNames.Reset();
	}
}

void FAngelscriptPreprocessor::FileWideError(FFile& File, const FString& Message)
{
	FAngelscriptEngine::FDiagnostic Diagnostic;
	Diagnostic.Message = Message;
	Diagnostic.Row = 1;
	Diagnostic.Column = 1;
	Diagnostic.bIsError = true;
	Diagnostic.bIsInfo = false;

	RecordFileDiagnostic(File, Diagnostic);
}

void FAngelscriptPreprocessor::FileWideWarning(FFile& File, const FString& Message)
{
	FAngelscriptEngine::FDiagnostic Diagnostic;
	Diagnostic.Message = Message;
	Diagnostic.Row = 1;
	Diagnostic.Column = 1;
	Diagnostic.bIsError = false;
	Diagnostic.bIsInfo = false;

	RecordFileDiagnostic(File, Diagnostic);
}

void FAngelscriptPreprocessor::LineError(FFile& File, int32 Line, const FString& Message)
{
	FAngelscriptEngine::FDiagnostic Diagnostic;
	Diagnostic.Message = Message;
	Diagnostic.Row = Line;
	Diagnostic.Column = 1;
	Diagnostic.bIsError = true;
	Diagnostic.bIsInfo = false;

	RecordFileDiagnostic(File, Diagnostic);
}

void FAngelscriptPreprocessor::LineWarning(FFile& File, int32 Line, const FString& Message)
{
	FAngelscriptEngine::FDiagnostic Diagnostic;
	Diagnostic.Message = Message;
	Diagnostic.Row = Line;
	Diagnostic.Column = 1;
	Diagnostic.bIsError = false;
	Diagnostic.bIsInfo = false;

	RecordFileDiagnostic(File, Diagnostic);
}

void FAngelscriptPreprocessor::ChunkError(FFile& File, FChunk& Chunk, const FString& Message)
{
	FAngelscriptEngine::FDiagnostic Diagnostic;
	Diagnostic.Message = Message;
	Diagnostic.Row = Chunk.FileLineNumber;
	Diagnostic.Column = 1;
	Diagnostic.bIsError = true;
	Diagnostic.bIsInfo = false;

	RecordFileDiagnostic(File, Diagnostic);
}

void FAngelscriptPreprocessor::MacroError(FFile& File, FMacro& Macro, const FString& Message)
{
	FAngelscriptEngine::FDiagnostic Diagnostic;
	Diagnostic.Message = Message;
	Diagnostic.Row = Macro.FileLineNumber;
	Diagnostic.Column = 1;
	Diagnostic.bIsError = true;
	Diagnostic.bIsInfo = false;

	RecordFileDiagnostic(File, Diagnostic);
}

void FAngelscriptPreprocessor::StripCommentsFromLine(FString& Line)
{
	bool bInLineComment = false;
	bool bInString = false;
	bool bInBlockComment = false;

	auto IsEscapedQuote = [&Line](int32 QuotePos)
	{
		bool bEscaped = false;
		for (int32 CheckPos = QuotePos - 1; CheckPos >= 0 && Line[CheckPos] == '\\'; --CheckPos)
		{
			bEscaped = !bEscaped;
		}
		return bEscaped;
	};

	for (int32 i = 0, Count = Line.Len(); i < Count; ++i)
	{
		auto Char = Line[i];

		if (Char == '"' && !bInLineComment && !bInBlockComment && !IsEscapedQuote(i))
		{
			bInString = !bInString;
		}

		if (Char == '/' && (i < Count-1) && !bInString && !bInLineComment && !bInBlockComment)
		{
			auto NextChar = Line[i + 1];
			if (NextChar == '/')
			{
				bInLineComment = true;
			}
			else if (NextChar == '*')
			{
				bInBlockComment = true;
			}
		}

		if (Char == '\n' && bInLineComment)
		{
			bInLineComment = false;
		}

		if (bInBlockComment || bInLineComment)
		{
			Line[i] = ' ';
		}

		if (Char == '*' && (i < Count - 1) && bInBlockComment)
		{
			auto NextChar = Line[i + 1];
			if (NextChar == '/')
			{
				Line[i + 1] = ' ';
				bInBlockComment = false;
			}
		}
	}
}
