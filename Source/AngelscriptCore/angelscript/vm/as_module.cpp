/*
   AngelCode Scripting Library
   Copyright (c) 2003-2018 Andreas Jonsson

   This software is provided 'as-is', without any express or implied
   warranty. In no event will the authors be held liable for any
   damages arising from the use of this software.

   Permission is granted to anyone to use this software for any
   purpose, including commercial applications, and to alter it and
   redistribute it freely, subject to the following restrictions:

   1. The origin of this software must not be misrepresented; you
      must not claim that you wrote the original software. If you use
      this software in a product, an acknowledgment in the product
      documentation would be appreciated but is not required.

   2. Altered source versions must be plainly marked as such, and
      must not be misrepresented as being the original software.

   3. This notice may not be removed or altered from any source
      distribution.

   The original version of this library can be located at:
   http://www.angelcode.com/angelscript/

   Andreas Jonsson
   andreas@angelcode.com
*/



//
// as_module.cpp
//
// A class that holds a script module
//

#include "as_module.h"
#include "as_config.h"
#include <stdio.h>
#include "as_builder.h"
#include "as_scriptengine.h"
#include "as_context.h"
#include "as_restore.h"
#include "as_texts.h"
#include "as_debug.h"
#include "Misc/ScopeLock.h"
#include "HAL/PlatformAtomics.h"
//WILL-EDIT
#include "as_scriptobject.h"

BEGIN_AS_NAMESPACE

#if 0 // Preserved dormant Canonical AST publication; not a supported configuration path.
static bool SealCanonicalASTForPublication(asCASTContext& context, asCScriptEngine* engine, const asCString& moduleName)
{
	if( context.IsPublishable() )
	{
		return true;
	}

	const int sealStatus = context.Seal();
	if( sealStatus == asAST_VERIFY_OK )
	{
		return true;
	}

	// Seal intentionally exposes only the verifier category. Re-run the same
	// read-only verification on failure so the compiler diagnostic preserves the
	// exact violated invariant and compact source range before the rejected AST
	// is destroyed.
	asSAstVerifyResult verifyResult;
	const int verifyStatus = asCASTVerify(context, verifyResult);
	asCString message;
	message.Format(
		"Canonical AST publication rejected module='%s' seal-status=%d verify-status=%d category=%d detail='%s' file=%u begin=%u end=%u",
		moduleName.AddressOf() ? moduleName.AddressOf() : "",
		sealStatus,
		verifyStatus,
		(int)verifyResult.category,
		verifyResult.detail.AddressOf() ? verifyResult.detail.AddressOf() : "",
		(unsigned int)verifyResult.range.begin.fileID,
		(unsigned int)verifyResult.range.begin.offset,
		(unsigned int)verifyResult.range.end.offset);
	if( engine )
	{
		engine->WriteMessage(moduleName.AddressOf(), 0, 0, asMSGTYPE_ERROR, message.AddressOf());
	}
	printf("%s\n", message.AddressOf());
	return false;
}
#endif

asCRuntimeTypeGeneration::asCRuntimeTypeGeneration()
	: retiredOwner(0)
	, retired(0)
{
	refCount.set(1);
}

asCRuntimeTypeGeneration::~asCRuntimeTypeGeneration()
{
	if( retiredOwner )
	{
		asDELETE(retiredOwner, asCModule);
		retiredOwner = 0;
	}
}

asCRuntimeTypeGeneration* asCRuntimeTypeGeneration::Create(
	asCScriptEngine* engine,
	const char* moduleName)
{
	if( engine == 0 )
		return 0;
	asCRuntimeTypeGeneration* const generation =
		asNEW(asCRuntimeTypeGeneration);
	if( generation == 0 )
		return 0;
	generation->retiredOwner = asNEW(asCModule)(moduleName, engine);
	if( generation->retiredOwner == 0 )
	{
		asDELETE(generation, asCRuntimeTypeGeneration);
		return 0;
	}
	return generation;
}

int asCRuntimeTypeGeneration::AddRef()
{
	return refCount.atomicInc();
}

int asCRuntimeTypeGeneration::Release()
{
	const int result = refCount.atomicDec();
	if( result == 0 )
		asDELETE(this, asCRuntimeTypeGeneration);
	return result;
}

void asCRuntimeTypeGeneration::Retire(asCModule& source)
{
	asASSERT(retiredOwner != 0);
	asASSERT(!IsRetired());
	if( retiredOwner == 0 || IsRetired() )
		return;
	source.TransferExecutableGenerationTo(*retiredOwner);
	FPlatformAtomics::InterlockedExchange(&retired, 1);
}

bool asCRuntimeTypeGeneration::IsRetired() const
{
	return FPlatformAtomics::InterlockedCompareExchange(
		&retired, 0, 0) != 0;
}

asIScriptFunction*
asCRuntimeTypeGeneration::GetRetiredFunctionByDecl(
	const char* declaration) const
{
	return IsRetired() && retiredOwner && declaration
		? retiredOwner->GetFunctionByDecl(declaration) : 0;
}


// internal
asCModule::asCModule(const char *name, asCScriptEngine *engine)
{
	this->name     = name;
	this->engine   = engine;

	userData = 0;
	builder = 0;
	buildArtifactInvocationCallback = 0;
	buildArtifactInvocationUserData = 0;
	buildArtifactRestoreCallback = 0;
	buildArtifactRestoreUserData = 0;
	buildArtifactCompileResultCallback = 0;
	buildArtifactCompileResultUserData = 0;
	isGlobalVarInitialized = false;
	astRetentionPolicy = asAST_DISCARD_AFTER_CODEGEN;
	astRetentionFrozen = false;
	astGeneration = 0;
	astSnapshot = 0;
	runtimeTypeGeneration = 0;
	lastBytecodePublisher = asBYTECODE_PUBLISHER_NONE;
	lastLegacyCompilerInvocationCount = 0;
	lastCreateDataTypeFromNodeCount = 0;
	lastCanonicalCodeGenAstDigest = 0;
	hasLastCanonicalCodeGenAstDigest = false;
#if WITH_ANGELSCRIPT_UNITTESTS
	testCanonicalSnapshotPreparationFailure = 0;
#endif

	accessMask = 1;

	defaultNamespace = engine->nameSpaces[0];
}

void asCModule::SetBuildArtifactCompileResultCallback(
	asBUILDARTIFACTCOMPILERESULTCALLBACK_t callback,
	void *callbackUserData)
{
	buildArtifactCompileResultCallback = callback;
	buildArtifactCompileResultUserData = callbackUserData;
}

void asCModule::SetBuildArtifactInvocationCallback(
	asBUILDARTIFACTINVOCATIONCALLBACK_t callback,
	void *callbackUserData)
{
	buildArtifactInvocationCallback = callback;
	buildArtifactInvocationUserData = callbackUserData;
}

void asCModule::SetBuildArtifactRestoreCallback(
	asBUILDARTIFACTRESTORECALLBACK_t callback,
	void *callbackUserData)
{
	buildArtifactRestoreCallback = callback;
	buildArtifactRestoreUserData = callbackUserData;
}

// internal
asCModule::~asCModule()
{
	if( runtimeTypeGeneration )
		RetireCanonicalRuntimeTypeGeneration();
	else
		InternalReset();
	ReleaseCanonicalASTSnapshot();
	ClearImports();

	// The builder is not removed by InternalReset because it holds the script
	// sections that will be built, so we need to explictly remove it now if it exists
	if( builder )
	{
		asDELETE(builder,asCBuilder);
		builder = 0;
	}

	if( engine )
	{
		// Clean the user data
		for( asUINT n = 0; n < userData.GetLength(); n += 2 )
		{
			if( userData[n+1] )
			{
				for( asUINT c = 0; c < engine->cleanModuleFuncs.GetLength(); c++ )
					if( engine->cleanModuleFuncs[c].type == userData[n] )
						engine->cleanModuleFuncs[c].cleanFunc(this);
			}
		}
	}
}

// interface
void asCModule::Discard()
{
	// Reset the global variables already so that no object in the global variables keep the module alive forever.
	// If any live object tries to access the global variables during clean up they will fail with a script exception,
	// so the application must keep that in mind before discarding a module.
	CallExit();

	// A discarded module is no longer an authoritative source of native entry
	// points. Retire its complete JIT Bindings immediately even when external
	// references keep the script functions alive for interpreted execution.
	asSJITFunctionBinding emptyBinding;
	for( asUINT n = 0; n < scriptFunctions.GetLength(); n++ )
		if( scriptFunctions[n] )
			scriptFunctions[n]->SetJITBinding(emptyBinding);

	// Keep a local copy of the engine pointer, because once the module is moved do the discarded
	// pile, it is possible that another thread might discard it while we are still in here. So no
	// further access to members may be done after that
	asCScriptEngine *lEngine = engine;
	discarded = true;

	// Instead of deleting the module immediately, move it to the discarded pile
	// This will turn it invisible to the application, yet keep it alive until all
	// external references to its entities have been released.
	lEngine->scriptModulesByName.Remove(this);
}

// interface
void *asCModule::SetUserData(void *data, asPWORD type)
{
	// As a thread might add a new new user data at the same time as another
	// it is necessary to protect both read and write access to the userData member
	// It is not intended to store a lot of different types of userdata,
	// so a more complex structure like a associative map would just have
	// more overhead than a simple array.
	for( asUINT n = 0; n < userData.GetLength(); n += 2 )
	{
		if( userData[n] == type )
		{
			void *oldData = reinterpret_cast<void*>(userData[n+1]);
			userData[n+1] = reinterpret_cast<asPWORD>(data);

			RELEASEEXCLUSIVE(engine->engineRWLock);

			return oldData;
		}
	}

	userData.PushLast(type);
	userData.PushLast(reinterpret_cast<asPWORD>(data));

	return 0;
}

// interface
void *asCModule::GetUserData(asPWORD type) const
{
	// There may be multiple threads reading, but when
	// setting the user data nobody must be reading.
	for( asUINT n = 0; n < userData.GetLength(); n += 2 )
	{
		if( userData[n] == type )
		{
			void *ud = reinterpret_cast<void*>(userData[n+1]);
			return ud;
		}
	}

	return 0;
}

// interface
asIScriptEngine *asCModule::GetEngine() const
{
	return engine;
}

// interface
void asCModule::SetName(const char *in_name)
{
	engine->scriptModulesByName.Remove(this);
	name = in_name;
	engine->scriptModulesByName.Add(this);
}

// interface
const char *asCModule::GetName() const
{
	return name.AddressOf();
}

// interface
const char *asCModule::GetDefaultNamespace() const
{
	return defaultNamespace->name.AddressOf();
}

// interface
int asCModule::SetDefaultNamespace(const char *nameSpace)
{
	if( nameSpace == 0 )
		return asINVALID_ARG;
	asCArray<asCString> nsStrings;
	const int parsed = engine->ParseNamespace(nameSpace, nsStrings);
	if( parsed < 0 )
		return parsed;
	for( asUINT n = 0; n < nsStrings.GetLength(); n++ )
		defaultNamespace = engine->AddNameSpace(nsStrings[n].AddressOf());
	return 0;
#if 0 // Preserved dormant tokenizer-backed namespace scan.

	asCString ns = nameSpace;
	if( ns != "" )
	{
		// Make sure the namespace is composed of alternating identifier and ::
		size_t pos = 0;
		bool expectIdentifier = true;
		size_t len;
		eTokenType t = ttIdentifier;

		for( ; pos < ns.GetLength(); pos += len )
		{
			t = engine->tok.GetToken(ns.AddressOf() + pos, ns.GetLength() - pos, &len);
			if( (expectIdentifier && t != ttIdentifier) || (!expectIdentifier && t != ttScope) )
				return asINVALID_DECLARATION;

			expectIdentifier = !expectIdentifier;
		}

		// If the namespace ends with :: then strip it off
		if( t == ttScope )
			ns.SetLength(ns.GetLength()-2);
	}

	defaultNamespace = engine->AddNameSpace(ns.AddressOf());

	return 0;
#endif
}

// interface
int asCModule::AddScriptSection(const char *in_name, const char *in_code, size_t in_codeLength, int in_lineOffset)
{
	UNUSED_VAR(in_name);
	UNUSED_VAR(in_code);
	UNUSED_VAR(in_codeLength);
	UNUSED_VAR(in_lineOffset);
	return asNOT_SUPPORTED;
#if 0
#ifdef AS_NO_COMPILER
	UNUSED_VAR(in_name);
	UNUSED_VAR(in_code);
	UNUSED_VAR(in_codeLength);
	UNUSED_VAR(in_lineOffset);
	return asNOT_SUPPORTED;
#else
	if( !builder )
	{
		builder = asNEW(asCBuilder)(engine, this);
		if( builder == 0 )
			return asOUT_OF_MEMORY;
	}

	return builder->AddCode(in_name, in_code, (int)in_codeLength, in_lineOffset, (int)engine->GetScriptSectionNameIndex(in_name ? in_name : ""), engine->ep.copyScriptSections);
#endif
#endif
}

// internal: add one processed section and its pointer-free provenance before
// parsing. The public asIScriptModule ABI intentionally remains unchanged.
int asCModule::AddScriptSectionWithSourceProvenance(
	const char *in_name,
	const char *in_code,
	size_t in_codeLength,
	int in_lineOffset,
	const asSSourceProvenanceRange *ranges,
	asUINT rangeCount)
{
	UNUSED_VAR(in_name);
	UNUSED_VAR(in_code);
	UNUSED_VAR(in_codeLength);
	UNUSED_VAR(in_lineOffset);
	UNUSED_VAR(ranges);
	UNUSED_VAR(rangeCount);
	return asNOT_SUPPORTED;
#if 0
#ifdef AS_NO_COMPILER
	UNUSED_VAR(in_name);
	UNUSED_VAR(in_code);
	UNUSED_VAR(in_codeLength);
	UNUSED_VAR(in_lineOffset);
	UNUSED_VAR(ranges);
	UNUSED_VAR(rangeCount);
	return asNOT_SUPPORTED;
#else
	if( !builder )
	{
		builder = asNEW(asCBuilder)(engine, this);
		if( builder == 0 )
			return asOUT_OF_MEMORY;
	}

	const int result = builder->AddCode(
		in_name,
		in_code,
		(int)in_codeLength,
		in_lineOffset,
		(int)engine->GetScriptSectionNameIndex(in_name ? in_name : ""),
		engine->ep.copyScriptSections);
	if( result < 0 )
		return result;

	asCScriptCode *script = builder->scripts[builder->scripts.GetLength() - 1];
	if( !script->SetSourceProvenanceRanges(ranges, rangeCount) )
	{
		builder->scripts.PopLast();
		asDELETE(script, asCScriptCode);
		return asINVALID_ARG;
	}
	return asSUCCESS;
#endif
#endif
}

// internal
void asCModule::JITCompile()
{
	asIJITCompiler *jit = engine->GetJITCompiler();
	if( !jit )
		return;

	for (unsigned int i = 0; i < scriptFunctions.GetLength(); i++)
		scriptFunctions[i]->JITCompile();
}

