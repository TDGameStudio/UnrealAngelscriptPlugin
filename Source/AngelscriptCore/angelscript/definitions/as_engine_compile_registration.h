#pragma once

#include "as_bytecode_image.h"
#include "as_compile_output.h"
#include "as_definitions.h"
#include "as_scriptengine.h"

BEGIN_AS_NAMESPACE

struct asSDeferredByteCodeLink
{
	TUniquePtr<asCByteCodeImage> ByteCode;
	TArray<asCScriptFunction*> Functions;
};

class ANGELSCRIPTCORE_API asCEngineCompileRegistration
{
public:
	explicit asCEngineCompileRegistration(asCScriptEngine& InEngine,
		TMap<asSStableKey, std::shared_ptr<void>> InGlobalStorage = {})
		: Engine(InEngine), OwnedGlobalStorage(MoveTemp(InGlobalStorage)) {}
	asERegistrationResult Register(TArray<TUniquePtr<asCDefinitions>> Sets);
	asERegistrationResult Register(
		TArray<TUniquePtr<asCDefinitions>> Sets,
		const asCCompileOutput& Output,
		TArray<asSDeferredByteCodeLink>* OutDeferredByteCodes = nullptr);
	asERegistrationResult Register(
		TArray<TUniquePtr<asCDefinitions>> Sets,
		const TMap<const asCTypeInfo*, int>& PublishedTypeIds,
		const TMap<const asCScriptFunction*, int>& PublishedFunctionIds,
		TArray<asSDeferredByteCodeLink>* OutDeferredByteCodes = nullptr);
	static asERegistrationResult LinkDeferredByteCode(
		asCScriptEngine& Engine,
		asSDeferredByteCodeLink&& Deferred);

private:
	asCScriptEngine& Engine;
	TMap<asSStableKey, std::shared_ptr<void>> OwnedGlobalStorage;
};

END_AS_NAMESPACE
