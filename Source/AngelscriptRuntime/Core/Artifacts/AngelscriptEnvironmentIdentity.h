#pragma once

#include "Core/Artifacts/AngelscriptArtifactReference.h"

class asCScriptEngine;
class asCScriptFunction;
class asCObjectProperty;
class asCTypeInfo;
class UClass;

// Canonical identity for application-registered AngelScript types. The
// persisted reference contains only canonical AngelScript surface data and ABI
// hashes; current Engine pointers and numeric TypeIds never cross this boundary.
class ANGELSCRIPTRUNTIME_API FAngelscriptCacheEnvironmentIdentity final
{
public:
	// Enumerates only the functions that are reachable from the Engine's
	// current application-registration surface. scriptFunctions is an ID/history
	// table and can retain removed config-group functions while external
	// references are alive, so environment scans must not use it as a registry.
	static void CollectCurrentRegisteredFunctions(
		const asCScriptEngine& Engine,
		TArray<asCScriptFunction*>& OutFunctions);

	static bool TryBuildTypeReference(
		const asCTypeInfo& Type,
		FAngelscriptArtifactReference& OutReference);

	static bool TryBuildFunctionReference(
		const asCScriptFunction& Function,
		FAngelscriptArtifactReference& OutReference);

	static bool TryBuildPropertyReference(
		const asCTypeInfo& OwnerType,
		const asCObjectProperty& Property,
		FAngelscriptArtifactReference& OutReference);

	static bool TryBuildCodeRootReference(
		const UClass& CodeRoot,
		FAngelscriptArtifactReference& OutReference);
};