// interface
int asCModule::Build()
{
	return asNOT_SUPPORTED;
#if 0 // Preserved dormant Canonical/legacy compile; not a supported configuration path.
#ifdef AS_NO_COMPILER
	return asNOT_SUPPORTED;
#else
	TimeIt("asCModule::Build");

	// Don't allow the module to be rebuilt if there are still
	// external references that will need the previous code
	// TODO: interface: The asIScriptModule must have a method for querying if the module is used
	if( HasExternalReferences(false) )
	{
		engine->WriteMessage("", 0, 0, asMSGTYPE_ERROR, TXT_MODULE_IS_IN_USE);
		return asMODULE_IS_IN_USE;
	}

	// Only one thread may build at one time
	// TODO: It should be possible to have multiple threads perform compilations
	int r = engine->RequestBuild();
	if( r < 0 )
		return r;

	engine->PrepareEngine();
	if( engine->configFailed )
	{
		engine->WriteMessage("", 0, 0, asMSGTYPE_ERROR, TXT_INVALID_CONFIGURATION);
		engine->BuildCompleted();
		return asINVALID_CONFIGURATION;
	}

	astRetentionFrozen = true;
	ResetLegacyCompilerInvocationCount();
	ResetCreateDataTypeFromNodeCount();
	const bool isCanonicalBuild = engine->GetCompilerPipeline() == asCOMPILER_PIPELINE_CANONICAL;

	// The legacy pipeline keeps its original destructive build contract. The
	// canonical path instead stages the new semantic/code generation owner so a
	// rejected replacement cannot erase the last working module generation.
	if( !isCanonicalBuild )
		ResetExecutableGenerationForReplacement();

	if( !builder )
	{
		if( isCanonicalBuild )
			ResetExecutableGenerationForReplacement();
		engine->BuildCompleted();
		return asSUCCESS;
	}

	asCModule* canonicalCandidate = 0;
	asCASTSnapshot* preparedCanonicalSnapshot = 0;
	if( isCanonicalBuild )
	{
		canonicalCandidate = asNEW(asCModule)(name.AddressOf(), engine);
		if( canonicalCandidate == 0 )
		{
			engine->BuildCompleted();
			return asOUT_OF_MEMORY;
		}
		PrepareCanonicalBuildCandidate(*canonicalCandidate);
		r = canonicalCandidate->EnsureCanonicalRuntimeTypeGeneration();
		if( r < 0 )
		{
			asDELETE(canonicalCandidate, asCModule);
			engine->BuildCompleted();
			return r;
		}
		RemoveTypesAndGlobalsFromEngineAvailability();
		builder->module = canonicalCandidate;
	}

	r = builder->BuildParallelParseScripts();
	if( isCanonicalBuild )
	{
		if( r >= 0 )
		{
			r = builder->SealCanonicalAST();
			if( r < 0 )
			{
				printf("Canonical Seal failed r=%d\n", r);
			}
		}
		asCASTContext* pending = builder->TakeCanonicalAST();
		if( r >= 0 && pending == 0 )
		{
			r = asINVALID_CONFIGURATION;
		}
		if( r >= 0 && astRetentionPolicy == asAST_RETAIN_SNAPSHOT )
		{
			r = PrepareCanonicalASTSnapshot(
				pending,
				canonicalCandidate->runtimeTypeGeneration,
				preparedCanonicalSnapshot);
		}
		const asCASTContext* const shadowContext = pending
			? pending
			: (preparedCanonicalSnapshot
				? preparedCanonicalSnapshot->GetContext() : 0);
		if( r >= 0 )
		{
			asCBytecodeCodeGen codegen;
			if( shadowContext == 0 )
				r = asINVALID_CONFIGURATION;
			else
				r = codegen.Generate(*shadowContext, canonicalCandidate);
			if( r != 0 )
			{
				asCString msg;
				const asCString& detail = codegen.GetFailureDetail();
				if( detail.GetLength() )
					msg.Format("Canonical CodeGen failed code=%d line=%d: %s", r, codegen.GetLastFailLine(), detail.AddressOf());
				else
					msg.Format("Canonical CodeGen failed code=%d line=%d", r, codegen.GetLastFailLine());
				engine->WriteMessage(
					codegen.GetFailureSection().AddressOf()
						? codegen.GetFailureSection().AddressOf()
						: "",
					codegen.GetFailureRow(),
					codegen.GetFailureColumn(),
					asMSGTYPE_ERROR,
					msg.AddressOf());
				printf("%s\n", msg.AddressOf());
				if( r > 0 )
				{
					r = asERROR;
				}
			}
		}
#if WITH_ANGELSCRIPT_UNITTESTS
		if( r >= 0 && builder != 0 && canonicalCandidate != 0 )
		{
			builder->ApplyTestShadowRuntimeFinalPerturbation(*canonicalCandidate);
		}
#endif
		if( r >= 0 && shadowContext != 0 && canonicalCandidate != 0 )
		{
			r = asCASTValidateBuilderShadowIdentity(
				*shadowContext, *canonicalCandidate, engine);
		}
		asDELETE(builder, asCBuilder);
		builder = 0;
		if( r < 0 )
		{
			if( pending )
				asDELETE(pending, asCASTContext);
			asDELETE(canonicalCandidate, asCModule);
			if( preparedCanonicalSnapshot )
				preparedCanonicalSnapshot->Release();
			RestoreTypesAndGlobalsToEngineAvailability();
			engine->BuildCompleted();
			return r;
		}
		// Publish the executable owner and the public snapshot-current marker
		// under the same lock used by AcquireASTSnapshot(). Without this critical
		// section a reader could acquire generation A while it was still marked
		// current after A's executable/type owner had already retired and B had
		// become the module lookup target.
		asCASTSnapshot* previousCanonicalSnapshot = 0;
		const bool hasPreparedCanonicalSnapshot =
			preparedCanonicalSnapshot != 0;
		{
			FScopeLock SnapshotLock(&astSnapshotLock);
			if( runtimeTypeGeneration )
				RetireCanonicalRuntimeTypeGeneration();
			else
				InternalReset();
			PromoteCanonicalBuildCandidate(*canonicalCandidate);

			previousCanonicalSnapshot = astSnapshot;
			astSnapshot = preparedCanonicalSnapshot;
			preparedCanonicalSnapshot = 0;
			if( astSnapshot )
			{
				++astGeneration;
				astSnapshot->SetCurrentGeneration(true);
			}
			if( previousCanonicalSnapshot )
				previousCanonicalSnapshot->SetCurrentGeneration(false);
		}
		if( previousCanonicalSnapshot )
			previousCanonicalSnapshot->Release();
		asDELETE(canonicalCandidate, asCModule);
		if( pending )
			AdoptPendingCanonicalAST(pending);
		JITCompile();
		engine->PrepareEngine();
		engine->BuildCompleted();
		if( r >= 0 && !hasPreparedCanonicalSnapshot )
			PublishCanonicalASTSnapshot();
		if( r >= 0 && engine->ep.initGlobalVarsAfterBuild )
			r = ResetGlobalVars(0);
		return r;
	}
	if( r >= 0 )
		r = builder->BuildGenerateTypes();
	if( r >= 0 )
		r = builder->BuildGenerateFunctions();
	if( r >= 0 )
		r = builder->BuildLayoutClasses();
	if( r >= 0 )
		builder->BuildAllocateGlobalVariables();
	if( r >= 0 )
		r = builder->BuildLayoutFunctions();
	if( r >= 0 )
		r = builder->BuildCompileCode();
	if( r >= 0 && builder->canonicalAST != 0 )
	{
		// A retained LEGACY comparison snapshot is still a Canonical AST product.
		// Finalize class layout/lifecycle facts and seal it through the same Sema
		// boundary used by the canonical compiler before handing it to publication.
		// This does not route LEGACY bytecode generation through Canonical CodeGen;
		// it prevents AST tests and debug tools from observing a sealed half-product.
		r = builder->SealCanonicalAST();
	}
	AdoptPendingCanonicalAST(builder->TakeCanonicalAST());
	asDELETE(builder,asCBuilder);
	builder = 0;

	if( r < 0 )
	{
		// Reset module again
		InternalReset();

		engine->BuildCompleted();
		return r;
	}

	JITCompile();

	engine->PrepareEngine();

#ifdef AS_DEBUG
	// Verify that there are no unwanted gaps in the scriptFunctions array.
	for( asUINT n = 1; n < engine->scriptFunctions.GetLength(); n++ )
	{
		int id = n;
		if( engine->scriptFunctions[n] == 0 && !engine->freeScriptFunctionIds.Exists(id) )
			asASSERT( false );
	}
#endif

	engine->BuildCompleted();

	if( r >= 0 )
		PublishCanonicalASTSnapshot();

	// Initialize global variables
	if( r >= 0 && engine->ep.initGlobalVarsAfterBuild )
		r = ResetGlobalVars(0);

	return r;
#endif
#endif
}

// interface
int asCModule::ResetGlobalVars(asIScriptContext *ctx)
{
	if( isGlobalVarInitialized )
		CallExit();

	return CallInit(ctx);
}

// interface
asIScriptFunction *asCModule::GetFunctionByIndex(asUINT index) const
{
	if (index >= globalFunctionList.GetLength())
		return nullptr;
	return globalFunctionList[index];
}

asCGlobalProperty* asCModule::InitializingGlobalProperty = nullptr;

// internal
int asCModule::CallInit(asIScriptContext *myCtx)
{
	if( isGlobalVarInitialized )
		return asERROR;

	// Each global variable needs to be cleared individually
	for (asUINT n = 0; n < scriptGlobalsList.GetLength(); ++n)
	{
		asCGlobalProperty *desc = scriptGlobalsList[n];

		// Don't need to initialize pure constant globals, they already got the right value
		// when they were compiled.
		if (desc->isPureConstant)
			continue;

		memset(desc->GetAddressOfValue(), 0, sizeof(asDWORD)*desc->type.GetSizeOnStackDWords());
	}

	// Call the init function for each of the global variables
	asIScriptContext *ctx = myCtx;
	int r = asEXECUTION_FINISHED;
	for (asUINT n = 0; n < scriptGlobalsList.GetLength(); ++n)
	{
		asCGlobalProperty *desc = scriptGlobalsList[n];

		// Don't need to initialize pure constant globals, they already got the right value
		// when they were compiled.
		if (desc->isPureConstant)
			continue;

		// If the variable is default initialized, just call the default constructor
		if (desc->isDefaultInit)
		{
			if (desc->type.IsObject())
			{
				TGuardValue ScopeGlobalProperty(InitializingGlobalProperty, desc);

				void** Address = (void**)desc->GetAddressOfValue();
				*Address = engine->CallAlloc((asCObjectType*)desc->type.GetTypeInfo());
				ScriptObjectDefaultConstructor((asCObjectType*)desc->type.GetTypeInfo(), engine, *Address);
			}

			continue;
		}

		if( desc->GetInitFunc() )
		{
			TGuardValue ScopeGlobalProperty(InitializingGlobalProperty, desc);

			if( ctx == 0 )
			{
				ctx = engine->RequestContext();
				if( ctx == 0 )
					break;
			}

			r = ctx->Prepare(desc->GetInitFunc());
			if( r >= 0 )
			{
				r = ctx->Execute();
				if( r != asEXECUTION_FINISHED )
				{
					asCString msg;
					msg.Format(TXT_FAILED_TO_INITIALIZE_s, desc->name.AddressOf());
					asCScriptFunction *func = desc->GetInitFunc();

					engine->WriteMessage(func->scriptData->scriptSectionIdx >= 0 ? engine->scriptSectionNames[func->scriptData->scriptSectionIdx]->AddressOf() : "",
										 func->GetLineNumber(0, 0) & 0xFFFFF,
										 func->GetLineNumber(0, 0) >> 20,
										 asMSGTYPE_ERROR,
										 msg.AddressOf());

					if( r == asEXECUTION_EXCEPTION )
					{
						const asIScriptFunction *function = ctx->GetExceptionFunction();

						msg.Format(TXT_EXCEPTION_s_IN_s, ctx->GetExceptionString(), function->GetDeclaration());

						engine->WriteMessage(function->GetScriptSectionName(),
											 ctx->GetExceptionLineNumber(),
											 0,
											 asMSGTYPE_INFORMATION,
											 msg.AddressOf());
					}
				}
			}
		}
	}

	if( ctx && !myCtx )
	{
		engine->ReturnContext(ctx);
		ctx = 0;
	}

	// Even if the initialization failed we need to set the
	// flag that the variables have been initialized, otherwise
	// the module won't free those variables that really were
	// initialized.
	isGlobalVarInitialized = true;

	if( r != asEXECUTION_FINISHED )
		return asINIT_GLOBAL_VARS_FAILED;

	return asSUCCESS;
}

// internal
void asCModule::UninitializeGlobalProp(asCGlobalProperty *prop)
{
	if (prop == 0) 
		return;

	if (prop->type.IsObject())
	{
		void **obj = (void**)prop->GetAddressOfValue();
		if (*obj)
		{
			asCObjectType *ot = CastToObjectType(prop->type.GetTypeInfo());

			if (ot->flags & asOBJ_REF)
			{
				asASSERT((ot->flags & asOBJ_NOCOUNT) || ot->beh.release);
				if (ot->beh.release)
					engine->CallObjectMethod(*obj, ot->beh.release);
			}
			else if (ot->flags & asOBJ_SCRIPT_OBJECT)
			{
				(*(asIScriptObject**)obj)->CallDestructor(ot);
				engine->CallFree(*obj);
			}
			else
			{
				if (ot->beh.destruct)
					engine->CallObjectMethod(*obj, ot->beh.destruct);

				engine->CallFree(*obj);
			}

			// Set the address to 0 as someone might try to access the variable afterwards
			*obj = 0;
		}
	}
	else if (prop->type.IsCallableType())
	{
		asCScriptFunction **func = (asCScriptFunction**)prop->GetAddressOfValue();
		if (*func)
		{
			(*func)->Release();
			*func = 0;
		}
	}
}

// internal
void asCModule::CallExit()
{
	if( !isGlobalVarInitialized ) return;

	for (asUINT n = 0; n < scriptGlobalsList.GetLength(); ++n)
	{
		asCGlobalProperty *desc = scriptGlobalsList[n];
		UninitializeGlobalProp(desc);
	}

	isGlobalVarInitialized = false;
}

// internal
bool asCModule::HasExternalReferences(bool shuttingDown)
{
	// Check all entities in the module for any external references.
	// If there are any external references the module cannot be deleted yet.

	for (asUINT n = 0; n < scriptGlobalsList.GetLength(); ++n)
	{
		asCGlobalProperty *desc = scriptGlobalsList[n];

		if (desc->GetInitFunc() && desc->GetInitFunc()->externalRefCount.get())
		{
			if( !shuttingDown )
				return true;
			else
			{
				asCString msg;
				msg.Format(TXT_EXTRNL_REF_TO_MODULE_s, name.AddressOf());
				engine->WriteMessage("", 0, 0, asMSGTYPE_WARNING, msg.AddressOf());

				// TODO: Use a better error message
				asCString tmpName = "init " + desc->name;
				msg.Format(TXT_PREV_FUNC_IS_NAMED_s_TYPE_IS_d, tmpName.AddressOf(), desc->GetInitFunc()->GetFuncType());
				engine->WriteMessage("", 0, 0, asMSGTYPE_INFORMATION, msg.AddressOf());
			}
		}
	}

	for (asUINT n = 0; n < scriptFunctions.GetLength(); n++)
	{
		asCScriptFunction *func = scriptFunctions[n];
		if (func && func->externalRefCount.get())
		{


			if (!shuttingDown)
				return true;
			else
			{
				asCString msg;
				msg.Format(TXT_EXTRNL_REF_TO_MODULE_s, name.AddressOf());
				engine->WriteMessage("", 0, 0, asMSGTYPE_WARNING, msg.AddressOf());

				msg.Format(TXT_PREV_FUNC_IS_NAMED_s_TYPE_IS_d, scriptFunctions[n]->GetName(), scriptFunctions[n]->GetFuncType());
				engine->WriteMessage("", 0, 0, asMSGTYPE_INFORMATION, msg.AddressOf());
			}
		}
	}

	for (asUINT n = 0; n < classTypes.GetLength(); n++)
	{
		asCObjectType *obj = classTypes[n];
		if (obj && obj->externalRefCount.get())
		{


			if (!shuttingDown)
				return true;
			else
			{
				asCString msg;
				msg.Format(TXT_EXTRNL_REF_TO_MODULE_s, name.AddressOf());
				engine->WriteMessage("", 0, 0, asMSGTYPE_WARNING, msg.AddressOf());

				msg.Format(TXT_PREV_TYPE_IS_NAMED_s, classTypes[n]->GetName());
				engine->WriteMessage("", 0, 0, asMSGTYPE_INFORMATION, msg.AddressOf());
			}
		}
	}

	for (asUINT n = 0; n < callableTypes.GetLength(); n++)
	{
		asCCallableType *func = callableTypes[n];
		if (func && func->externalRefCount.get())
		{


			if (!shuttingDown)
				return true;
			else
			{
				asCString msg;
				msg.Format(TXT_EXTRNL_REF_TO_MODULE_s, name.AddressOf());
				engine->WriteMessage("", 0, 0, asMSGTYPE_WARNING, msg.AddressOf());

				msg.Format(TXT_PREV_FUNC_IS_NAMED_s_TYPE_IS_d, callableTypes[n]->GetName(), callableTypes[n]->callableSignature->GetFuncType());
				engine->WriteMessage("", 0, 0, asMSGTYPE_INFORMATION, msg.AddressOf());
			}
		}
	}

	return false;
}

