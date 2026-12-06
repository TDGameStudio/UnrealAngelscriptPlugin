#pragma once

#include "CoreMinimal.h"
#include "AngelscriptToolPackReader.h"
#include "as_definitions.h"
#include "frontend/AST/as_type_context.h"

namespace UE::Angelscript::Tool
{
	struct FToolWorkspaceConfig
	{
		/** Explicit path to ModuleCache.aspack or standalone HostSnapshot.asdef (strict if set) */
		FString ExplicitHostOrPackPath;
		/** Project Script/ root directory (used to resolve relative module names and auto-discover ModuleCache.aspack) */
		FString ScriptRoot;
		/** Optional preprocessor defines (e.g. EDITOR, TEST) */
		TArray<FString> PreprocessorDefines;
	};

	struct FToolDiagnosticItem
	{
		FString File;
		int32 Line = 0;
		int32 Column = 0;
		FString Code;
		FString Severity;
		FString Message;
		TArray<FString> Notes;
		TArray<FString> Fixes;
	};

	struct FToolCheckResult
	{
		bool bSuccess = false;
		bool bInfrastructureError = false;
		FString ErrorMessage;
		int32 FilesChecked = 0;
		int32 CachedModulesReused = 0;
		int32 ErrorCount = 0;
		int32 WarningCount = 0;
		double ElapsedMs = 0.0;
		TArray<FToolDiagnosticItem> Diagnostics;
		FString RenderedClangText;
	};

	struct FToolSymbolSummary
	{
		FString Kind; // "class", "struct", "interface", "enum", "function", "global"
		FString Name;
		FString Namespace;
		FString FullName;
		FString Source; // "host" or module name
	};

	struct FToolInspectResult
	{
		bool bFound = false;
		FString Query;
		FString Kind;
		FString Name;
		FString Namespace;
		FString BaseType;
		TArray<FString> Interfaces;
		TArray<FString> Properties;
		TArray<FString> Methods;
		TArray<FString> EnumValues;
		TArray<FString> Overloads;
		FString GlobalType;
	};

	class FAngelscriptToolWorkspace
	{
	public:
		FAngelscriptToolWorkspace() = default;
		~FAngelscriptToolWorkspace() = default;

		/** Initialize workspace: load HostSnapshot (explicit or auto-discovered from ModuleCache.aspack) */
		bool Initialize(const FToolWorkspaceConfig& InConfig, FString& OutError);

		bool IsInitialized() const { return bInitialized; }
		bool HasHostDefinitions() const { return HostDefs.IsValid(); }
		const FString& GetResolvedPackPath() const { return ResolvedPackPath; }
		const FString& GetScriptRoot() const { return Config.ScriptRoot; }

		/**
		 * Check either all .as files under ScriptRoot (when TargetFiles is empty)
		 * or the specified target files (reusing unchanged cached modules from ModuleCache.aspack when available).
		 */
		FToolCheckResult Check(const TArray<FString>& TargetFiles, bool bEnableStaticChecks = true) const;
		FToolCheckResult Verify(const TArray<FString>& TargetFiles, bool bEnableStaticChecks = true, const FString& Prefix = TEXT("expected")) const;

		/** Inspect a type, function, or global symbol across Host + cached/workspace definitions */
		FToolInspectResult InspectSymbol(const FString& SymbolName) const;

		/** List symbols matching an optional wildcard filter (e.g. "FVector*", "*Actor*") */
		TArray<FToolSymbolSummary> ListSymbols(const FString& FilterGlob = FString(), int32 MaxResults = 500) const;

		/** Serialize results to deterministic UTF-8 JSON strings */
		static FString FormatCheckResultJson(const FToolCheckResult& Result);
		static FString FormatCheckResultText(const FToolCheckResult& Result);
		static FString FormatInspectResultJson(const FToolInspectResult& Result);
		static FString FormatInspectResultText(const FToolInspectResult& Result);
		static FString FormatSymbolsJson(const TArray<FToolSymbolSummary>& Symbols);
		static FString FormatSymbolsText(const TArray<FToolSymbolSummary>& Symbols);

	private:
		FToolWorkspaceConfig Config;
		bool bInitialized = false;
		FString ResolvedPackPath;
		bool bHasPackToc = false;
		FPackToc PackToc;

		TUniquePtr<asCDefinitions> HostDefs;
		TSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> HostTypeContext;

		// Lazily decoded cached script module definitions from ModuleCache.aspack (read-only)
		mutable TMap<FString, TUniquePtr<asCDefinitions>> CachedModuleDefs;
		mutable TArray<FString> CachedModuleOrder;

		bool LoadHostFromBytes(TConstArrayView<uint8> HostBytes, FString& OutError);
		void EnsureCachedModulesDecoded() const;
		static FString ComputeLogicalModuleName(const FString& ScriptRoot, const FString& AbsoluteFilePath);
	};
}
