#pragma once

#include "CoreMinimal.h"

#include "AngelscriptEngine.h"
#include "AngelscriptSource.h"
#include "AngelscriptSourceProvider.h"
#include "AngelscriptSettings.h"
#include "Core/AngelscriptThreadingPolicy.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnAngelscriptPreprocessHook, struct FAngelscriptPreprocessor&);

struct ANGELSCRIPTRUNTIME_API FAngelscriptPreprocessorContext
{
	TMap<FString, bool> PreprocessorFlags;

	bool bDefaultFunctionBlueprintCallable = true;
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifier = EAngelscriptPropertyEditSpecifier::EditAnywhere;
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifierForStructs = EAngelscriptPropertyEditSpecifier::EditAnywhere;
	EAngelscriptPropertyBlueprintSpecifier DefaultPropertyBlueprintSpecifier = EAngelscriptPropertyBlueprintSpecifier::BlueprintReadWrite;
	EAngelscriptStaticClassMode StaticClassDeprecation = EAngelscriptStaticClassMode::Allowed;
	bool bScriptFloatIsFloat64 = true;

	/** Optional explicit hooks to run preprocessing off-GameThread without TLS FAngelscriptEngine::Get(). */
	const FAngelscriptTypeDatabase* TypeDatabase = nullptr;
	TFunction<TSharedPtr<FAngelscriptClassDesc>(const FString&, TSharedPtr<FAngelscriptModuleDesc>*)> ClassLookup;
	TFunction<void(const FString&, const FAngelscriptEngine::FDiagnostic&)> DiagnosticSink;
	TFunction<int32(const FName&)> StaticNameInterner;
	TOptional<FAngelscriptThreadingOptions> ThreadingOptions;

	static FAngelscriptPreprocessorContext CreateFromCurrentEngineContext();
	static FAngelscriptPreprocessorContext CreateFromEngine(FAngelscriptEngine& InEngine);
};