// internal
void asCModule::InternalReset()
{
	lastBytecodePublisher = asBYTECODE_PUBLISHER_NONE;
	ResetLastCanonicalCodeGenAstDigest();
	CallExit();
	RemoveTypesAndGlobalsFromEngineAvailability();

	asUINT n;

	// Remove all global functions
	globalFunctions.EraseAll();
	globalFunctionList.SetLength(0);

	// Destroy the internals of the global properties here, but do not yet remove them from the
	// engine, because functions need the engine's varAddressMap to get to the property. If the
	// property is removed already, it may leak as the refCount doesn't reach 0.
	for( n = 0; n < scriptGlobalsList.GetLength(); n++ )
	{
		scriptGlobalsList[n]->DestroyInternal();
	}

	UnbindAllImportedFunctions();

	// Free bind information
	for( n = 0; n < bindInformations.GetLength(); n++ )
	{
		if( bindInformations[n] )
		{
			bindInformations[n]->importedFunctionSignature->ReleaseInternal();

			asDELETE(bindInformations[n], sBindInfo);
		}
	}
	bindInformations.SetLength(0);

	// Free declared types, including classes, typedefs, and enums
	TArray<asCObjectType*> oldTemplateInstances = MoveTemp(templateInstances);
	templateInstances.Empty();

	for(asCObjectType* TemplateInstance : oldTemplateInstances)
	{
		engine->DiscardTemplateInstance(TemplateInstance);
		TemplateInstance->ReleaseInternal();
	}

	for( n = 0; n < classTypes.GetLength(); n++ )
	{
		asCObjectType *type = classTypes[n];
		if (!type)
		{
			continue;
		}
		// Definition-owned types stay in asCDefinitions until RetireExternalDefinitions.
		if (type->GetDefinitions())
		{
			type->module = 0;
			continue;
		}

		// Remove the type from the engine
		// Release it from the module
		type->DestroyInternal();
		type->module = 0;
		type->ReleaseInternal();
	}
	classTypes.SetLength(0);
	for( n = 0; n < enumTypes.GetLength(); n++ )
	{
		asCEnumType *type = enumTypes[n];
		if (!type)
		{
			continue;
		}
		if (type->GetDefinitions())
		{
			type->module = 0;
			continue;
		}
		// Remove the type from the engine
		// Release it from the module
		type->module = 0;
		type->ReleaseInternal();
	}
	enumTypes.SetLength(0);
	for( n = 0; n < typeDefs.GetLength(); n++ )
	{
		asCTypedefType *type = typeDefs[n];
		if (!type)
		{
			continue;
		}
		if (type->GetDefinitions())
		{
			type->module = 0;
			continue;
		}

		type->DestroyInternal();
		// Release it from the module
		type->module = 0;
		type->ReleaseInternal();
	}
	typeDefs.SetLength(0);

	// Free funcdefs
	for( n = 0; n < callableTypes.GetLength(); n++ )
	{
		asCCallableType *func = callableTypes[n];
		asASSERT(func);
		if (func->GetDefinitions())
		{
			func->module = 0;
			continue;
		}
		func->DestroyInternal();
		engine->RemoveCallableType(func);
		func->module = 0;
		func->ReleaseInternal();
	}
	callableTypes.SetLength(0);

	// Then release the functions
	for( n = 0; n < scriptFunctions.GetLength(); n++ )
	{
		asCScriptFunction *func = scriptFunctions[n];
		if (func->GetDefinitions())
		{
			func->module = 0;
			continue;
		}
		func->DestroyInternal();
		func->module = 0;
		func->ReleaseInternal();
	}
	scriptFunctions.SetLength(0);

	// Now remove and release the global properties as there are no more references to them
	for( n = 0; n < scriptGlobalsList.GetLength(); n++ )
	{
		if (scriptGlobalsList[n]->refCount.get() == 1)
			engine->RemoveGlobalProperty(scriptGlobalsList[n]->id);
		scriptGlobalsList[n]->Release();
	}
	scriptGlobals.EraseAll();
	scriptGlobalsList.SetLength(0);

	asASSERT( IsEmpty() );
}

// interface
asIScriptFunction *asCModule::GetFunctionByName(const char *in_name) const
{
	auto FindInModule = [in_name](const asCModule& Module, const asSNameSpace* Namespace) -> asCScriptFunction*
	{
		if (auto* Function = Module.globalFunctions.FindFirst(in_name, Namespace)) return Function;
		// Immutable definitions keep their own namespace objects.
		for (asUINT Index = 0; Index < Module.globalFunctionList.GetLength(); ++Index)
		{
			auto* Function = Module.globalFunctionList[Index];
			if (Function && Function->GetDefinitions() && Function->name == in_name
				&& Function->nameSpace && Namespace && Function->nameSpace->name == Namespace->name) return Function;
		}
		return nullptr;
	};
	for (asSNameSpace* Namespace = defaultNamespace; Namespace; Namespace = engine->GetParentNameSpace(Namespace))
	{
		if (auto* Function = FindInModule(*this, Namespace)) return Function;
		for (asUINT Index = 0; Index < importedModules.GetLength(); ++Index)
			if (auto* Function = FindInModule(*importedModules[Index], Namespace)) return Function;
	}
	return nullptr;
}

// interface
asUINT asCModule::GetImportedFunctionCount() const
{
	return (asUINT)bindInformations.GetLength();
}

// interface
int asCModule::GetImportedFunctionIndexByDecl(const char *decl) const
{
	(void)decl;
	return asNO_FUNCTION;
#if 0 // Preserved dormant declaration-string parser.
	asCBuilder bld(engine, const_cast<asCModule*>(this));

	// Don't write parser errors to the message callback
	bld.silent = true;

	asCScriptFunction func(engine, const_cast<asCModule*>(this), asFUNC_DUMMY);
	bld.ParseFunctionDeclaration(0, decl, &func, false, 0, 0, defaultNamespace);

	// TODO: optimize: Improve linear search
	// Search script functions for matching interface
	int id = -1;
	for( asUINT n = 0; n < bindInformations.GetLength(); ++n )
	{
		if( func.name == bindInformations[n]->importedFunctionSignature->name &&
			func.returnType == bindInformations[n]->importedFunctionSignature->returnType &&
			func.parameterTypes.GetLength() == bindInformations[n]->importedFunctionSignature->parameterTypes.GetLength() )
		{
			bool match = true;
			for( asUINT p = 0; p < func.parameterTypes.GetLength(); ++p )
			{
				if( func.parameterTypes[p] != bindInformations[n]->importedFunctionSignature->parameterTypes[p] )
				{
					match = false;
					break;
				}
			}

			if( match )
			{
				if( id == -1 )
					id = n;
				else
					return asMULTIPLE_FUNCTIONS;
			}
		}
	}

	if( id == -1 ) return asNO_FUNCTION;

	return id;
#endif
}

// interface
asUINT asCModule::GetFunctionCount() const
{
	return (asUINT)globalFunctionList.GetLength();
}

// interface
asIScriptFunction *asCModule::GetFunctionByDecl(const char *decl) const
{
	(void)decl;
	return 0;
#if 0 // Preserved dormant declaration-string parser.
	asCBuilder bld(engine, const_cast<asCModule*>(this));

	// Don't write parser errors to the message callback
	bld.silent = true;

	asCScriptFunction func(engine, const_cast<asCModule*>(this), asFUNC_DUMMY);
	int r = bld.ParseFunctionDeclaration(0, decl, &func, false, 0, 0, defaultNamespace);
	if( r < 0 )
	{
		// Invalid declaration
		// TODO: Write error to message stream
		return 0;
	}

	// Use the defaultNamespace implicitly unless an explicit namespace has been provided
	asSNameSpace *ns = func.nameSpace == engine->nameSpaces[0] ? defaultNamespace : func.nameSpace;

	if (auto* FoundFunction = GetFunctionByDecl(ns, func))
		return FoundFunction;

	for (int i = 0, Count = importedModules.GetLength(); i < Count; ++i)
	{
		auto* importModule = importedModules[i];
		if (auto* FoundFunction = importModule->GetFunctionByDecl(ns, func))
			return FoundFunction;
	}

	return 0;
#endif
}

asIScriptFunction *asCModule::GetFunctionByDecl(asSNameSpace* ns, asCScriptFunction& func) const
{
	// Search script functions for matching interface
	while( ns )
	{
		asIScriptFunction *f = 0;
		bool bMultiple = false;
		{
		globalFunctions.FindAllUntil(func.name.AddressOf(), ns, [&](asCScriptFunction* funcPtr)
		{
			if( funcPtr->objectType == 0 &&
				func.returnType                 == funcPtr->returnType &&
				func.parameterTypes.GetLength() == funcPtr->parameterTypes.GetLength()
				)
			{
				bool match = true;
				for( asUINT p = 0; p < func.parameterTypes.GetLength(); ++p )
				{
					if( func.parameterTypes[p] != funcPtr->parameterTypes[p] )
					{
						match = false;
						break;
					}
				}

				if( match )
				{
					if( f == 0 )
					{
						f = const_cast<asCScriptFunction*>(funcPtr);
					}
					else
					{
						bMultiple = true;
						return true;
					}
				}
			}

			return false;
		});

		if (bMultiple)
			return nullptr;
		if( f )
			return f;
		}
		
		// Search for matching functions in the parent namespace
		ns = engine->GetParentNameSpace(ns);
	}

	return nullptr;
}

asIScriptFunction* asCModule::GetFunctionByName(asSNameSpace* ns, const char* funcName) const
{
	// Search script functions for matching interface
	while( ns )
	{
		auto* func = globalFunctions.FindFirst(funcName, ns);
		if(func)
			return func;
		
		// Search for matching functions in the parent namespace
		ns = engine->GetParentNameSpace(ns);
	}

	return nullptr;
}

// interface
asUINT asCModule::GetGlobalVarCount() const
{
	return (asUINT)scriptGlobalsList.GetLength();
}

// interface
int asCModule::GetGlobalVarIndexByName(const char *in_name) const
{
	//[UE++]: Provide the stock 2.38 lookup API while keeping the APV2 symbol storage and hot-reload state intact.
	asCString lookupName;
	asSNameSpace *lookupNs = defaultNamespace;
	const char *lastScope = 0;
	for( const char *cursor = in_name; cursor && cursor[0] != 0; ++cursor )
	{
		if( cursor[0] == ':' && cursor[1] == ':' )
			lastScope = cursor;
	}

	if( lastScope )
	{
		asCString nsName;
		nsName.Assign(in_name, int(lastScope - in_name));
		lookupName = lastScope + 2;
		lookupNs = engine->FindNameSpace(nsName.AddressOf());
		if( lookupNs == 0 )
			return asNO_GLOBAL_VAR;
	}
	else
	{
		lookupName = in_name;
	}

	while( lookupNs )
	{
		for( asUINT index = 0; index < scriptGlobalsList.GetLength(); ++index )
		{
			const asCGlobalProperty *prop = scriptGlobalsList[index];
			if( prop && prop->name == lookupName && prop->nameSpace == lookupNs )
				return index;
		}

		if( lastScope )
			break;

		lookupNs = engine->GetParentNameSpace(lookupNs);
	}

	return asNO_GLOBAL_VAR;
	//[UE--]
}

// interface
int asCModule::GetGlobalVarIndexByDecl(const char *decl) const
{
	(void)decl;
	return asNO_GLOBAL_VAR;
#if 0 // Preserved dormant declaration-string parser.
	asCBuilder bld(engine, const_cast<asCModule*>(this));

	// Don't write parser errors to the message callback
	bld.silent = true;

	asCString declName;
	asSNameSpace *nameSpace = 0;
	asCDataType dt;
	int r = bld.ParseVariableDeclaration(decl, defaultNamespace, declName, nameSpace, dt);
	if( r < 0 )
		return r;

	while( nameSpace )
	{
		for( asUINT index = 0; index < scriptGlobalsList.GetLength(); ++index )
		{
			const asCGlobalProperty *prop = scriptGlobalsList[index];
			if( prop && prop->name == declName && prop->nameSpace == nameSpace && prop->type == dt )
				return index;
		}

		nameSpace = engine->GetParentNameSpace(nameSpace);
	}

	return asNO_GLOBAL_VAR;
	//[UE--]
#endif
}

// interface
int asCModule::RemoveGlobalVar(asUINT index)
{
	if(index >= scriptGlobalsList.GetLength())
		return asINVALID_ARG;
	asCGlobalProperty *prop = scriptGlobalsList[index];
	if( !prop )
		return asINVALID_ARG;

	// Remove the global variable from the module
	scriptGlobals.Remove(prop);
	scriptGlobalsList.RemoveIndex(index);

	// If the global variables have already been initialized 
	// then uninitialize the variable before it is removed
	if (isGlobalVarInitialized)
		UninitializeGlobalProp(prop);

	// Destroy the internal of the global variable (removes the initialization function)
	prop->DestroyInternal();

	// Check if the module is the only one referring to the property, if so remove it from the engine too
	// If the property is not removed now, it will be removed later when the module is discarded
	if( prop->refCount.get() == 2 )
		engine->RemoveGlobalProperty(prop);

	prop->Release();

	return 0;
}

// interface
void *asCModule::GetAddressOfGlobalVar(asUINT index)
{
	if(index >= scriptGlobalsList.GetLength())
		return nullptr;
	asCGlobalProperty *prop = scriptGlobalsList[index];
	if( !prop )
		return 0;

	// For object variables it's necessary to dereference the pointer to get the address of the value
	if( prop->type.IsObject() &&
		!prop->type.IsObjectHandle() )
		return *(void**)(prop->GetAddressOfValue());

	return (void*)(prop->GetAddressOfValue());
}

// interface
const char *asCModule::GetGlobalVarDeclaration(asUINT index, bool includeNamespace) const
{
	if(index >= scriptGlobalsList.GetLength())
		return nullptr;
	const asCGlobalProperty *prop = scriptGlobalsList[index];
	if( !prop )
		return 0;

	asCString *tempString = &asCThreadManager::GetLocalData()->string;
	*tempString = prop->type.Format(defaultNamespace);
	*tempString += " ";
	if( includeNamespace && prop->nameSpace->name != "" )
		*tempString += prop->nameSpace->name + "::";
	*tempString += prop->name;

	return tempString->AddressOf();
}

// interface
int asCModule::GetGlobalVar(asUINT index, const char **out_name, const char **out_nameSpace, int *out_typeId, bool *out_isConst) const
{
	if(index >= scriptGlobalsList.GetLength())
		return 0;
	const asCGlobalProperty *prop = scriptGlobalsList[index];
	if (!prop) return 0;

	if( out_name )
		*out_name = prop->name.AddressOf();
	if( out_nameSpace )
		*out_nameSpace = prop->nameSpace->name.AddressOf();
	if( out_typeId )
		*out_typeId = engine->GetTypeIdFromDataType(prop->type);
	if( out_isConst )
		*out_isConst = prop->type.IsReadOnly();

	return asSUCCESS;
}

// interface
asUINT asCModule::GetObjectTypeCount() const
{
	return (asUINT)classTypes.GetLength();
}

// interface
asITypeInfo *asCModule::GetObjectTypeByIndex(asUINT index) const
{
	if( index >= classTypes.GetLength() )
		return 0;

	return classTypes[index];
}

// interface
asITypeInfo *asCModule::GetTypeInfoByName(const char *in_name) const
{
	asSNameSpace *ns = defaultNamespace;
	while (ns)
	{
		for (asUINT n = 0; n < classTypes.GetLength(); n++)
		{
			if (classTypes[n] &&
				classTypes[n]->name == in_name &&
				classTypes[n]->nameSpace == ns)
				return classTypes[n];
		}

		for (asUINT n = 0; n < enumTypes.GetLength(); n++)
		{
			if (enumTypes[n] &&
				enumTypes[n]->name == in_name &&
				enumTypes[n]->nameSpace == ns)
				return enumTypes[n];
		}

		for (asUINT n = 0; n < typeDefs.GetLength(); n++)
		{
			if (typeDefs[n] &&
				typeDefs[n]->name == in_name &&
				typeDefs[n]->nameSpace == ns)
				return typeDefs[n];
		}

		for (asUINT n = 0; n < callableTypes.GetLength(); n++)
		{
			if (callableTypes[n] &&
				callableTypes[n]->name == in_name &&
				callableTypes[n]->nameSpace == ns)
				return callableTypes[n];
		}

		// Recursively search parent namespace
		ns = engine->GetParentNameSpace(ns);
	}

	return 0;
}

