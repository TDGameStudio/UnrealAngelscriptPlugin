#pragma once

#include "as_compile_output.h"
#include "as_definitions.h"
#include "as_scriptengine.h"

BEGIN_AS_NAMESPACE

class ANGELSCRIPTRUNTIME_API asCEngineCompileRegistration
{
public:
	explicit asCEngineCompileRegistration(asCScriptEngine& InEngine,
		TMap<asSStableKey, std::shared_ptr<void>> InGlobalStorage = {})
		: Engine(InEngine), OwnedGlobalStorage(MoveTemp(InGlobalStorage)) {}
	asERegistrationResult Register(TArray<TUniquePtr<asCDefinitions>> Sets);
	asERegistrationResult Register(
		TArray<TUniquePtr<asCDefinitions>> Sets,
		const asCCompileOutput& Output);
	asERegistrationResult Register(
		TArray<TUniquePtr<asCDefinitions>> Sets,
		const TMap<const asCTypeInfo*, int>& PublishedTypeIds,
		const TMap<const asCScriptFunction*, int>& PublishedFunctionIds);

private:
	asCScriptEngine& Engine;
	TMap<asSStableKey, std::shared_ptr<void>> OwnedGlobalStorage;
};

END_AS_NAMESPACE
