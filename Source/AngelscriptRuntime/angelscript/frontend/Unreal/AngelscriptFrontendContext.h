#pragma once

#include "CoreMinimal.h"

#include "AngelscriptEngine.h"
#include "AngelscriptSettings.h"
#include "Core/AngelscriptThreadingPolicy.h"

struct ANGELSCRIPTRUNTIME_API FAngelscriptPreprocessorContext
{
	TMap<FString, bool> PreprocessorFlags;

	bool bDefaultFunctionBlueprintCallable = true;
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifier = EAngelscriptPropertyEditSpecifier::EditAnywhere;
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifierForStructs = EAngelscriptPropertyEditSpecifier::EditAnywhere;
	EAngelscriptPropertyBlueprintSpecifier DefaultPropertyBlueprintSpecifier = EAngelscriptPropertyBlueprintSpecifier::BlueprintReadWrite;
	EAngelscriptStaticClassMode StaticClassDeprecation = EAngelscriptStaticClassMode::Allowed;
	bool bScriptFloatIsFloat64 = true;

	/** Optional explicit hooks to run frontend lowering off-GameThread without TLS FAngelscriptEngine::Get(). */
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