// interface
int asCModule::GetTypeIdByDecl(const char *decl) const
{
	(void)decl;
	return asINVALID_TYPE;
#if 0 // Preserved dormant declaration-string parser.
	asCDataType dt;

	// This const cast is safe since we know the engine won't be modified
	asCBuilder bld(engine, const_cast<asCModule*>(this));

	// Don't write parser errors to the message callback
	bld.silent = true;

	int r = bld.ParseDataType(decl, &dt, defaultNamespace);
	if( r < 0 )
		return asINVALID_TYPE;

	return engine->GetTypeIdFromDataType(dt);
#endif
}

// interface
asITypeInfo *asCModule::GetTypeInfoByDecl(const char *decl) const
{
	(void)decl;
	return 0;
#if 0 // Preserved dormant declaration-string parser.
	asCDataType dt;

	// This const cast is safe since we know the engine won't be modified
	asCBuilder bld(engine, const_cast<asCModule*>(this));

	// Don't write parser errors to the message callback
	bld.silent = true;

	int r = bld.ParseDataType(decl, &dt, defaultNamespace);
	if (r < 0)
		return 0;

	return dt.GetTypeInfo();
#endif
}

// interface
asUINT asCModule::GetEnumCount() const
{
	return enumTypes.GetLength();
}

// interface
asITypeInfo *asCModule::GetEnumByIndex(asUINT index) const
{
	if( index >= enumTypes.GetLength() )
		return 0;

	return enumTypes[index];
}

// interface
asUINT asCModule::GetTypedefCount() const
{
	return (asUINT)typeDefs.GetLength();
}

// interface
asITypeInfo *asCModule::GetTypedefByIndex(asUINT index) const
{
	if( index >= typeDefs.GetLength() )
		return 0;

	return typeDefs[index];
}

// internal
int asCModule::GetNextImportedFunctionId()
{
	// TODO: multithread: This will break if one thread if freeing a module, while another is being compiled
	if( engine->freeImportedFunctionIdxs.GetLength() )
		return FUNC_IMPORTED | (asUINT)engine->freeImportedFunctionIdxs[engine->freeImportedFunctionIdxs.GetLength()-1];

	return FUNC_IMPORTED | (asUINT)engine->importedFunctions.GetLength();
}

// Attach a borrowed declaration; its definitions retain ownership.
int asCModule::AttachDeclaredGlobalFunction(asCScriptFunction *func)
{
	if (!func || !func->GetDefinitions() || func->GetEngine() != engine || func->objectType
		|| (func->module && func->module != this)) return asINVALID_ARG;
	if (globalFunctionList.Exists(func)) return asSUCCESS;
	func->module = this;
	scriptFunctions.PushLast(func);
	globalFunctions.Add(func);
	globalFunctionList.PushLast(func);
	if (!engine->allScriptGlobalFunctions.Contains(func)) engine->allScriptGlobalFunctions.Add(func);
	return asSUCCESS;
}

#ifndef AS_NO_COMPILER
// internal
int asCModule::AddScriptFunction(int sectionIdx, int declaredAt, int id, const asCString &funcName, const asCDataType &returnType, const asCArray<asCDataType> &params, const asCArray<asCString> &paramNames, const asCArray<asETypeModifiers> &inOutFlags, const asCArray<asCString *> &defaultArgs, bool isInterface, asCObjectType *objType, bool isGlobalFunction, asSFunctionTraits funcTraits, asSNameSpace *ns)
{
	asASSERT(id >= 0);

	// Store the function information
	asCScriptFunction *func = asNEW(asCScriptFunction)(engine, this, isInterface ? asFUNC_INTERFACE : asFUNC_SCRIPT);
	if( func == 0 )
	{
		// Free the default args
		for( asUINT n = 0; n < defaultArgs.GetLength(); n++ )
			if( defaultArgs[n] )
				asDELETE(defaultArgs[n], asCString);

		return asOUT_OF_MEMORY;
	}

	if( ns == 0 )
		ns = engine->nameSpaces[0];


	func->name             = funcName;
	func->nameSpace        = ns;
	func->id               = id;
	func->returnType       = returnType;
	if( func->funcType == asFUNC_SCRIPT )
	{
		func->scriptData->scriptSectionIdx = sectionIdx;
		func->scriptData->declaredAt = declaredAt;
	}
	func->parameterTypes   = params;
	func->parameterNames   = paramNames;
	func->inOutFlags       = inOutFlags;
	func->defaultArgs      = defaultArgs;
	func->objectType       = objType;
	if( objType )
		objType->AddRefInternal();
	func->traits           = funcTraits;

	asASSERT( params.GetLength() == inOutFlags.GetLength() && params.GetLength() == defaultArgs.GetLength() );

	// Verify that we are not assigning either the final or override specifier(s) if we are registering a non-member function
	asASSERT( !(!objType && funcTraits.GetTrait(asTRAIT_FINAL)) );
	asASSERT( !(!objType && funcTraits.GetTrait(asTRAIT_OVERRIDE)) );

	// The internal ref count was already set by the constructor
	scriptFunctions.PushLast(func);
	engine->AddScriptFunction(func);


	// Add reference
	if( isGlobalFunction )
	{
		globalFunctions.Add(func);
		globalFunctionList.PushLast(func);
	}

	return 0;
}

// internal
int asCModule::AddScriptFunction(asCScriptFunction *func)
{
	scriptFunctions.PushLast(func);
	func->AddRefInternal();
	engine->AddScriptFunction(func);

	return 0;
}

// internal
int asCModule::AddImportedFunction(int id, const asCString &funcName, const asCDataType &returnType, const asCArray<asCDataType> &params, const asCArray<asETypeModifiers> &inOutFlags, const asCArray<asCString *> &defaultArgs, asSFunctionTraits funcTraits, asSNameSpace *ns, const asCString &moduleName)
{
	asASSERT(id >= 0);

	// Store the function information
	asCScriptFunction *func = asNEW(asCScriptFunction)(engine, this, asFUNC_IMPORTED);
	if( func == 0 )
	{
		// Free the default args
		for( asUINT n = 0; n < defaultArgs.GetLength(); n++ )
			if( defaultArgs[n] )
				asDELETE(defaultArgs[n], asCString);

		return asOUT_OF_MEMORY;
	}

	func->name           = funcName;
	func->id             = id;
	func->returnType     = returnType;
	func->nameSpace      = ns;
	func->parameterTypes = params;
	func->inOutFlags     = inOutFlags;
	func->defaultArgs    = defaultArgs;
	func->objectType     = 0;
	//[UE++]: Preserve stock 2.38 imported-function traits on the APV2 import path.
	func->traits         = funcTraits;
	//[UE--]
	func->CalculateParameterOffsets();

	sBindInfo *info = asNEW(sBindInfo);
	if( info == 0 )
	{
		asDELETE(func, asCScriptFunction);
		return asOUT_OF_MEMORY;
	}

	info->importedFunctionSignature = func;
	info->boundFunctionId           = -1;
	info->importFromModule          = moduleName;
	bindInformations.PushLast(info);

	// Add the info to the array in the engine
	if( engine->freeImportedFunctionIdxs.GetLength() )
		engine->importedFunctions[engine->freeImportedFunctionIdxs.PopLast()] = info;
	else
		engine->importedFunctions.PushLast(info);

	return 0;
}

int asCModule::AddImportedFunction(int id, const asCString &funcName, const asCDataType &returnType, const asCArray<asCDataType> &params, const asCArray<asETypeModifiers> &inOutFlags, const asCArray<asCString *> &defaultArgs, asSNameSpace *ns, const asCString &moduleName)
{
	return AddImportedFunction(id, funcName, returnType, params, inOutFlags, defaultArgs, asSFunctionTraits(), ns, moduleName);
}

//[UE++]: Reintroduce the stock restore helper insertion surface on top of APV2 containers.
void asCModule::AddClassType(asCObjectType* type)
{
	classTypes.PushLast(type);
	allLocalTypes.Add(type);
}

void asCModule::DetachDefinitionOwnedTypes()
{
	asUINT Write = 0;
	for (asUINT n = 0; n < classTypes.GetLength(); ++n)
	{
		asCObjectType* Type = classTypes[n];
		if (Type && Type->GetDefinitions())
		{
			if (engine)
			{
				engine->allScriptDeclaredTypes.Remove(Type);
			}
			if (Type->module == this)
			{
				Type->module = 0;
			}
			allLocalTypes.Remove(Type);
			continue;
		}
		if (Type)
		{
			classTypes[Write++] = Type;
		}
	}
	classTypes.SetLength(Write);

	Write = 0;
	for (asUINT n = 0; n < enumTypes.GetLength(); ++n)
	{
		asCEnumType* Type = enumTypes[n];
		if (Type && Type->GetDefinitions())
		{
			if (engine)
			{
				engine->allScriptDeclaredTypes.Remove(Type);
			}
			if (Type->module == this)
			{
				Type->module = 0;
			}
			allLocalTypes.Remove(Type);
			continue;
		}
		if (Type)
		{
			enumTypes[Write++] = Type;
		}
	}
	enumTypes.SetLength(Write);

	Write = 0;
	for (asUINT n = 0; n < typeDefs.GetLength(); ++n)
	{
		asCTypedefType* Type = typeDefs[n];
		if (Type && Type->GetDefinitions())
		{
			if (Type->module == this)
			{
				Type->module = 0;
			}
			allLocalTypes.Remove(Type);
			continue;
		}
		if (Type)
		{
			typeDefs[Write++] = Type;
		}
	}
	typeDefs.SetLength(Write);

	Write = 0;
	for (asUINT n = 0; n < callableTypes.GetLength(); ++n)
	{
		asCCallableType* Type = callableTypes[n];
		if (Type && Type->GetDefinitions())
		{
			if (Type->module == this)
			{
				Type->module = 0;
			}
			allLocalTypes.Remove(Type);
			continue;
		}
		if (Type)
		{
			callableTypes[Write++] = Type;
		}
	}
	callableTypes.SetLength(Write);
	Write = 0;
	for (asUINT Index = 0; Index < scriptFunctions.GetLength(); ++Index)
	{
		auto* Function = scriptFunctions[Index];
		if (Function && Function->GetDefinitions())
		{
			globalFunctions.Remove(Function);
			globalFunctionList.RemoveValue(Function);
			if (engine) engine->allScriptGlobalFunctions.Remove(Function);
			if (Function->module == this) Function->module = nullptr;
			continue;
		}
		if (Function) scriptFunctions[Write++] = Function;
	}
	scriptFunctions.SetLength(Write);
}

void asCModule::AddEnumType(asCEnumType* type)
{
	enumTypes.PushLast(type);
	allLocalTypes.Add(type);
}

void asCModule::AddTypeDef(asCTypedefType* type)
{
	typeDefs.PushLast(type);
	allLocalTypes.Add(type);
}

void asCModule::AddCallableType(asCCallableType* type)
{
	callableTypes.PushLast(type);
	allLocalTypes.Add(type);
}

void asCModule::ReplaceCallableType(asCCallableType *oldType, asCCallableType *newType)
{
	int index = callableTypes.IndexOf(oldType);
	if( index >= 0 )
		callableTypes[index] = newType;

	if( oldType )
		allLocalTypes.Remove(oldType);
	if( newType )
		allLocalTypes.Add(newType);
}
//[UE--]
#endif

// internal
asCScriptFunction *asCModule::GetImportedFunction(int index) const
{
	return bindInformations[index]->importedFunctionSignature;
}

// interface
int asCModule::BindImportedFunction(asUINT index, asIScriptFunction *func)
{
	// First unbind the old function
	int r = UnbindImportedFunction(index);
	if( r < 0 ) return r;

	// Must verify that the interfaces are equal
	asCScriptFunction *dst = GetImportedFunction(index);
	if( dst == 0 ) return asNO_FUNCTION;

	if( func == 0 )
		return asINVALID_ARG;

	asCScriptFunction *src = engine->GetScriptFunction(func->GetId());
	if( src == 0 )
		return asNO_FUNCTION;

	// Verify return type
	if( dst->returnType != src->returnType )
		return asINVALID_INTERFACE;

	if( dst->parameterTypes.GetLength() != src->parameterTypes.GetLength() )
		return asINVALID_INTERFACE;

	for( asUINT n = 0; n < dst->parameterTypes.GetLength(); ++n )
	{
		if( dst->parameterTypes[n] != src->parameterTypes[n] )
			return asINVALID_INTERFACE;
	}

	bindInformations[index]->boundFunctionId = src->GetId();
	src->AddRefInternal();

	return asSUCCESS;
}

// interface
int asCModule::UnbindImportedFunction(asUINT index)
{
	if( index >= bindInformations.GetLength() )
		return asINVALID_ARG;

	// Remove reference to old module
	if( bindInformations[index] )
	{
		int oldFuncID = bindInformations[index]->boundFunctionId;
		if( oldFuncID != -1 )
		{
			bindInformations[index]->boundFunctionId = -1;
			engine->scriptFunctions[oldFuncID]->ReleaseInternal();
		}
	}

	return asSUCCESS;
}

// interface
const char *asCModule::GetImportedFunctionDeclaration(asUINT index) const
{
	asCScriptFunction *func = GetImportedFunction(index);
	if( func == 0 ) return 0;

	asCString *tempString = &asCThreadManager::GetLocalData()->string;
	*tempString = func->GetDeclarationStr();

	return tempString->AddressOf();
}

// interface
const char *asCModule::GetImportedFunctionSourceModule(asUINT index) const
{
	if( index >= bindInformations.GetLength() )
		return 0;

	return bindInformations[index]->importFromModule.AddressOf();
}

// inteface
int asCModule::BindAllImportedFunctions()
{
	bool notAllFunctionsWereBound = false;

	// Bind imported functions
	int c = GetImportedFunctionCount();
	for( int n = 0; n < c; ++n )
	{
		asCScriptFunction *importFunc = GetImportedFunction(n);
		if( importFunc == 0 ) return asERROR;

		asCString str = importFunc->GetDeclarationStr(false, true);

		// Get module name from where the function should be imported
		const char *moduleName = GetImportedFunctionSourceModule(n);
		if( moduleName == 0 ) return asERROR;

		asCModule *srcMod = engine->scriptModulesByName.FindFirst(moduleName);
		asIScriptFunction *func = 0;
		if( srcMod )
			func = srcMod->GetFunctionByDecl(str.AddressOf());

		if( func == 0 )
			notAllFunctionsWereBound = true;
		else
		{
			if( BindImportedFunction(n, func) < 0 )
				notAllFunctionsWereBound = true;
		}
	}

	if( notAllFunctionsWereBound )
		return asCANT_BIND_ALL_FUNCTIONS;

	return asSUCCESS;
}

// interface
int asCModule::UnbindAllImportedFunctions()
{
	asUINT c = GetImportedFunctionCount();
	for( asUINT n = 0; n < c; ++n )
		UnbindImportedFunction(n);

	return asSUCCESS;
}

//interface
void asCModule::ImportModule(asIScriptModule* in_module)
{
	asCModule* module = (asCModule*)in_module;
	if (module != nullptr)
	{
		// Add outer module to import list
		if (importedModules.IndexOf(module) == -1)
			importedModules.PushLast(module);

		// Flatten list of imports
		for (int i = 0, Count = module->importedModules.GetLength(); i < Count; ++i)
		{
			auto* subImport = module->importedModules[i];
			if (importedModules.IndexOf(subImport) == -1)
				importedModules.PushLast(subImport);
		}
	}
}

void asCModule::ClearImports()
{
}