enum class EAngelscriptPreprocessorSummaryStage : uint8
{
	Unknown,
	ProcessChunks,
	PostProcessCode,
	Completed,
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptPreprocessorFileSummary
{
	FString VirtualPath;
	FString RelativeFilename;
	FString AbsoluteFilename;
	FString ModuleName;

	int32 RawCodeCharacterCount = 0;
	int32 ChunkCount = 0;
	int32 ImportCount = 0;
	int32 ClassCount = 0;
	int32 StructCount = 0;
	int32 EnumCount = 0;
	int32 DelegateCount = 0;
	int32 FunctionCount = 0;
	int32 PropertyCount = 0;
	int32 GeneratedCodeSectionCount = 0;
	int32 GeneratedCodeCharacterCount = 0;
	int32 ProcessedCodeCharacterCount = 0;

	TArray<FString> ImportedModuleNames;
	TArray<FString> ClassNames;
	TArray<FString> FunctionNames;
	TArray<FString> PropertyNames;
	TArray<FString> EnumNames;
	TArray<FString> DelegateNames;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptPreprocessorSummary
{
	EAngelscriptPreprocessorSummaryStage Stage = EAngelscriptPreprocessorSummaryStage::Unknown;
	bool bSucceeded = false;
	bool bHasError = false;

	int32 FileCount = 0;
	int32 ModuleCount = 0;
	int32 ChunkCount = 0;
	int32 ImportCount = 0;
	int32 ClassCount = 0;
	int32 StructCount = 0;
	int32 EnumCount = 0;
	int32 DelegateCount = 0;
	int32 FunctionCount = 0;
	int32 PropertyCount = 0;
	int32 GeneratedCodeSectionCount = 0;
	int32 GeneratedCodeCharacterCount = 0;
	int32 ProcessedCodeCharacterCount = 0;

	TArray<FString> ModuleNames;
	TArray<FString> ImportedModuleNames;
	TArray<FString> ClassNames;
	TArray<FString> FunctionNames;
	TArray<FString> PropertyNames;
	TArray<FString> EnumNames;
	TArray<FString> DelegateNames;
	TArray<FAngelscriptPreprocessorFileSummary> Files;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptPreprocessor
{
	FAngelscriptPreprocessor();
	explicit FAngelscriptPreprocessor(const FAngelscriptPreprocessorContext& InContext);

	/* Add a file to be preprocessed. */
	void AddFile(const FString& ScriptRelativePath, const FString& ScriptAbsoluteFilename, bool bLoadAsynchronous = false, bool bTreatAsDeleted = false);

	/* Add a source descriptor to be preprocessed. */
	void AddSource(const FAngelscriptSource& Source, bool bLoadAsynchronous = false, bool bTreatAsDeleted = false);

	/* Route disk-backed source loading through a provider boundary. */
	void SetSourceProvider(IAngelscriptSourceProvider* InSourceProvider);

	/* Perform preprocessing on all files. Returns true if successful. */
	bool Preprocess();

	/* Retrieve preprocessed modules to pass into compilation. */
	TArray<TSharedRef<FAngelscriptModuleDesc>> GetModulesToCompile();

	/* Retrieve a read-only value summary of the current preprocessing state. */
	FAngelscriptPreprocessorSummary GetSummary() const;

	/* List of preprocessor flags that can be used in #if statements. */
	TMap<FString, bool> PreprocessorFlags;

	/* Convert a file path to an angelscript module name. */
	FString FilenameToModuleName(const FString& Filename);

	static FOnAngelscriptPreprocessHook OnProcessChunks;
	static FOnAngelscriptPreprocessHook OnPostProcessCode;

	enum class EMacroType : uint8
	{
		Property,
		Function,

		Class,
		Enum,
		EnumValue,
		EnumMeta
	};

	struct FMacro
	{
		EMacroType Type;
		FString Comment;
		FString Arguments;
		FString Name;
		FString SubjectType;
		int32 NameStartPos = -1;
		int32 NameEndPos = -1;
		int32 MacroStartPos = -1;
		int32 MacroEndPos = -1;
		int32 FileLineNumber = -1;
		int32 SubjectIndex = -1;
		bool bEditorOnly = false;
	};

	struct FStreamReplace
	{
		int32 StartPos;
		int32 EndPos;
		FString Replacement;

		bool operator<(const FStreamReplace& Other) const
		{
			return StartPos < Other.StartPos;
		}
	};

	struct FDefaultsCode
	{
		int32 StartPos;
		int32 NewStartPos;
	};

	enum class EChunkType : uint8
	{
		Global,
		Class,
		Struct,
		Enum,
	};

	struct FChunk
	{
		EChunkType Type;
		FString Content;
		FString Comment;
		TArray<FDefaultsCode> Defaults;
		TArray<FMacro> Macros;
		TArray<FStreamReplace> Replacements;
		TSharedPtr<FAngelscriptClassDesc> ClassDesc;
		TOptional<FString> Namespace;
		int32 FileLineNumber = -1;
		int32 ChunkStartPos = -1;
		int32 ChunkEndPos = -1;
	};

	struct FDelegateDesc
	{
		bool bIsMulticast;
		int32 ChunkIndex;
		int32 StartPosInChunk;
		int32 EndPosInChunk;
		int32 BracketPos;
		int32 FileLineNumber = -1;
	};

	struct FGeneratedCode
	{
		FString Code;
		EAngelscriptGeneratedSourceKind Kind =
			EAngelscriptGeneratedSourceKind::ClassHelper;
		FString GeneratorName;
		bool bHasAuthoredAnchor = false;
		FAngelscriptSourceProvenanceAnchor AuthoredAnchor;
	};

	struct FPendingDiagnostic
	{
		FString Filename;
		FAngelscriptEngine::FDiagnostic Diagnostic;
	};

	struct FDeferredStaticName
	{
		FString Placeholder;
		FName Name;
	};

	struct FFile
	{
		// Final data structure after preprocessing is done
		TSharedPtr<FAngelscriptModuleDesc> Module;

		// Statics class generated for global functions
		TSharedPtr<FAngelscriptClassDesc> StaticsClass;

		// Filenames of the code read into this file
		FString VirtualPath;
		FString AbsoluteFilename;
		FString RelativeFilename;

		// Raw code read directly from the module file
		FString RawCode;
		// UTF-8 raw code loaded directly from disk/memory before directive pass
		FUtf8String RawCodeUtf8;
		bool bHasRawCodeUtf8 = false;
		// Frozen before ParseIntoChunks mutates RawCode for macros.
		FAngelscriptHash256 SourceTextHash;

		// Chunked representation of raw code
		TChunkedArray<FChunk> ChunkedCode;

		// Fully processed code to be compiled
		FString ProcessedCode;

		// Generated code to be added to the module
		TArray<FGeneratedCode> GeneratedCode;

		// Non-overlapping origins in final ProcessedCode. Range coordinates use
		// TCHAR code units until the Engine installs the UTF-8 script section.
		TArray<FAngelscriptProcessedSourceProvenanceRange>
			ProcessedSourceProvenance;

		// Delegate declarations
		TArray<FDelegateDesc> Delegates;

		// Per-file buffered diagnostics, error state, and deferred static names for parallel stages
		TArray<FPendingDiagnostic> PendingDiagnostics;
		TArray<FDeferredStaticName> DeferredStaticNames;
		bool bHasError = false;

		// Any asynchronous load we're doing on the file contents
		volatile bool bLoadAsynchronous = false;
		class IAsyncReadFileHandle* AsyncReadHandle = nullptr;
		class IAsyncReadRequest* AsyncSizeRequest = nullptr;
		class IAsyncReadRequest* AsyncReadRequest = nullptr;
	};

	bool bIsPreprocessed = false;
	bool bHasError = false;
	bool bLoadingAnyFilesAsynchronous = false;
	bool bDeferDiagnosticsAndStaticNames = false;
	bool bLastPreprocessUsedParallel = false;
	TOptional<FAngelscriptThreadingOptions> ThreadingOptions;
	static constexpr int32 MinParallelPreprocessFiles = 4;
	EAngelscriptPreprocessorSummaryStage CurrentSummaryStage = EAngelscriptPreprocessorSummaryStage::Unknown;

	bool ShouldUseParallelPreprocess() const;
	bool DidLastPreprocessUseParallel() const { return bLastPreprocessUsedParallel; }

	void PerformAsynchronousLoads();

	bool bDefaultFunctionBlueprintCallable;
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifier;
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifierForStructs;
	EAngelscriptPropertyBlueprintSpecifier DefaultPropertyBlueprintSpecifier;
	EAngelscriptStaticClassMode StaticClassDeprecation;
	bool bScriptFloatIsFloat64;

	TArray<FFile> Files;
	TMap<FString, TSharedPtr<FAngelscriptClassDesc>> PreprocessingClasses;
	IAngelscriptSourceProvider* SourceProvider = nullptr;

	bool IsPreprocessingModule(const FString& ModuleName);
	TSharedPtr<FAngelscriptClassDesc> GetClassDescFor(const FString& ClassName);
	TSharedPtr<FAngelscriptClassDesc> GetOrCreateStaticsClass(FFile& File);

	void ResolveSuperClass(TSharedPtr<FAngelscriptClassDesc> ClassDesc, bool bShowError = true);
	TSet<TSharedPtr<FAngelscriptClassDesc>> ResolvingClasses;

	void ParseIntoChunks(FFile& File);
	void ProcessReplacements(FFile& File, FChunk& Chunk);
	void CondenseFromChunks(FFile& File);

	void PostProcessRangeBasedFor(FFile& file);
	void RejectRetiredLiteralAssets(FFile& file);

	void DetectClasses(FFile& File);
	void DetectClasses(FFile& File, FChunk& Chunk);
	void FinalizeDetectedClasses(FFile& File);
	void FinalizeDetectedClass(FFile& File, FChunk& Chunk);
	void DetectEnum(FFile& File, FChunk& Chunk);

	void ReplaceWithBlank(FChunk& Chunk, int32 StartPos, int32 EndPos);
	void ReplaceInChunk(FChunk& Chunk, int32 StartPos, int32 EndPos, const FString& Replacement);

	void AnalyzeClasses(FFile& File);
	void AnalyzeClasses(FFile& File, FChunk& Chunk);
	void AnalyzeStructs(FFile& File, FChunk& Chunk);

	int32 FindScopeCloseBracket(const FString& InString, int32 OpenBracketPos);
	int32 FindSemicolonDirectlyAfter(const FString& InString, int32 OpenBracketPos);

	void ProcessMacros(FFile& File);
	void ProcessFunctionMacro(FFile& File, FChunk& Chunk, FMacro& Macro);
	void ProcessPropertyMacro(FFile& File, FChunk& Chunk, FMacro& Macro);
	void ProcessClassMacro(FFile& File, FChunk& Chunk, FMacro& Macro);

	void ProcessDefaults(FFile& File, FChunk& Chunk);

	FString GenerateStaticName(FFile& File, const FString& Name);
	FString GenerateFormatString(FFile& File, const FString& FormatStr);
	FString ParseFormatExpression(FFile& File, const FString& FormatExpr);
	FString MakeIdentifier(const FString& Str);

	FORCEINLINE bool IsWhitespace(TCHAR Char)
	{
		return Char == '\n' || Char == '\t' || Char == ' ' || Char == '\r';
	}

	FString ExtractArgumentList(FChunk& Chunk, FMacro& Macro, TArray<FString>& OutArgNames, TArray<FString>& OutArgTypes, bool& OutConst, bool &OutProperty);
	FString ExtractReturnType(FChunk& Chunk, FMacro& Macro, bool& OutIsConst, FString& OutAccessSpecifier);
	void GenerateBlueprintEventWrapper(FFile& File, FChunk& Chunk, FMacro& Macro, TSharedPtr<FAngelscriptFunctionDesc> FunctionDesc);

	const FAngelscriptTypeDatabase* TypeDatabase = nullptr;
	TFunction<TSharedPtr<FAngelscriptClassDesc>(const FString&, TSharedPtr<FAngelscriptModuleDesc>*)> ClassLookup;
	TFunction<void(const FString&, const FAngelscriptEngine::FDiagnostic&)> DiagnosticSink;
	TFunction<int32(const FName&)> StaticNameInterner;

	TSharedPtr<FAngelscriptType> LookupAngelscriptType(const FString& TypeName) const;
	void EmitDiagnostic(const FString& Filename, const FAngelscriptEngine::FDiagnostic& Diagnostic);
	TSharedPtr<FAngelscriptClassDesc> LookupExistingClass(const FString& ClassName, TSharedPtr<FAngelscriptModuleDesc>* OutModule = nullptr) const;
	int32 InternStaticName(const FName& Name) const;

	void RecordFileError(FFile& File);
	void RecordFileDiagnostic(FFile& File, const FAngelscriptEngine::FDiagnostic& Diagnostic);
	void FlushPendingDiagnostics();
	void ResolveDeferredStaticNames();

	void FileWideError(FFile& File, const FString& Message);
	void FileWideWarning(FFile& File, const FString& Message);
	void LineError(FFile& File, int32 Line, const FString& Message);
	void LineWarning(FFile& File, int32 Line, const FString& Message);
	void ChunkError(FFile& File, FChunk& Chunk, const FString& Message);
	void MacroError(FFile& File, FMacro& Macro, const FString& Message);

	FChunk& ResolveFilePos(FFile& File, int32 FilePos, int32& OutChunkPos);
	void ReplaceWithBlankFilePos(FFile& File, int32 StartPos, int32 EndPos);

	FFile* GetFileForClass(TSharedPtr<FAngelscriptClassDesc> ClassDesc);


	void StripCommentsFromLine(FString& Line);
};
