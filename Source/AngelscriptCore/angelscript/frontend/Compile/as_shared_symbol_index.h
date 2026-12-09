/* Maintained Unreal AngelScript fork — thread-safe read-only shared symbol index for parallel compilation. */
#pragma once

#include "as_config.h"
#include "as_definitions.h"
#include "Containers/Array.h"
#include "Containers/Map.h"
#include "Containers/Set.h"
#include "Containers/UnrealString.h"
#include "Templates/SharedPointer.h"

BEGIN_AS_NAMESPACE

class asCDefinitions;
class asCEnumType;
class asCGlobalProperty;
class asCObjectProperty;
class asCObjectType;
class asCScriptFunction;
class asCTypeContext;
class asCTypeInfo;

struct asSSharedTypeEntry
{
	asSStableKey DeclKey;
	asCTypeInfo* TypeInfo = nullptr;
	asCDefinitions* Set = nullptr;
};

struct asSSharedCallableEntry
{
	asSStableKey Key;
	asSStableKey OwnerKey;
	asCScriptFunction* Function = nullptr;
	asCDefinitions* Set = nullptr;
	FString QualifiedName;
	bool bConstMethod = false;
};

struct asSSharedEnumEntry
{
	FString StableScope;
	asSStableKey OwnerKey;
	FString ValueName;
	const asCEnumType* Enum = nullptr;
	asCDefinitions* Set = nullptr;
	asUINT EnumIndex = 0;
};

struct asSSharedPropertyEntry
{
	FString StableScope;
	asSStableKey OwnerKey;
	FString PropName;
	const asCObjectProperty* Property = nullptr;
	asCDefinitions* Set = nullptr;
};

struct asSSharedGlobalEntry
{
	const asCGlobalProperty* Global = nullptr;
	asCDefinitions* Set = nullptr;
};

struct asSSharedObjectEntry
{
	asCObjectType* Object = nullptr;
	asCDefinitions* Set = nullptr;
};

/**
 * Immutable symbol table layer storing indexed declarations from one or more frozen asCDefinitions sets.
 * Safe for lock-free concurrent reads once published inside an asCSharedSymbolIndexSnapshot.
 */
struct ANGELSCRIPTCORE_API asCSharedSymbolIndexLayer
{
	TArray<asCDefinitions*> Sets;
	TSet<asCDefinitions*> SetLookup;
	TArray<asCDefinitions*> CodecRestoredSets;
	TMap<FString, asSSharedTypeEntry> Types;
	TMap<asSStableKey, asSSharedTypeEntry> TypesByKey;
	TMap<FString, asSSharedEnumEntry> EnumConstants;
	TMap<FString, TArray<asSSharedCallableEntry>> Callables;
	TSet<asSStableKey> CallableOwners;
	TMap<asSStableKey, asSSharedObjectEntry> Objects;
	TMap<asSStableKey, TMap<FString, asSSharedPropertyEntry>> Properties;
	TMap<FString, TArray<asSSharedGlobalEntry>> Globals;
};

/**
 * Thread-safe, strictly read-only snapshot of HostProcess + committed script definitions.
 * Shared lock-free across all parallel worker threads during a compilation wave.
 */
class ANGELSCRIPTCORE_API asCSharedSymbolIndexSnapshot
{
public:
	asCSharedSymbolIndexSnapshot(
		TSharedPtr<const asCTypeContext, ESPMode::ThreadSafe> InTypeContext,
		TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> InHostLayer,
		TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> InScriptLayer);

	const asCTypeContext* GetTypeContext() const { return TypeContext.Get(); }
	const TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe>& GetHostLayer() const { return HostLayer; }
	const TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe>& GetScriptLayer() const { return ScriptLayer; }

	bool ContainsDefinitions(const asCDefinitions* Set) const;
	const asSSharedTypeEntry* FindType(const FString& Name) const;
	const asSSharedTypeEntry* FindTypeByKey(const asSStableKey& DeclKey) const;
	const asSSharedObjectEntry* FindObject(const asSStableKey& Key) const;
	const asSSharedEnumEntry* FindEnumConstant(const FString& QualifiedName) const;
	const asSSharedPropertyEntry* FindProperty(const asSStableKey& OwnerKey, const FString& PropName) const;
	bool HasProperty(const asSStableKey& OwnerKey, const FString& PropName) const;