// internal
asCTypeInfo *asCModule::GetType(const char *type, asSNameSpace *ns)
{
	asCTypeInfo* FoundType = nullptr;
	allLocalTypes.FindAllUntil(type, [&](asCTypeInfo* Type) -> bool
	{
		if (Type->nameSpace == ns || ns == nullptr)
		{
			FoundType = Type;
			return true;
		}
		return false;
	});

	if (FoundType != nullptr)
		return FoundType;

	for (int i = 0, Count = importedModules.GetLength(); i < Count; ++i)
	{
		auto* importModule = importedModules[i];

		importModule->allLocalTypes.FindAllUntil(type, [&](asCTypeInfo* Type) -> bool
		{
			if (Type->nameSpace == ns || ns == nullptr)
			{
				FoundType = Type;
				return true;
			}
			return false;
		});

		if (FoundType != nullptr)
			return FoundType;
	}

	return nullptr;
}

// internal
asCObjectType *asCModule::GetObjectType(const char *type, asSNameSpace *ns)
{
	asUINT n;

	// TODO: optimize: Improve linear search
	for( n = 0; n < classTypes.GetLength(); n++ )
		if( classTypes[n]->name == type &&
			classTypes[n]->nameSpace == ns )
			return classTypes[n];

	return 0;
}

// internal
asCGlobalProperty *asCModule::AllocateGlobalProperty(const char *propName, const asCDataType &dt, asSNameSpace *ns)
{
	asCGlobalProperty *prop = engine->AllocateGlobalProperty();
	prop->name = propName;
	prop->nameSpace = ns;
	prop->module = this;

	// Allocate the memory for this property based on its type
	prop->type = dt;
	prop->AllocateMemory();

	// Make an entry in the address to variable map
	engine->varAddressMap.Add(prop->GetAddressOfValue(), prop);

	// Store the variable in the module scope
	scriptGlobals.Add(prop);
	scriptGlobalsList.PushLast(prop);
	prop->AddRef();

	return prop;
}

// internal
bool asCModule::IsEmpty() const
{
	if( scriptFunctions.GetLength()  ) return false;
	if( globalFunctionList.GetLength()    ) return false;
	if( bindInformations.GetLength() ) return false;
	if( scriptGlobalsList.GetLength()      ) return false;
	if( classTypes.GetLength()       ) return false;
	if( enumTypes.GetLength()        ) return false;
	if( typeDefs.GetLength()         ) return false;
	if( callableTypes.GetLength()         ) return false;

	return true;
}

// interface
int asCModule::SaveByteCode(asIBinaryStream *out, bool stripDebugInfo) const
{
	UNUSED_VAR(out);
	UNUSED_VAR(stripDebugInfo);
	return asNOT_SUPPORTED;
#if 0
#ifdef AS_NO_COMPILER
	UNUSED_VAR(out);
	UNUSED_VAR(stripDebugInfo);
	return asNOT_SUPPORTED;
#else
	if( out == 0 ) return asINVALID_ARG;

	if( IsEmpty() )
		return asERROR;

	asCWriter write(const_cast<asCModule*>(this), out, engine, stripDebugInfo);
	return write.Write();
#endif
#endif
}

// interface
int asCModule::LoadByteCode(asIBinaryStream *in, bool *wasDebugInfoStripped)
{
	(void)in;
	(void)wasDebugInfoStripped;
	return asNOT_SUPPORTED;
#if 0 // Preserved dormant bytecode restore.

	if( HasExternalReferences(false) )
	{
		engine->WriteMessage("", 0, 0, asMSGTYPE_ERROR, TXT_MODULE_IS_IN_USE);
		return asMODULE_IS_IN_USE;
	}

	int r = engine->RequestBuild();
	if( r < 0 )
		return r;

	asCReader read(this, in, engine);
	r = read.Read(wasDebugInfoStripped);
	if( r < 0 )
	{
		engine->BuildCompleted();
		return r;
	}

	JITCompile();

#ifdef AS_DEBUG
	for( asUINT n = 1; n < engine->scriptFunctions.GetLength(); n++ )
	{
		int id = n;
		if( engine->scriptFunctions[n] == 0 && !engine->freeScriptFunctionIds.Exists(id) )
			asASSERT( false );
	}
#endif

	engine->BuildCompleted();

	return r;
#endif
}

// interface
int asCModule::CompileFunction(const char *sectionName, const char *code, int lineOffset, asDWORD compileFlags, asIScriptFunction **outFunc)
{
	// Make sure the outFunc is null if the function fails, so the
	// application doesn't attempt to release a non-existent function
	if( outFunc )
		*outFunc = 0;

	UNUSED_VAR(sectionName);
	UNUSED_VAR(code);
	UNUSED_VAR(lineOffset);
	UNUSED_VAR(compileFlags);
	return asNOT_SUPPORTED;
#if 0
#ifdef AS_NO_COMPILER
	UNUSED_VAR(sectionName);
	UNUSED_VAR(code);
	UNUSED_VAR(lineOffset);
	UNUSED_VAR(compileFlags);
	return asNOT_SUPPORTED;
#else
	// Validate arguments
	if( code == 0 ||
		(compileFlags != 0 && compileFlags != asCOMP_ADD_TO_MODULE) )
		return asINVALID_ARG;

	// Only one thread may build at one time
	// TODO: It should be possible to have multiple threads perform compilations
	int r = engine->RequestBuild();
	if( r < 0 )
		return r;

	// Prepare the engine
	engine->PrepareEngine();
	if( engine->configFailed )
	{
		engine->WriteMessage("", 0, 0, asMSGTYPE_ERROR, TXT_INVALID_CONFIGURATION);
		engine->BuildCompleted();
		return asINVALID_CONFIGURATION;
	}

	// CompileFunction is its own source-compile entry point. Keep the
	// provenance counter scoped to this request instead of leaving stale data
	// from a preceding module Build visible to diagnostics.
	ResetLegacyCompilerInvocationCount();
	ResetCreateDataTypeFromNodeCount();
	ResetLastCanonicalCodeGenAstDigest();
	SetLastBytecodePublisher(asBYTECODE_PUBLISHER_NONE);

	asCScriptFunction *func = 0;
	if( engine->GetCompilerPipeline() == asCOMPILER_PIPELINE_CANONICAL )
	{
		// CompileFunction owns an ephemeral canonical graph. It is complete for
		// this one source function (including nested lambdas), but it is not a
		// complete replacement for the module generation and is never retained as
		// the module snapshot.
		asCBuilder funcBuilder(engine, this);
		funcBuilder.SetBuildArtifactInvocationCallback(
			buildArtifactInvocationCallback,
			buildArtifactInvocationUserData);
		funcBuilder.SetBuildArtifactRestoreCallback(
			buildArtifactRestoreCallback,
			buildArtifactRestoreUserData);
		funcBuilder.SetBuildArtifactCompileResultCallback(
			buildArtifactCompileResultCallback,
			buildArtifactCompileResultUserData);
		asCString str = code;
		r = funcBuilder.AddCode(
			sectionName,
			str.AddressOf(),
			(int)str.GetLength(),
			lineOffset,
			(int)engine->GetScriptSectionNameIndex(sectionName ? sectionName : ""),
			true);
		if( r >= 0 )
			r = funcBuilder.PrepareCanonicalCompileFunctionScope();
		if( r >= 0 )
			r = funcBuilder.BuildParallelParseScripts();
		if( r >= 0 )
			r = funcBuilder.SealCanonicalAST();

		asCASTContext* const ephemeralAST = funcBuilder.TakeCanonicalAST();
		if( r >= 0 && ephemeralAST == 0 )
			r = asINVALID_CONFIGURATION;
		if( r >= 0 )
		{
			asCBytecodeCodeGen codegen;
			r = codegen.GenerateFunction(
				*ephemeralAST,
				this,
				compileFlags == asCOMP_ADD_TO_MODULE,
				&func);
			if( r != asAST_VERIFY_OK )
			{
				asCString msg;
				const asCString& detail = codegen.GetFailureDetail();
				if( detail.GetLength() )
				{
					msg.Format(
						"Canonical CompileFunction CodeGen failed code=%d line=%d: %s",
						r,
						codegen.GetLastFailLine(),
						detail.AddressOf());
				}
				else
				{
					msg.Format(
						"Canonical CompileFunction CodeGen failed code=%d line=%d",
						r,
						codegen.GetLastFailLine());
				}
				engine->WriteMessage(
					codegen.GetFailureSection().AddressOf()
						? codegen.GetFailureSection().AddressOf() : "",
					codegen.GetFailureRow(),
					codegen.GetFailureColumn(),
					asMSGTYPE_ERROR,
					msg.AddressOf());
				if( r > 0 )
					r = asERROR;
			}
		}
		if( ephemeralAST )
			asDELETE(ephemeralAST, asCASTContext);
	}
	else
	{
		// Keep the maintained compiler intact as an explicit comparison/fallback
		// pipeline while the canonical path becomes the production default.
		asCBuilder funcBuilder(engine, this);
		funcBuilder.SetBuildArtifactInvocationCallback(
			buildArtifactInvocationCallback,
			buildArtifactInvocationUserData);
		funcBuilder.SetBuildArtifactRestoreCallback(
			buildArtifactRestoreCallback,
			buildArtifactRestoreUserData);
		funcBuilder.SetBuildArtifactCompileResultCallback(
			buildArtifactCompileResultCallback,
			buildArtifactCompileResultUserData);
		asCString str = code;
		r = funcBuilder.CompileFunction(
			sectionName, str.AddressOf(), lineOffset, compileFlags, &func);
	}
	if( r >= 0 && func )
		func->JITCompile();
	// A successful ADD_TO_MODULE changes the executable declaration set without
	// rebuilding the complete canonical AST. Never keep publishing the previous
	// retained generation as current: it would omit the just-added function.
	// A later full Build() is the only operation that can publish a complete
	// replacement snapshot.
	if( r >= 0 && compileFlags == asCOMP_ADD_TO_MODULE )
		ReleaseCanonicalASTSnapshot();

	engine->BuildCompleted();

	if( r >= 0 && outFunc && func )
	{
		// Return the function to the caller and add an external reference
		*outFunc = func;
		func->AddRef();
	}

	// Release our reference to the function
	if( func )
		func->ReleaseInternal();

	return r;
#endif
#endif
}

// interface
int asCModule::RemoveFunction(asIScriptFunction *func)
{
	// Find the global function
	asCScriptFunction *f = static_cast<asCScriptFunction*>(func);
	if(globalFunctions.Contains(f))
	{
		globalFunctions.Remove(f);
		globalFunctionList.RemoveValue(f);
		scriptFunctions.RemoveValue(f);
		if (f->GetDefinitions())
		{
			if (f->module == this) f->module = nullptr;
			engine->allScriptGlobalFunctions.Remove(f);
		}
		else
		{
			f->ReleaseInternal();
		}
		return 0;
	}

	return asNO_FUNCTION;
}

int asCModule::SetASTRetentionPolicy(asEASTRetentionPolicy policy)
{
	if( astRetentionFrozen )
	{
		return asNOT_SUPPORTED;
	}
	if( policy != asAST_DISCARD_AFTER_CODEGEN && policy != asAST_RETAIN_SNAPSHOT )
	{
		return asINVALID_ARG;
	}
	astRetentionPolicy = policy;
	return asSUCCESS;
}

asEASTRetentionPolicy asCModule::GetASTRetentionPolicy() const
{
	return astRetentionPolicy;
}

asIASTSnapshot* asCModule::AcquireASTSnapshot(asDWORD apiVersion) const
{
	if( apiVersion != asAST_API_VERSION_1 )
	{
		return 0;
	}

	FScopeLock SnapshotLock(&astSnapshotLock);
	if( astSnapshot == 0 )
	{
		return 0;
	}
	astSnapshot->AddRef();
	return astSnapshot;
}

asEBytecodePublisher asCModule::GetLastBytecodePublisher() const
{
	return lastBytecodePublisher;
}

void asCModule::SetLastBytecodePublisher(asEBytecodePublisher publisher)
{
	lastBytecodePublisher = publisher;
	if( publisher != asBYTECODE_PUBLISHER_CANONICAL_CODEGEN )
	{
		ResetLastCanonicalCodeGenAstDigest();
	}
}

asUINT asCModule::GetLastLegacyCompilerInvocationCount() const
{
	return lastLegacyCompilerInvocationCount;
}

void asCModule::ResetLegacyCompilerInvocationCount()
{
	lastLegacyCompilerInvocationCount = 0;
}

void asCModule::RecordLegacyCompilerInvocation()
{
	++lastLegacyCompilerInvocationCount;
}

asUINT asCModule::GetLastCreateDataTypeFromNodeCount() const
{
	return lastCreateDataTypeFromNodeCount;
}

void asCModule::ResetCreateDataTypeFromNodeCount()
{
	lastCreateDataTypeFromNodeCount = 0;
}

void asCModule::RecordCreateDataTypeFromNode()
{
	++lastCreateDataTypeFromNodeCount;
}

bool asCModule::GetLastCanonicalCodeGenAstDigest(asQWORD& outDigest) const
{
	if( !hasLastCanonicalCodeGenAstDigest )
	{
		return false;
	}
	outDigest = lastCanonicalCodeGenAstDigest;
	return true;
}

void asCModule::SetLastCanonicalCodeGenAstDigest(asQWORD digest)
{
	lastCanonicalCodeGenAstDigest = digest;
	hasLastCanonicalCodeGenAstDigest = true;
}

void asCModule::ResetLastCanonicalCodeGenAstDigest()
{
	lastCanonicalCodeGenAstDigest = 0;
	hasLastCanonicalCodeGenAstDigest = false;
}

#if WITH_ANGELSCRIPT_UNITTESTS
void asCModule::SetCanonicalSnapshotPreparationFailureForTesting(
	int failureCode)
{
	testCanonicalSnapshotPreparationFailure = failureCode < 0
		? failureCode : asERROR;
}
#endif

void asCModule::ReleaseCanonicalASTSnapshot()
{
	asIASTSnapshot* snapshot = 0;
	{
		FScopeLock SnapshotLock(&astSnapshotLock);
		snapshot = astSnapshot;
		astSnapshot = 0;
	}
	if( snapshot )
	{
		snapshot->Release();
	}
}

int asCModule::PublishRestoredCanonicalASTSnapshot()
{
	return asNOT_SUPPORTED;
}

void asCModule::PublishCanonicalASTSnapshot(const char* provenance)
{
	UNUSED_VAR(provenance);
}

#if 0 // Preserved dormant Canonical AST snapshot APIs; not a supported configuration path.
void asCModule::AdoptPendingCanonicalAST(asCASTContext* context)
{
	if( pendingCanonicalAST && pendingCanonicalAST != context )
	{
		asDELETE(pendingCanonicalAST, asCASTContext);
	}
	pendingCanonicalAST = context;
}

const asCASTContext* asCModule::GetCanonicalASTContext() const
{
	if( astSnapshot )
	{
		return astSnapshot->GetContext();
	}
	return pendingCanonicalAST;
}

int asCModule::PublishRestoredCanonicalASTSnapshot()
{
	if( astRetentionPolicy != asAST_RETAIN_SNAPSHOT
		|| pendingCanonicalAST == 0
		|| !pendingCanonicalAST->IsPublishable() )
	{
		return asNOT_SUPPORTED;
	}
	PublishCanonicalASTSnapshot("cache-v2-restore");
	return astSnapshot != 0 ? asSUCCESS : asOUT_OF_MEMORY;
}

int asCModule::PrepareCanonicalASTSnapshot(
	asCASTContext*& context,
	asCRuntimeTypeGeneration* generation,
	asCASTSnapshot*& outSnapshot,
	const char* provenance)
{
	outSnapshot = 0;
#if WITH_ANGELSCRIPT_UNITTESTS
	if( testCanonicalSnapshotPreparationFailure != 0 )
	{
		const int injected = testCanonicalSnapshotPreparationFailure;
		testCanonicalSnapshotPreparationFailure = 0;
		return injected;
	}
#endif
	if( astRetentionPolicy != asAST_RETAIN_SNAPSHOT
		|| context == 0 || !context->IsPublishable() || generation == 0 )
	{
		return asINVALID_CONFIGURATION;
	}

	const int nextGeneration = astGeneration + 1;
	asCString generationKey;
	generationKey.Format(
		"%s:%d", name.AddressOf() ? name.AddressOf() : "",
		nextGeneration);
	asCASTSnapshot* const candidate = asNEW(asCASTSnapshot)(
		context,
		name.AddressOf(),
		generationKey.AddressOf(),
		provenance,
		generation);
	if( candidate == 0 )
		return asOUT_OF_MEMORY;

	context = 0;
	outSnapshot = candidate;
	return asSUCCESS;
}

