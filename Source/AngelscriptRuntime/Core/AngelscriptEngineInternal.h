#pragma once

#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSourceProvider.h"

#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_bytecode_image.h"
#include "EndAngelscriptHeaders.h"

class asCByteCodeImage;
class asCContext;
class asCDefinitions;
class asCObjectType;
class asCScriptEngine;
class asCTypeContext;
class asIScriptContext;
class asIScriptEngine;
struct asSDeferredByteCodeLink;
struct asSMessageInfo;

struct FAngelscriptEngineLifetimeToken
{
};

struct FAngelscriptEngine::FPendingDependencyRequirements
{
	TArray<asSByteCodeRequirement> Requirements;
};

struct FAngelscriptEngine::FReloadCapturedModuleArtifact
{
	TArray<uint8> EncodedModuleDesc;
	TArray<uint8> EncodedByteCode;
	TArray<asSByteCodeRequirement> Requirements;
};

// Shared mutable state (each defined in exactly one translation unit)
extern TArray<FAngelscriptEngine*> GAngelscriptEngineContextStack;
extern int32 GAngelscriptPackageRefCount;
extern UObject* GAmbientWorldContext;
extern thread_local FAngelscriptContextPool GAngelscriptContextPool;

// Context pooling & ambient world context helpers (defined in AngelscriptEngineLifecycle.cpp)
void ReleaseContextsForScriptEngine(TArray<asCContext*>& Pool, asIScriptEngine* ScriptEngine);
void ReleaseAllContextsInPool(TArray<asCContext*>& Pool);
void SetAmbientWorldContext(UObject* NewWorldContext);
void SyncAmbientWorldContextFromCurrentEngine();
asIScriptContext* AngelscriptRequestContext(asIScriptEngine* Engine, void* Data);
void AngelscriptReturnContext(asIScriptEngine* Engine, asIScriptContext* Context, void* Data);

// Diagnostics & execution callbacks (defined in AngelscriptEngineDiagnostics.cpp)
void LogAngelscriptError(asSMessageInfo* Message, void* DataPtr);
void LogAngelscriptException(asIScriptContext* Context);
void AngelscriptLineCallback(asCContext* Context);
void AngelscriptStackPopCallback(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd);
void AngelscriptLoopDetectionCallback(asCContext* Context);

// Source path & world helpers
bool MakePathRelativeTo_IgnoreCase(FString& InPath, const TCHAR* InRelativeTo);
bool HasAngelscriptGameWorld();
asPWORD GetAngelscriptRuntimeEngineOwnerUserDataType();

namespace AngelscriptEnginePackages_Private
{
	inline constexpr const TCHAR* ScriptPackageName = TEXT("/Script/Angelscript");
}

namespace AngelscriptEngineRuntimeHelpers_Private
{
#if WITH_METADATA
	void RehashRuntimePackageMetadata(UPackage& Package);
#endif
	void CaptureRuntimeCompilerMessage(asSMessageInfo* Message, void* UserData);
}

namespace AngelscriptEngineSourceProvider_Private
{
	FAngelscriptSource MakeSourceFromFilenamePair(const FAngelscriptEngine::FFilenamePair& Filename);
}

namespace AngelscriptEngineHostTypes_Private
{
	void SeedHostScriptObjectType(FAngelscriptTypeDatabase& Database, bool bHasNativeUObject = false);
	void SeedHostScriptDelegateTypes(FAngelscriptTypeDatabase& Database, FAngelscriptBindDatabase& BindDatabase);
}

namespace AngelscriptEngineBuilderJoin_Private
{
	struct FBuiltByteCodeCapture
	{
		TArray<uint8> EncodedBytes;
		TArray<asSByteCodeRequirement> Requirements;
		bool bValid = false;
	};

	asCDefinitions* ScriptSetFromHost(FAngelscriptModuleDesc& Host);
	void* CastNativeUObjectReference(void* Address, const asCObjectType* From, const asCObjectType* To);

	void PatchVirtualPathScriptSectionIndices(
		asCScriptEngine& ScriptEngine,
		const FAngelscriptModuleDesc& Host,
		const asCDefinitions* RegisteredDefinitions);

	bool CommitCachedModuleArtifact(
		asCScriptEngine& ScriptEngine,
		const asCDefinitions* HostGraph,
		FAngelscriptModuleDesc& Host,
		TUniquePtr<asCDefinitions> DecodedDefs,
		TUniquePtr<asCByteCodeImage> ByteCode,
		FString& OutError,
		asCDefinitions*& OutDefinitions,
		TArray<asSDeferredByteCodeLink>* OutDeferredByteCodes = nullptr);

	TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> GetOrCreateEngineTypeContext(
		const asCDefinitions* Graph,
		const asCScriptEngine& ScriptEngine);

	void RemovePublishedScriptSet(const asCScriptEngine* ScriptEngine, const FString& ModuleName);
	void ClearEngineTypeContext(const asCScriptEngine* ScriptEngine);

	bool CompileInitialModulesThroughBuilder(
		asCScriptEngine& ScriptEngine,
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules,
		const bool bReplaceExisting,
		int32& TempNameIndex,
		FString& OutError,
		FString* OutFailureFilename = nullptr,
		const TFunction<void(const TSharedRef<FAngelscriptModuleDesc>&, asEBuilderStage, bool)>& ObserveStage = {},
		TConstArrayView<asCDefinitions*> InitialAttachedScriptSets = {},
		const TFunction<void(const FAngelscriptModuleDesc&, const asCDefinitions&, FBuiltByteCodeCapture&&)>& OnModuleCommitted = {},
		TArray<asCDefinitions*>* OutAttachedScriptSets = nullptr,
		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> SharedTypeContext = nullptr,
		const bool bRetainBuildersForStaticJIT = false,
		const bool bEncodeByteCodeForCache = true,
		const TSet<const asCDefinitions*>* ExcludedScriptSets = nullptr);
}