	const TArray<asSSharedCallableEntry>* FindHostCallables(const FString& QualifiedName) const;
	const TArray<asSSharedCallableEntry>* FindScriptCallables(const FString& QualifiedName) const;
	bool HasCallablesForOwner(const asSStableKey& OwnerKey) const;
	const TArray<asSSharedGlobalEntry>* FindHostGlobals(const FString& QualifiedName) const;
	const TArray<asSSharedGlobalEntry>* FindScriptGlobals(const FString& QualifiedName) const;

	TConstArrayView<asCDefinitions*> GetHostSets() const;
	TConstArrayView<asCDefinitions*> GetScriptSets() const;
	int32 GetIndexedScriptSetCount() const;
	int32 GetTotalTypeCount() const;

private:
	TSharedPtr<const asCTypeContext, ESPMode::ThreadSafe> TypeContext;
	TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> HostLayer;
	TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> ScriptLayer;
};

/**
 * Single-threaded wave builder for asCSharedSymbolIndexSnapshot.
 * Reuses the process-wide immutable HostProcess layer in O(1) and incrementally indexes
 * newly committed script asCDefinitions* in O(DeltaS) using copy-on-write on ScriptLayer.
 */
class ANGELSCRIPTCORE_API asCSharedSymbolIndex
{
public:
	explicit asCSharedSymbolIndex(TSharedRef<asCTypeContext, ESPMode::ThreadSafe> InTypeContext);

	/** Seed or attach the frozen HostProcess definition graph (O(1) via process-wide cache). */
	bool SetHostDefinitions(asCDefinitions* HostRoot);

	/**
	 * Validate and incrementally index a frozen script asCDefinitions* (plus its transitive closure).
	 * Returns false on invalid/unfrozen definitions, incompatible identity context, or duplicate type name.
	 * Optional ExcludedSets skips old definitions currently being replaced during HotReload.
	 */
	bool AppendDefinitions(asCDefinitions* Set, const TSet<const asCDefinitions*>* ExcludedSets = nullptr);

	/** Append a batch of frozen script definitions. */
	bool AppendDefinitionsBatch(TConstArrayView<asCDefinitions*> Sets, const TSet<const asCDefinitions*>* ExcludedSets = nullptr);

	/**
	 * Produce an immutable snapshot safe for lock-free concurrent reads across parallel workers.
	 * Subsequent AppendDefinitions calls will copy-on-write ScriptLayer while preserving published snapshots.
	 */
	TSharedRef<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> FreezeSnapshot() const;

	/**
	 * Rebuild ScriptLayer excluding any retired asCDefinitions* (e.g. after HotReload replacement/deletion)
	 * and optionally appending replacement sets so no dangling pointers remain in future snapshots.
	 */
	bool RebuildWithout(const TSet<asCDefinitions*>& RetiredSets, TConstArrayView<asCDefinitions*> ReplacementSets = {});

	int32 GetIndexedScriptSetCount() const;
	int32 GetAppendedSetOperationsForTesting() const { return IndexedSetOperations; }

	/** Process-wide HostProcess layer cache accessor shared with legacy asCCompilationSession fast path. */
	static TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> GetOrBuildHostLayer(
		asCDefinitions* Root,
		const TArray<asCDefinitions*>& Closure,
		const asCStableIdentityRegistry& Registry);

private:
	asCSharedSymbolIndexLayer& EnsureMutableScriptLayer();
	bool IndexDefinitionsIntoLayer(
		asCSharedSymbolIndexLayer& TargetLayer,
		const asCSharedSymbolIndexLayer* ConflictLayer,
		const TArray<asCDefinitions*>& Closure,
		bool bAllowTransportOnlyHostSkip);

	TSharedRef<asCTypeContext, ESPMode::ThreadSafe> TypeContext;
	TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> HostLayer;
	TSharedPtr<asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> ScriptLayer;
	int32 IndexedSetOperations = 0;
};

END_AS_NAMESPACE