void asCModule::PublishPreparedCanonicalASTSnapshot(
	asCASTSnapshot* candidate)
{
	asASSERT(candidate != 0);
	if( candidate == 0 )
		return;

	asCASTSnapshot* previous = 0;
	{
		FScopeLock SnapshotLock(&astSnapshotLock);
		previous = astSnapshot;
		astSnapshot = candidate;
		++astGeneration;
		if( previous )
			previous->SetCurrentGeneration(false);
	}
	if( previous )
		previous->Release();
}

void asCModule::PublishCanonicalASTSnapshot(const char* provenance)
{
	asCASTContext* context = pendingCanonicalAST;
	pendingCanonicalAST = 0;
	if( astRetentionPolicy != asAST_RETAIN_SNAPSHOT )
	{
		if( context )
		{
			asDELETE(context, asCASTContext);
		}
		return;
	}

	if( context == 0 )
	{
		// Publication may never manufacture semantic authority. A genuinely
		// empty source build still owns a Parser/Sema-produced translation unit;
		// a missing pending graph is an incomplete candidate and must leave the
		// complete last-good snapshot current.
		return;
	}
	if( !SealCanonicalASTForPublication(*context, engine, name) )
	{
		asDELETE(context, asCASTContext);
		return;
	}

	const int nextGeneration = astGeneration + 1;
	asCString generationKey;
	generationKey.Format("%s:%d", name.AddressOf() ? name.AddressOf() : "", nextGeneration);
	asCASTSnapshot* const candidate = asNEW(asCASTSnapshot)(
		context,
		name.AddressOf(),
		generationKey.AddressOf(),
		provenance,
		runtimeTypeGeneration);
	if( candidate == 0 )
	{
		asDELETE(context, asCASTContext);
		return;
	}

	asCASTSnapshot* previous = 0;
	{
		FScopeLock SnapshotLock(&astSnapshotLock);
		previous = astSnapshot;
		astSnapshot = candidate;
		astGeneration = nextGeneration;
		if( previous )
		{
			previous->SetCurrentGeneration(false);
		}
	}
	if( previous )
	{
		previous->Release();
	}
}
#endif

void asCModule::AddPreClassData(const char* preClassName, asPreClassData Data)
{
	const asCString className(preClassName);
	PreClassData.Add(className, Data);

	asSCanonicalPreClassFact fact;
	fact.propertyOffset = Data.PropertyOffset;
	if( Data.ShadowType != 0 )
	{
		fact.hasShadowType = true;
		const char* const nameSpace = Data.ShadowType->GetNamespace();
		if( nameSpace != 0 && *nameSpace != 0 )
		{
			fact.shadowTypeStableKey = nameSpace;
			fact.shadowTypeStableKey += "::";
		}
		const char* const typeName = Data.ShadowType->GetName();
		if( typeName != 0 )
		{
			fact.shadowTypeStableKey += typeName;
		}
		fact.shadowTypeAlignment = Data.ShadowType->alignment;
	}
	canonicalPreClassFacts.Add(className, fact);
}

const asSCanonicalPreClassFact* asCModule::FindCanonicalPreClassFact(
	const asCString& className) const
{
	return canonicalPreClassFacts.Find(className);
}

#ifndef AS_NO_COMPILER
// internal
int asCModule::AddCallableType(const asCString &funcName, asSNameSpace *ns, asCObjectType *parent)
{
	// namespace and parent are mutually exclusive
	asASSERT((ns == 0 && parent) || (ns && parent == 0));

	asCScriptFunction *func = asNEW(asCScriptFunction)(engine, 0, asFUNC_CALLABLE_SIGNATURE);
	if (func == 0)
		return asOUT_OF_MEMORY;

	func->name      = funcName;
	func->nameSpace = ns;
	func->module    = this;

	asCCallableType *fdt = asNEW(asCCallableType)(engine, func);
	callableTypes.PushLast(fdt); // The constructor set the refcount to 1
	allLocalTypes.Add(fdt);

	engine->callableTypes.PushLast(fdt); // doesn't increase refcount
	func->id = engine->GetNextScriptFunctionId();
	engine->AddScriptFunction(func);

	if (parent)
	{
		parent->childCallableTypes.PushLast(fdt);
		fdt->parentClass = parent;
	}

	return (int)callableTypes.GetLength()-1;
}
#endif

// interface
asDWORD asCModule::SetAccessMask(asDWORD mask)
{
	asDWORD old = accessMask;
	accessMask = mask;
	return old;
}

asCGlobalProperty* asCModule::GetGlobalProperty(asSNameSpace* ns, const char* prop)
{
	auto* globProp = scriptGlobals.FindFirst(prop, ns);
	if( globProp )
		return globProp;

	for (int i = 0, Count = importedModules.GetLength(); i < Count; ++i)
	{
		auto* importModule = importedModules[i];
		auto* importProp = importModule->scriptGlobals.FindFirst(prop, ns);
		if( importProp )
			return importProp;
	}

	return nullptr;
}

void asCModule::FindGlobalFunctions(const char* funcName, asSNameSpace* ns, asCArray<int>& outFuncs, bool lookForMixins)
{
	// Get the script declared global functions
	{
		globalFunctions.FindAll(funcName, ns, [&](asCScriptFunction* f)
		{
			if (lookForMixins != f->IsMixin())
				return;
			asASSERT(f->objectType == 0);
			outFuncs.PushLast(f->id);
		});
	}

	for (int i = 0, Count = importedModules.GetLength(); i < Count; ++i)
	{
		auto* importModule = importedModules[i];
		importModule->globalFunctions.FindAll(funcName, ns, [&](asCScriptFunction* f)
		{
			if (lookForMixins != f->IsMixin())
				return;
			asASSERT( f->objectType == 0 );
			outFuncs.PushLast(f->id);
		});
	}
}

void asCModule::RemoveTypesAndGlobalsFromEngineAvailability()
{
	for (asUINT n = 0, count = classTypes.GetLength(); n < count; ++n)
	{
		if (classTypes[n])
			engine->allScriptDeclaredTypes.Remove(classTypes[n]);
	}

	for (asUINT n = 0, count = enumTypes.GetLength(); n < count; ++n)
	{
		if (enumTypes[n])
			engine->allScriptDeclaredTypes.Remove(enumTypes[n]);
	}

	{
		for (asUINT n = 0, count = scriptGlobalsList.GetLength(); n < count; ++n)
		{
			asCGlobalProperty *desc = scriptGlobalsList[n];
			if (desc)
				engine->allScriptGlobalVariables.Remove(desc);
		}
	}

	{
		for (asUINT n = 0, count = globalFunctionList.GetLength(); n < count; ++n)
		{
			asCScriptFunction *desc = globalFunctionList[n];
			if (desc)
				engine->allScriptGlobalFunctions.Remove(desc);
		}
	}
}

// Restores exactly the engine lookup entries suppressed while a Canonical
// replacement is being built in a private candidate owner. Ownership remains
// in this module throughout staging, so this is deliberately lookup-only: it
// must not allocate script functions, global storage, or new type objects.
void asCModule::RestoreTypesAndGlobalsToEngineAvailability()
{
	if( engine == 0 )
		return;

	for( asUINT n = 0, count = classTypes.GetLength(); n < count; ++n )
	{
		if( classTypes[n] )
			engine->allScriptDeclaredTypes.Add(classTypes[n]);
	}

	for( asUINT n = 0, count = enumTypes.GetLength(); n < count; ++n )
	{
		if( enumTypes[n] )
			engine->allScriptDeclaredTypes.Add(enumTypes[n]);
	}

	for( asUINT n = 0, count = scriptGlobalsList.GetLength(); n < count; ++n )
	{
		asCGlobalProperty* const prop = scriptGlobalsList[n];
		if( prop && (prop->nameSpace != defaultNamespace || prop->name.StartsWith("__StaticType_")) )
			engine->allScriptGlobalVariables.Add(prop);
	}

	for( asUINT n = 0, count = globalFunctionList.GetLength(); n < count; ++n )
	{
		if( globalFunctionList[n] )
			engine->allScriptGlobalFunctions.Add(globalFunctionList[n]);
	}
}

void asCModule::PrepareCanonicalBuildCandidate(asCModule& candidate) const
{
	// The candidate is not registered in the engine module maps. It receives
	// only build-relevant configuration and importer visibility; the active
	// module continues to own public identity, user data, snapshots, and all
	// previous executable declarations until promotion succeeds.
	candidate.baseModuleName = baseModuleName;
	candidate.accessMask = accessMask;
	candidate.defaultNamespace = defaultNamespace;
	candidate.importedModules = importedModules;
	candidate.moduleDependencies = moduleDependencies;
	candidate.PreClassData = PreClassData;
	candidate.canonicalPreClassFacts = canonicalPreClassFacts;
	candidate.buildArtifactInvocationCallback = buildArtifactInvocationCallback;
	candidate.buildArtifactInvocationUserData = buildArtifactInvocationUserData;
	candidate.buildArtifactRestoreCallback = buildArtifactRestoreCallback;
	candidate.buildArtifactRestoreUserData = buildArtifactRestoreUserData;
	candidate.buildArtifactCompileResultCallback = buildArtifactCompileResultCallback;
	candidate.buildArtifactCompileResultUserData = buildArtifactCompileResultUserData;
}

int asCModule::EnsureCanonicalRuntimeTypeGeneration()
{
	if( runtimeTypeGeneration )
		return asSUCCESS;
	runtimeTypeGeneration = asCRuntimeTypeGeneration::Create(
		engine, name.AddressOf());
	return runtimeTypeGeneration ? asSUCCESS : asOUT_OF_MEMORY;
}

void asCModule::AdoptCanonicalRuntimeTypeBindings(
	asCRuntimeTypeBindingTable& bindings)
{
	asASSERT(runtimeTypeGeneration != 0);
	asASSERT(runtimeTypeGeneration == 0
		|| runtimeTypeGeneration->GetBindings().GetBindingCount() == 0);
	if( runtimeTypeGeneration )
	{
		runtimeTypeGeneration->GetBindings().SwapWith(bindings);
		for( asUINT n = 0; n < scriptFunctions.GetLength(); ++n )
		{
			if( scriptFunctions[n] )
				scriptFunctions[n]->SetRuntimeTypeGeneration(
					runtimeTypeGeneration);
		}
	}
}

void asCModule::TransferExecutableGenerationTo(asCModule& target)
{
	asASSERT(target.IsEmpty());
	asASSERT(target.runtimeTypeGeneration == 0);

	target.baseModuleName = MoveTemp(baseModuleName);
	target.defaultNamespace = defaultNamespace;
	target.importedModules.SwapWith(importedModules);
	target.moduleDependencies = MoveTemp(moduleDependencies);
	target.PreClassData = MoveTemp(PreClassData);
	target.scriptFunctions.SwapWith(scriptFunctions);
	target.globalFunctions.SwapWith(globalFunctions);
	target.globalFunctionList.SwapWith(globalFunctionList);
	target.bindInformations.SwapWith(bindInformations);
	target.templateInstances = MoveTemp(templateInstances);
	target.scriptGlobals.SwapWith(scriptGlobals);
	target.scriptGlobalsList.SwapWith(scriptGlobalsList);
	target.allLocalTypes.SwapWith(allLocalTypes);
	target.classTypes.SwapWith(classTypes);
	target.enumTypes.SwapWith(enumTypes);
	target.typeDefs.SwapWith(typeDefs);
	target.callableTypes.SwapWith(callableTypes);
	target.externalTypes.SwapWith(externalTypes);
	target.externalFunctions.SwapWith(externalFunctions);

	for( asUINT n = 0; n < target.classTypes.GetLength(); ++n )
	{
		if( target.classTypes[n] )
			target.classTypes[n]->module = &target;
	}
	for( asUINT n = 0; n < target.enumTypes.GetLength(); ++n )
	{
		if( target.enumTypes[n] )
			target.enumTypes[n]->module = &target;
	}
	for( asUINT n = 0; n < target.typeDefs.GetLength(); ++n )
	{
		if( target.typeDefs[n] )
			target.typeDefs[n]->module = &target;
	}
	for( asUINT n = 0; n < target.callableTypes.GetLength(); ++n )
	{
		if( target.callableTypes[n] )
		{
			target.callableTypes[n]->module = &target;
			if( target.callableTypes[n]->callableSignature )
				target.callableTypes[n]->callableSignature->module = &target;
		}
	}
	for( asUINT n = 0; n < target.scriptGlobalsList.GetLength(); ++n )
	{
		if( target.scriptGlobalsList[n] )
			target.scriptGlobalsList[n]->module = &target;
	}
	for( asUINT n = 0; n < target.bindInformations.GetLength(); ++n )
	{
		if( target.bindInformations[n]
			&& target.bindInformations[n]->importedFunctionSignature )
		{
			target.bindInformations[n]->importedFunctionSignature->module = &target;
		}
	}
	for( asUINT n = 0; n < target.scriptFunctions.GetLength(); ++n )
	{
		if( target.scriptFunctions[n] )
			target.scriptFunctions[n]->module = &target;
	}

	target.isGlobalVarInitialized = isGlobalVarInitialized;
	target.hasBreakPoints = hasBreakPoints;
	target.lastBytecodePublisher = lastBytecodePublisher;
	target.lastLegacyCompilerInvocationCount = lastLegacyCompilerInvocationCount;
	target.lastCreateDataTypeFromNodeCount = lastCreateDataTypeFromNodeCount;
	target.lastCanonicalCodeGenAstDigest = lastCanonicalCodeGenAstDigest;
	target.hasLastCanonicalCodeGenAstDigest = hasLastCanonicalCodeGenAstDigest;

	isGlobalVarInitialized = false;
	hasBreakPoints = false;
	lastBytecodePublisher = asBYTECODE_PUBLISHER_NONE;
	lastLegacyCompilerInvocationCount = 0;
	lastCreateDataTypeFromNodeCount = 0;
	ResetLastCanonicalCodeGenAstDigest();
}

void asCModule::RetireCanonicalRuntimeTypeGeneration()
{
	asCRuntimeTypeGeneration* const generation = runtimeTypeGeneration;
	if( generation == 0 )
		return;
	// A retired generation remains executable only through an explicit lease.
	// It must stop participating in name-based declaration lookup before its
	// containers move to the preallocated carrier. The public TypeId map is
	// deliberately not removed here: bytecode in that leased generation may
	// still project the generation-local numeric id until the carrier dies.
	RemoveTypesAndGlobalsFromEngineAvailability();
	runtimeTypeGeneration = 0;
	generation->Retire(*this);
	generation->Release();
}

void asCModule::ResetExecutableGenerationForReplacement()
{
	if( runtimeTypeGeneration )
		RetireCanonicalRuntimeTypeGeneration();
	else
		InternalReset();
	ReleaseCanonicalASTSnapshot();
}

void asCModule::PromoteCanonicalBuildCandidate(asCModule& candidate)
{
	asASSERT(IsEmpty());
	asASSERT(runtimeTypeGeneration == 0);
	candidate.TransferExecutableGenerationTo(*this);
	runtimeTypeGeneration = candidate.runtimeTypeGeneration;
	candidate.runtimeTypeGeneration = 0;
}

void asCModule::CollectUpdatedTypeReferences(asCModule* OldModule, asModuleReferenceUpdateMap& OutUpdateMap)
{
	OutUpdateMap.Modules.Add(OldModule, this);

	// Match each old class to a new class
	for (int ClassIndex = 0, ClassCount = OldModule->classTypes.GetLength(); ClassIndex < ClassCount; ++ClassIndex)
	{
		asCObjectType* OldClass = OldModule->classTypes[ClassIndex];
		asCObjectType* NewClass = nullptr;

		allLocalTypes.FindAllUntil(
			OldClass->name.AddressOf(),
			[&](asCTypeInfo* Type) -> bool
			{
				if ((Type->GetFlags() & asOBJ_SCRIPT_OBJECT) == 0)
					return false;
				if ((Type->GetFlags() & asOBJ_VALUE) != (OldClass->GetFlags() & asOBJ_VALUE))
					return false;

				if (Type->nameSpace == OldClass->nameSpace)
				{
					NewClass = (asCObjectType*)Type;
					return true;
				}

				return false;
			});

		if (NewClass != nullptr)
		{
			OutUpdateMap.Types.Add(OldClass, NewClass);
		}
	}

	// Match each old enum to a new enum
	for (int EnumIndex = 0, EnumCount = OldModule->enumTypes.GetLength(); EnumIndex < EnumCount; ++EnumIndex)
	{
		asCEnumType* OldEnum = OldModule->enumTypes[EnumIndex];
		asCEnumType* NewEnum = nullptr;

		allLocalTypes.FindAllUntil(
			OldEnum->name.AddressOf(),
			[&](asCTypeInfo* Type) -> bool
			{
				if ((Type->GetFlags() & asOBJ_ENUM) == 0)
					return false;

				if (Type->nameSpace == OldEnum->nameSpace)
				{
					NewEnum = (asCEnumType*)Type;
					return true;
				}

				return false;
			});

		if (NewEnum != nullptr)
		{
			OutUpdateMap.Types.Add(OldEnum, NewEnum);
		}
	}
}

static bool IsSameTypeInfoForReferenceUpdate(asModuleReferenceUpdateMap& OutUpdateMap, asCTypeInfo* Old, asCTypeInfo* New)
{
	if (Old == New)
		return true;
	if (Old == nullptr)
		return New == nullptr;
	else if (New == nullptr)
		return false;

	asCTypeInfo** Replacement = OutUpdateMap.Types.Find(Old);
	if (Replacement == nullptr)
	{
		// If this is a template type we still need to check if all template subtypes are the same,
		// because we haven't recreated a new template instance yet, but we probably will.
		if ((Old->flags & asOBJ_TEMPLATE) != 0 && (New->flags & asOBJ_TEMPLATE) != 0)
		{
			asCObjectType* OldTemplate = (asCObjectType*)Old;
			asCObjectType* NewTemplate = (asCObjectType*)New;

			if (OldTemplate->templateBaseType != NewTemplate->templateBaseType)
				return false;
			if (OldTemplate->templateSubTypes.GetLength() != NewTemplate->templateSubTypes.GetLength())
				return false;

			for (int i = 0, Count = OldTemplate->templateSubTypes.GetLength(); i < Count; ++i)
			{
				if (!OldTemplate->templateSubTypes[i].IsEqualExceptTypeInfo(NewTemplate->templateSubTypes[i]))
					return false;
				if (!IsSameTypeInfoForReferenceUpdate(OutUpdateMap, OldTemplate->templateSubTypes[i].GetTypeInfo(), NewTemplate->templateSubTypes[i].GetTypeInfo()))
					return false;
			}

			return true;
		}

		return false;
	}
	return *Replacement == New;
}

void asCModule::DiffForReferenceUpdate(asCModule* OldModule, asModuleReferenceUpdateMap& OutUpdateMap, bool& OutHadStructuralChanges)
{
	auto IsSameTypeInfo = [&](asCTypeInfo* Old, asCTypeInfo* New) -> bool
	{
		return IsSameTypeInfoForReferenceUpdate(OutUpdateMap, Old, New);
	};

	auto IsSameDataType = [&](const asCDataType& Old, const asCDataType& New) -> bool
	{
		if (!Old.IsEqualExceptTypeInfo(New))
			return false;

		if (!IsSameTypeInfoForReferenceUpdate(OutUpdateMap, Old.GetTypeInfo(), New.GetTypeInfo()))
			return false;

		return true;
	};

	auto IsSameFunctionSignature = [&](asCScriptFunction* Old, asCScriptFunction* New) -> bool
	{
		if (Old->parameterTypes.GetLength() != New->parameterTypes.GetLength())
			return false;
		if (Old->parameterNames.GetLength() != New->parameterNames.GetLength())
			return false;
		if (Old->defaultArgs.GetLength() != New->defaultArgs.GetLength())
			return false;
		if (Old->traits.traits != New->traits.traits)
			return false;
		if (!IsSameDataType(Old->returnType, New->returnType))
			return false;

		for (int i = 0, Count = Old->parameterTypes.GetLength(); i < Count; ++i)
		{
			if (!IsSameDataType(Old->parameterTypes[i], New->parameterTypes[i]))
				return false;
			if (Old->inOutFlags[i] != New->inOutFlags[i])
				return false;
		}

		for (int i = 0, Count = Old->parameterNames.GetLength(); i < Count; ++i)
		{
			if (Old->parameterNames[i] != New->parameterNames[i])
				return false;
		}

		for (int i = 0, Count = Old->defaultArgs.GetLength(); i < Count; ++i)
		{
			if (Old->defaultArgs[i] != nullptr)
			{
				if (New->defaultArgs[i] == nullptr)
					return false;
				if (*Old->defaultArgs[i] != *New->defaultArgs[i])
					return false;
			}
			else
			{
				if (New->defaultArgs[i] != nullptr)
					return false;
			}
		}

		if (Old->accessSpecifier != nullptr)
		{
			if (New->accessSpecifier == nullptr)
				return false;

			if (Old->accessSpecifier->name != New->accessSpecifier->name)
				return false;
		}
		else
		{
			if (New->accessSpecifier != nullptr)
				return false;
		}

		return true;
	};

	// Match each old class to a new class
	//[UE++]: Widen structural flag comparisons to preserve APV2 private high bits on the stock 2.38 layout.
	const asQWORD StructuralChangeTypeFlagsMask = ~asQWORD(asOBJ_POD);
	//[UE--]
	for (int ClassIndex = 0, ClassCount = OldModule->classTypes.GetLength(); ClassIndex < ClassCount; ++ClassIndex)
	{
		asCObjectType* OldClass = OldModule->classTypes[ClassIndex];
		asCObjectType* NewClass = (asCObjectType*)OutUpdateMap.Types.FindRef(OldClass);

		if (NewClass == nullptr)
		{
			OutHadStructuralChanges = true;
			continue;
		}

		// If something about the class has changed, mark it as a structural change
		if (OldClass->shadowType != NewClass->shadowType
			|| !IsSameTypeInfo(OldClass->derivedFrom, NewClass->derivedFrom)
			|| (OldClass->flags & StructuralChangeTypeFlagsMask) != (NewClass->flags & StructuralChangeTypeFlagsMask)
		)
		{
			OutHadStructuralChanges = true;
		}

		// Match all functions in the methods list, this will be either non-virtuals (structs), or virtual stubs
		int OldLocalMethodCount = 0;
		auto MatchFunctionId = [&](int FunctionId)
		{
			if (FunctionId == 0)
				return;
			asCScriptFunction* OldFunction = engine->scriptFunctions[FunctionId];
			if (OldFunction->objectType != OldClass)
				return;

			OldLocalMethodCount += 1;

			check(OldFunction->funcType == asEFuncType::asFUNC_SCRIPT);
			asCScriptFunction* NewFunction = nullptr;

			NewClass->methodTable.FindAllUntil(
				OldFunction->name.AddressOf(),
				[&](asCScriptFunction* Function) -> bool
				{
					if (Function->objectType != NewClass)
						return false;

					if (!IsSameFunctionSignature(OldFunction, Function))
						return false;

					NewFunction = Function;
					return true;
				});

			if (NewFunction != nullptr)
			{
				OutUpdateMap.Functions.Add(OldFunction, NewFunction);
			}
			else
			{
				OutHadStructuralChanges = true;
			}
		};

		for (int FunctionIndex = 0, FunctionCount = OldClass->methods.GetLength(); FunctionIndex < FunctionCount; ++FunctionIndex)
		{
			MatchFunctionId(OldClass->methods[FunctionIndex]);
		}

		if (NewClass->methods.GetLength() != OldLocalMethodCount)
			OutHadStructuralChanges = true;

		// Match constructors
		if (OldClass->beh.constructors.GetLength() == NewClass->beh.constructors.GetLength())
		{
			for (int i = 0, Count = OldClass->beh.constructors.GetLength(); i < Count; ++i)
			{
				asCScriptFunction* OldFunction = engine->scriptFunctions[OldClass->beh.constructors[i]];
				asCScriptFunction* NewFunction = engine->scriptFunctions[NewClass->beh.constructors[i]];

				if (IsSameFunctionSignature(OldFunction, NewFunction))
				{
					OutUpdateMap.Functions.Add(OldFunction, NewFunction);
				}
				else
				{
					OutHadStructuralChanges = true;
				}
			}
		}
		else
		{
			OutHadStructuralChanges = true;
		}

		// Match factories
		if (OldClass->beh.factories.GetLength() == NewClass->beh.factories.GetLength())
		{
			for (int i = 0, Count = OldClass->beh.factories.GetLength(); i < Count; ++i)
			{
				asCScriptFunction* OldFunction = engine->scriptFunctions[OldClass->beh.factories[i]];
				asCScriptFunction* NewFunction = engine->scriptFunctions[NewClass->beh.factories[i]];

				if (IsSameFunctionSignature(OldFunction, NewFunction))
				{
					OutUpdateMap.Functions.Add(OldFunction, NewFunction);
				}
				else
				{
					OutHadStructuralChanges = true;
				}
			}
		}
		else
		{
			OutHadStructuralChanges = true;
		}

		// Match destructor
		if (OldClass->beh.destruct != 0)
		{
			if (NewClass->beh.destruct == 0)
			{
				// If the old class had a destructor, we _must_ also have a destructor, or
				// all our replacement stuff goes out the window. We don't have the information about
				// parent properties to fix this yet, so we just add it always, right now
				OutHadStructuralChanges = true;
			}

			asCScriptFunction* OldFunction = engine->scriptFunctions[OldClass->beh.destruct];
			asCScriptFunction* NewFunction = engine->scriptFunctions[NewClass->beh.destruct];

			OutUpdateMap.Functions.Add(OldFunction, NewFunction);
		}
		else
		{
			if (NewClass->beh.destruct != 0)
				OutHadStructuralChanges = true;
		}

		// Match all the properties
		if (OldClass->localProperties.GetLength() != NewClass->localProperties.GetLength())
			OutHadStructuralChanges = true;

		for (int PropertyIndex = 0, PropertyCount = OldClass->localProperties.GetLength(); PropertyIndex < PropertyCount; ++PropertyIndex)
		{
			asCObjectProperty* OldProperty = OldClass->localProperties[PropertyIndex];

			asCObjectProperty* NewProperty = nullptr;
			NewClass->propertyTable.FindAllUntil(
				OldProperty->name.AddressOf(),
				[&](asCObjectProperty* Property) -> bool
				{
					if (OldProperty->isPrivate != Property->isPrivate)
						return false;
					if (OldProperty->isProtected != Property->isProtected)
						return false;

					if (!IsSameDataType(OldProperty->type, Property->type))
						return false;

					if (OldProperty->accessSpecifier != nullptr)
					{
						if (Property->accessSpecifier == nullptr)
							return false;

						if (OldProperty->accessSpecifier->name != Property->accessSpecifier->name)
							return false;
					}
					else
					{
						if (Property->accessSpecifier != nullptr)
							return false;
					}

					NewProperty = Property;
					return true;
				});

			if (NewProperty != nullptr)
			{
				OutUpdateMap.ObjectProperties.Add(OldProperty, NewProperty);
				OutUpdateMap.NewObjectPropertiesByOldTypeIdAndOldOffset.Add(
					TPair<int, int>(OldClass->GetTypeId(), OldProperty->byteOffset), NewProperty);
			}
			else
			{
				OutHadStructuralChanges = true;
			}
		}

		// Check if any access specifiers have changed
		for (int AccessSpecifierIndex = 0, AccessSpecifierCount = OldClass->accessSpecifiers.GetLength(); AccessSpecifierIndex < AccessSpecifierCount; ++AccessSpecifierIndex)
		{
			asSAccessSpecifier* OldAccessSpecifier = OldClass->accessSpecifiers[AccessSpecifierIndex];
			asSAccessSpecifier* NewAccessSpecifier = NewClass->GetAccessSpecifier(OldAccessSpecifier->name.AddressOf());

			if (NewAccessSpecifier != nullptr)
			{
				if (OldAccessSpecifier->bIsPrivate != NewAccessSpecifier->bIsPrivate)
					OutHadStructuralChanges = true;
				if (OldAccessSpecifier->bIsProtected != NewAccessSpecifier->bIsProtected)
					OutHadStructuralChanges = true;
				if (OldAccessSpecifier->bAnyReadOnly != NewAccessSpecifier->bAnyReadOnly)
					OutHadStructuralChanges = true;
				if (OldAccessSpecifier->bAnyEditDefaults != NewAccessSpecifier->bAnyEditDefaults)
					OutHadStructuralChanges = true;

				if (OldAccessSpecifier->permissions.GetLength() != NewAccessSpecifier->permissions.GetLength())
				{
					OutHadStructuralChanges = true;
				}
				else
				{
					for (int i = 0, Count = OldAccessSpecifier->permissions.GetLength(); i < Count; ++i)
					{
						auto& OldPermission = OldAccessSpecifier->permissions[i];
						auto& NewPermission = NewAccessSpecifier->permissions[i];

						if (OldPermission.accessName != NewPermission.accessName
							|| OldPermission.bInherited != NewPermission.bInherited
							|| OldPermission.bReadOnly != NewPermission.bReadOnly
							|| OldPermission.bEditDefaults != NewPermission.bEditDefaults)
						{
							OutHadStructuralChanges = true;
							break;
						}
					}
				}
			}
			else
			{
				OutHadStructuralChanges = true;
			}
		}
	}

	// Match each old enum to a new enum
	for (int EnumIndex = 0, EnumCount = OldModule->enumTypes.GetLength(); EnumIndex < EnumCount; ++EnumIndex)
	{
		asCEnumType* OldEnum = OldModule->enumTypes[EnumIndex];
		asCEnumType* NewEnum = (asCEnumType*)OutUpdateMap.Types.FindRef(OldEnum);

		if (NewEnum == nullptr)
		{
			OutHadStructuralChanges = true;
			continue;
		}

		// If the enum has changed, this is a structural change
		// TODO: This runs _before_ the enum receives its values, so we need to fix that!
		if (OldEnum->enumValues.GetLength() == NewEnum->enumValues.GetLength())
		{
			for (int i = 0, Count = OldEnum->enumValues.GetLength(); i < Count; ++i)
			{
				if (OldEnum->enumValues[i]->value != NewEnum->enumValues[i]->value
					|| OldEnum->enumValues[i]->name != NewEnum->enumValues[i]->name)
				{
					OutHadStructuralChanges = true;
					break;
				}
			}
		}
		else
		{
			OutHadStructuralChanges = true;
		}
	}

	// Match global functions
	for (int FunctionIndex = 0, FunctionCount = OldModule->globalFunctionList.GetLength(); FunctionIndex < FunctionCount; ++FunctionIndex)
	{
		asCScriptFunction* OldFunction = OldModule->globalFunctionList[FunctionIndex];
		if (OldFunction == nullptr)
			continue;

		asCScriptFunction* NewFunction = nullptr; 
		globalFunctions.FindAllUntil(OldFunction->name.AddressOf(), OldFunction->nameSpace, [&](asCScriptFunction* Function)
		{
			if (Function == nullptr)
				return false;

			if (!IsSameFunctionSignature(OldFunction, Function))
				return false;

			NewFunction = Function;
			return true;
		});

		if (NewFunction != nullptr)
		{
			OutUpdateMap.Functions.Add(OldFunction, NewFunction);
		}
		else
		{
			OutHadStructuralChanges = true;
		}
	}

	// Match global properties
	for (int GlobalIndex = 0, GlobalCount = OldModule->scriptGlobalsList.GetLength(); GlobalIndex < GlobalCount; ++GlobalIndex)
	{
		asCGlobalProperty* OldGlobal = OldModule->scriptGlobalsList[GlobalIndex];
		if (OldGlobal == nullptr)
			continue;

		asCGlobalProperty* NewGlobal = nullptr; 
		scriptGlobals.FindAllUntil(OldGlobal->name.AddressOf(), OldGlobal->nameSpace, [&](asCGlobalProperty* Global)
		{
			if (Global == nullptr)
				return false;
			if (!IsSameDataType(OldGlobal->type, Global->type))
				return false;

			NewGlobal = Global;
			return true;
		});

		if (NewGlobal != nullptr)
		{
			OutUpdateMap.GlobalProperties.Add(OldGlobal, NewGlobal);
		}
		else
		{
			OutHadStructuralChanges = true;
		}
	}
}

static void UpdateReferenceInTypeInfo(const asModuleReferenceUpdateMap& UpdateMap, asCTypeInfo*& TypeInfo, bool bHoldsRefCount)
{
	if (TypeInfo == nullptr)
		return;
	if (TypeInfo->module == nullptr)
		return;
	asCTypeInfo* Replacement = UpdateMap.Types.FindRef(TypeInfo);
	if (Replacement == nullptr)
	{
		check(TypeInfo->module->ReloadNewModule == nullptr);
		return;
	}
	if (bHoldsRefCount)
	{
		Replacement->AddRefInternal();
		if (TypeInfo != nullptr)
			TypeInfo->ReleaseInternal();
	}
	TypeInfo = Replacement;
}

static void UpdateReferenceInDataType(const asModuleReferenceUpdateMap& UpdateMap, asCDataType& DataType, bool bHoldsRefCount)
{
	if (asCTypeInfo* TypeInfo = DataType.GetTypeInfo())
	{
		if (TypeInfo->module == nullptr)
			return;
		asCTypeInfo* Replacement = UpdateMap.Types.FindRef(TypeInfo);
		if (Replacement == nullptr)
		{
			check(TypeInfo->module->ReloadNewModule == nullptr);
			return;
		}

		if (bHoldsRefCount)
		{
			Replacement->AddRefInternal();
			if (TypeInfo != nullptr)
				TypeInfo->ReleaseInternal();
		}

		DataType.SetTypeInfo(Replacement);
	}
}

static void UpdateReferenceInFunctionPointer(const asModuleReferenceUpdateMap& UpdateMap, asCScriptFunction*& Function, bool bHoldsRefCount)
{
	if (Function == nullptr)
		return;
	if (Function->module == nullptr)
	{
		if (Function->objectType == nullptr)
			return;
		if ((Function->objectType->flags & asOBJ_TEMPLATE) == 0)
			return;
	}

	asCScriptFunction* Replacement = UpdateMap.Functions.FindRef(Function);
	if (Replacement == nullptr)
	{
		checkSlow(Function->module == nullptr || Function->module->ReloadNewModule == nullptr);
		return;
	}

	if (bHoldsRefCount)
	{
		Replacement->AddRefInternal();
		if (Function != nullptr)
			Function->ReleaseInternal();
	}

	Function = Replacement;
}

void asCModule::UpdateReferencesInReflectionDataOnly(const asModuleReferenceUpdateMap& UpdateMap)
{
	auto UpdateTypeInfo = [&](asCTypeInfo*& TypeInfo, bool bHoldsRefCount)
	{
		UpdateReferenceInTypeInfo(UpdateMap, TypeInfo, bHoldsRefCount);
	};

	auto UpdateDataType = [&](asCDataType& DataType, bool bHoldsRefCount)
	{
		UpdateReferenceInDataType(UpdateMap, DataType, bHoldsRefCount);
	};

	auto UpdateModule = [&](asCModule*& Module)
	{
		asCModule* Replacement = UpdateMap.Modules.FindRef(Module);
		if (Replacement == nullptr)
		{
			check(Module->ReloadNewModule == nullptr);
			return;
		}

		Module = Replacement;
	};

	auto UpdateFunction = [&](asCScriptFunction*& Function, bool bHoldsRefCount)
	{
		UpdateReferenceInFunctionPointer(UpdateMap, Function, bHoldsRefCount);
	};

	auto UpdateFunctionId = [&](int FunctionId, bool bHoldsRefCount)
	{
		asCScriptFunction* Function = engine->scriptFunctions[FunctionId];
		if (Function == nullptr)
			return;
		if (Function->module == nullptr)
		{
			if (Function->objectType == nullptr)
				return;
			if ((Function->objectType->flags & asOBJ_TEMPLATE) == 0)
				return;
		}

		asCScriptFunction* Replacement = UpdateMap.Functions.FindRef(Function);
		if (Replacement == nullptr)
		{
			checkSlow(Function->module == nullptr || Function->module->ReloadNewModule == nullptr);
			return;
		}

		if (bHoldsRefCount)
		{
			Replacement->AddRefInternal();
			if (Function != nullptr)
				Function->ReleaseInternal();
		}

		Function = Replacement;
	};

	auto UpdateFunctionSignature = [&](asCScriptFunction* Function)
	{
		bool bHoldingReferences = (Function->scriptData != nullptr && Function->scriptData->byteCode.GetLength() != 0);
		UpdateDataType(Function->returnType, bHoldingReferences);
		for (int i = 0, Count = Function->parameterTypes.GetLength(); i < Count; ++i)
			UpdateDataType(Function->parameterTypes[i], bHoldingReferences);
	};

	for (int ClassIndex = 0, ClassCount = classTypes.GetLength(); ClassIndex < ClassCount; ++ClassIndex)
	{
		asCObjectType* Class = classTypes[ClassIndex];
		if (Class->derivedFrom != nullptr)
			UpdateTypeInfo((asCTypeInfo*&)Class->derivedFrom, true);

		for (int FunctionIndex = 0, FunctionCount = Class->methods.GetLength(); FunctionIndex < FunctionCount; ++FunctionIndex)
		{
			UpdateFunctionId(Class->methods[FunctionIndex], true);

			asCScriptFunction* Function = engine->scriptFunctions[Class->methods[FunctionIndex]];
			if (Function->objectType == Class)
				UpdateFunctionSignature(Function);
		}

		// Update constructors
		for (int i = 0, Count = Class->beh.constructors.GetLength(); i < Count; ++i)
		{
			asCScriptFunction* Function = engine->scriptFunctions[Class->beh.constructors[i]];
			UpdateFunctionSignature(Function);
		}

		// Update factories
		for (int i = 0, Count = Class->beh.factories.GetLength(); i < Count; ++i)
		{
			asCScriptFunction* Function = engine->scriptFunctions[Class->beh.factories[i]];
			UpdateFunctionSignature(Function);
		}

		// Update destructor
		if (Class->beh.destruct != 0)
		{
			asCScriptFunction* Function = engine->scriptFunctions[Class->beh.destruct];
			UpdateFunctionSignature(Function);
		}
		
		UpdateFunctionId(Class->beh.construct, true);
		UpdateFunctionId(Class->beh.copyconstruct, true);
		UpdateFunctionId(Class->beh.destruct, true);
		UpdateFunctionId(Class->beh.copy, true);
		UpdateFunctionId(Class->beh.factory, true);
		UpdateFunctionId(Class->beh.copyfactory, true);

		// Local properties should replace their type
		for (int PropertyIndex = 0, PropertyCount = Class->localProperties.GetLength(); PropertyIndex < PropertyCount; ++PropertyIndex)
		{
			asCObjectProperty* Property = Class->localProperties[PropertyIndex];
			UpdateDataType(Property->type, true);
		}
	}

	// Update global functions
	for (int FunctionIndex = 0, FunctionCount = globalFunctionList.GetLength(); FunctionIndex < FunctionCount; ++FunctionIndex)
	{
		asCScriptFunction* Function = globalFunctionList[FunctionIndex];
		if (Function == nullptr)
			continue;

		UpdateFunctionSignature(Function);
	}

	// Update global properties
	for (int GlobalIndex = 0, GlobalCount = scriptGlobalsList.GetLength(); GlobalIndex < GlobalCount; ++GlobalIndex)
	{
		asCGlobalProperty* Global = scriptGlobalsList[GlobalIndex];
		if (Global == nullptr)
			continue;

		UpdateDataType(Global->type, false);
	}

	// Isolated old Builder no longer owns in-flight global descriptions.

	// Update module references
	auto OldDependencies = MoveTemp(moduleDependencies);
	moduleDependencies.Reset();
	moduleDependencies.Reserve(OldDependencies.Num());

	for (const auto& DependencyElem : OldDependencies)
	{
		asCModule* DependencyModule = DependencyElem.Key;
		UpdateModule(DependencyModule);

		moduleDependencies.Add(DependencyModule, DependencyElem.Value);
	}

	for (int i = 0, Count = importedModules.GetLength(); i < Count; ++i)
		UpdateModule(importedModules[i]);
}

void asCModule::UpdateReferencesInScriptBytecode(const asModuleReferenceUpdateMap& UpdateMap)
{
	auto UpdateTypeId = [&](int& TypeId)
	{
		if (TypeId == 0)
			return;
		if (TypeId <= asTYPEID_LAST_PRIMITIVE)
			return;

		asCTypeInfo* TypeInfo = (asCTypeInfo*)engine->GetTypeInfoById(TypeId);
		asDWORD Flags = TypeId & ~(asTYPEID_MASK_SEQNBR | asTYPEID_MASK_OBJECT);

		UpdateReferenceInTypeInfo(UpdateMap, TypeInfo, false);
		TypeId = TypeInfo->GetTypeId() | Flags;
	};

	auto UpdateFunctionId = [&](int& FunctionId, bool bHoldsReference)
	{
		asCScriptFunction* Function = engine->scriptFunctions[FunctionId];
		UpdateReferenceInFunctionPointer(UpdateMap, Function, bHoldsReference);
		FunctionId = Function->GetId();
	};

	auto UpdateGlobalVariablePointer = [&](void*& GlobalPointer)
	{
		void* Replacement = UpdateMap.GlobalVariablePointers.FindRef(GlobalPointer);
		if (Replacement != nullptr)
			GlobalPointer = Replacement;
	};

	for (int FunctionIndex = 0, FunctionCount = scriptFunctions.GetLength(); FunctionIndex < FunctionCount; ++FunctionIndex)
	{
		asCScriptFunction* Function = scriptFunctions[FunctionIndex];
		if (Function == nullptr)
			continue;

		asCScriptFunction::ScriptFunctionData* scriptData = Function->scriptData;
		if (scriptData == nullptr)
			continue;

		for (int n = 0, Count = scriptData->objVariableTypes.GetLength(); n < Count; ++n)
		{
			UpdateReferenceInTypeInfo(UpdateMap, scriptData->objVariableTypes[n], true);
		}

		for (int n = 0, Count = scriptData->variables.GetLength(); n < Count; ++n)
		{
			UpdateReferenceInDataType(UpdateMap, scriptData->variables[n]->type, false);
		}

        for (auto& Signature : scriptData->IndirectCallSignatures)
            UpdateReferenceInFunctionPointer(UpdateMap, Signature.Value, false);

		// Go through the byte code and replace references to all resources used by the function
		asCArray<asDWORD>& bc = scriptData->byteCode;
		for( asUINT n = 0; n < bc.GetLength(); n += asBCTypeSize[asBCInfo[*(asBYTE*)&bc[n]].type] )
		{
			switch( *(asBYTE*)&bc[n] )
			{
			case asBC_TYPEID:
			case asBC_Cast:
				UpdateTypeId((int&)asBC_DWORDARG(&bc[n]));
				break;

			case asBC_ADDSi:
			case asBC_LoadThisR:
			case asBC_LoadRObjR:
			case asBC_LoadVObjR:
			{
				// For ADDSi, we should also make sure we update the offset being used if the type has changed,
				// because the property might be somewhere else now!
				int& TypeId = (int&)asBC_INTARG(&bc[n]);
				short& Offset = (short&)asBC_SWORDARG0(&bc[n]);

				asCTypeInfo* OldTypeInfo = (asCTypeInfo*)engine->GetTypeInfoById(TypeId);
				if (OldTypeInfo != nullptr && OldTypeInfo->module != nullptr)
				{
					asDWORD Flags = TypeId & ~(asTYPEID_MASK_SEQNBR | asTYPEID_MASK_OBJECT);
					asCTypeInfo* NewTypeInfo = UpdateMap.Types.FindRef(OldTypeInfo);

					if (NewTypeInfo != OldTypeInfo)
					{
						asCObjectProperty* NewProperty = UpdateMap.NewObjectPropertiesByOldTypeIdAndOldOffset.FindRef(
							TPair<int,int>(OldTypeInfo->GetTypeId(), Offset)
						);
						if (NewProperty != nullptr)
						{
							Offset = NewProperty->byteOffset;
							TypeId = NewTypeInfo->GetTypeId() | Flags;
						}
					}
				}
			}
			break;

			// Object types
			case asBC_OBJTYPE:
			case asBC_FREE:
			case asBC_REFCPY:
			case asBC_RefCpyV:
				UpdateReferenceInTypeInfo(UpdateMap, (asCTypeInfo*&)asBC_PTRARG(&bc[n]), true);
			break;

            case asBC_NativeReferenceRead:
            case asBC_NativeReferenceWrite:
            case asBC_NativeCallableRead:
            case asBC_NativeCallableWrite:
			case asBC_CopyScript:
			case asBC_FinConstruct:
				UpdateReferenceInTypeInfo(UpdateMap, (asCTypeInfo*&)asBC_PTRARG(&bc[n]), false);
			break;

			// Object type and function
			case asBC_ALLOC:
			{
				UpdateReferenceInTypeInfo(UpdateMap, (asCTypeInfo*&)asBC_PTRARG(&bc[n]), true);

				int& funcId = (int&)asBC_INTARG(&bc[n]+AS_PTR_SIZE);
				UpdateFunctionId(funcId, true);
			}
			break;

			// Global variables
			case asBC_PGA:
			case asBC_PshGPtr:
			case asBC_LDG:
			case asBC_PshG4:
			case asBC_LdGRdR4:
			case asBC_CpyGtoV4:
			case asBC_CpyVtoG4:
			case asBC_SetG4:
			{
				void*& gvarPtr = (void*&)asBC_PTRARG(&bc[n]);
				UpdateGlobalVariablePointer(gvarPtr);
			}
			break;

			// System functions
			case asBC_CALLSYS:
			case asBC_FuncPtr:
				UpdateReferenceInFunctionPointer(UpdateMap, (asCScriptFunction*&)asBC_PTRARG(&bc[n]), true);
			break;

			case asBC_Thiscall1:
				UpdateReferenceInFunctionPointer(UpdateMap, (asCScriptFunction*&)asBC_PTRARG(&bc[n]), false);
			break;

			// Functions
			case asBC_CALL:
			case asBC_CALLINTF:
			{
				int& funcId = (int&)asBC_INTARG(&bc[n]);
				UpdateFunctionId(funcId, true);
			}
			break;
			}
		}
	}
}

void asModuleReferenceUpdateMap::BuildReverseMap(asModuleReferenceUpdateMap& OutReverseMap)
{
	TMap<int, int> OldToNewTypeId;
	OldToNewTypeId.Reserve(Types.Num());

	for (auto Elem : Modules)
	{
		OutReverseMap.Modules.Add(Elem.Value, Elem.Key);
	}

	for (auto Elem : Types)
	{
		OldToNewTypeId.Add(Elem.Key->GetTypeId(), Elem.Value->GetTypeId());
		OutReverseMap.Types.Add(Elem.Value, Elem.Key);
	}

	for (auto Elem : Functions)
	{
		OutReverseMap.Functions.Add(Elem.Value, Elem.Key);
	}

	for (auto Elem : ObjectProperties)
	{
		OutReverseMap.ObjectProperties.Add(Elem.Value, Elem.Key);
	}

	for (auto Elem : GlobalProperties)
	{
		OutReverseMap.GlobalProperties.Add(Elem.Value, Elem.Key);
	}

	for (auto Elem : GlobalVariablePointers)
	{
		OutReverseMap.GlobalVariablePointers.Add(Elem.Value, Elem.Key);
	}

	for (auto Elem : NewObjectPropertiesByOldTypeIdAndOldOffset)
	{
		OutReverseMap.NewObjectPropertiesByOldTypeIdAndOldOffset.Add(
			TPair<int, int>(
				OldToNewTypeId.FindChecked(Elem.Key.Key),
				Elem.Value->byteOffset
			),
			OutReverseMap.ObjectProperties.FindChecked(Elem.Value)
		);
	}
}

END_AS_NAMESPACE
