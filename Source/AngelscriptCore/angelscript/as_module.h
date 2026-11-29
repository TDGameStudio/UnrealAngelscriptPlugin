/*
   AngelCode Scripting Library
   Copyright (c) 2003-2017 Andreas Jonsson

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
// as_module.h
//
// A class that holds a script module
//

#ifndef AS_MODULE_H
#define AS_MODULE_H

#include "as_config.h"
#include "as_symboltable.h"
#include "as_atomic.h"
#include "as_string.h"
#include "as_array.h"
#include "as_datatype.h"
#include "as_scriptfunction.h"
#include "as_property.h"
#include "as_buildartifact.h"
#include "as_runtime_type_binding.h"
#include "HAL/CriticalSection.h"

BEGIN_AS_NAMESPACE

enum asEBytecodePublisher
{
	asBYTECODE_PUBLISHER_NONE = 0,
	asBYTECODE_PUBLISHER_COMPILER = 1,
	asBYTECODE_PUBLISHER_CANONICAL_CODEGEN = 2,
};

struct asSSourceAnchor
{
	asCString section;
	asUINT sourceOffset = 0;
	asUINT sourceLength = 0;
	asUINT row = 0;
	asUINT column = 0;
};

enum class asEGeneratedSourceKind : asBYTE
{
	None,
	LiteralAsset,
	SubsystemAccessor,
	ClassHelper,
	StaticClassHelper,
	DelegateHelper,
	RangeBasedFor,
};

struct asSGeneratedSourceOrigin
{
	asEGeneratedSourceKind kind = asEGeneratedSourceKind::None;
	asCString generatorName;
	bool hasAuthoredAnchor = false;
	asSSourceAnchor authoredAnchor;
};

struct asSSourceSpan
{
	asCString section;
	asUINT sourceOffset = 0;
	asUINT sourceLength = 0;
	asUINT row = 0;
	asUINT column = 0;
	bool hasAuthoredOrigin = false;
	asSSourceAnchor authoredOrigin;
	bool hasGeneratedOrigin = false;
	asSGeneratedSourceOrigin generatedOrigin;
};

struct asSSourceProvenanceRange
{
	asUINT processedOffset = 0;
	asUINT processedLength = 0;
	bool hasAuthoredOrigin = false;
	asSSourceAnchor authoredOrigin;
	bool hasGeneratedOrigin = false;
	asSGeneratedSourceOrigin generatedOrigin;
};

// Build-generation input copied from the embedding-owned PreClass metadata at
// AddPreClassData. Canonical Sema consumes this immutable, pointer-free view;
// the original asPreClassData remains the Runtime registration/install shell.
struct asSCanonicalPreClassFact
{
	size_t propertyOffset;
	asCString shadowTypeStableKey;
	int shadowTypeAlignment;
	bool hasShadowType;

	asSCanonicalPreClassFact()
		: propertyOffset(0)
		, shadowTypeAlignment(0)
		, hasShadowType(false)
	{
	}
};

// TODO: import: Remove this when the imported functions are removed
const int FUNC_IMPORTED = 0x40000000;

class asCScriptEngine;
class asCBuilder;
class asCContext;
class asCConfigGroup;
class asCTypedefType;
class asCCallableType;
class asCModule;
struct asSNameSpace;

// One immutable Canonical generation lease.  The active asCModule owns one
// reference, and a retained AST snapshot owns another.  On replacement the
// module's executable/type/global containers move into the preallocated
// carrier; this keeps every generation-local pointer and public TypeId map
// dependency alive without retargeting any binding slot.
class asCRuntimeTypeGeneration
{
public:
	static asCRuntimeTypeGeneration* Create(
		asCScriptEngine* engine,
		const char* moduleName);
	int AddRef();
	int Release();

	asCRuntimeTypeBindingTable& GetBindings() { return bindings; }
	const asCRuntimeTypeBindingTable& GetBindings() const { return bindings; }
	void Retire(asCModule& source);
	bool IsRetired() const;
	asIScriptFunction* GetRetiredFunctionByDecl(const char* declaration) const;

private:
	asCRuntimeTypeGeneration();
	~asCRuntimeTypeGeneration();

	mutable asCAtomic refCount;
	asCRuntimeTypeBindingTable bindings;
	asCModule* retiredOwner;
	mutable volatile int32 retired;
};

struct sBindInfo
{
	asCScriptFunction *importedFunctionSignature;
	asCString          importFromModule;
	int                boundFunctionId;
};

struct sObjectTypePair
{
	asCObjectType *a;
	asCObjectType *b;
};

struct asModuleReferenceUpdateMap
{
	TMap<asCModule*, asCModule*> Modules;
	TMap<asCTypeInfo*, asCTypeInfo*> Types;
	TMap<asCScriptFunction*, asCScriptFunction*> Functions;
	TMap<asCObjectProperty*, asCObjectProperty*> ObjectProperties;
	TMap<asCGlobalProperty*, asCGlobalProperty*> GlobalProperties;
	TMap<void*, void*> GlobalVariablePointers;
	TMap<TPair<int, int>, asCObjectProperty*> NewObjectPropertiesByOldTypeIdAndOldOffset;
	TMap<asCObjectType*, asCObjectType*> TemplateInstances;

	ANGELSCRIPTCORE_API void BuildReverseMap(asModuleReferenceUpdateMap& OutReverseMap);
};


// TODO: import: Remove function imports. When I have implemented function
//               pointers the function imports should be deprecated.

// TODO: Need a separate interface for compiling scripts. The asIScriptCompiler
//       will have a target module, and will allow the compilation of an entire
//       script or just individual functions within the scope of the module
//
//       With this separation it will be possible to compile the library without
//       the compiler, thus giving a much smaller binary executable.

// TODO: There should be a special compile option that will let the application
//       recompile an already compiled script. The compiler should check if no
//       destructive changes have been made (changing function signatures, etc)
//       then it should simply replace the bytecode within the functions without
//       changing the values of existing global properties, etc.

//[UE++]: Rename export macro to match the runtime module rename.
class ANGELSCRIPTCORE_API asCModule : public asIScriptModule
//[UE--]
{
//-------------------------------------------
// Public interface
//--------------------------------------------
public:
	virtual asIScriptEngine *GetEngine() const;
	virtual void             SetName(const char *name);
	virtual const char      *GetName() const;
	virtual void             Discard();

	// Compilation
	virtual int         AddScriptSection(const char *name, const char *code, size_t codeLength, int lineOffset);
	// Fork-private overload. This does not extend asIScriptModule public ABI.
	int                 AddScriptSectionWithSourceProvenance(
		const char *name,
		const char *code,
		size_t codeLength,
		int lineOffset,
		const asSSourceProvenanceRange *ranges,
		asUINT rangeCount);
	virtual int         Build();
	virtual int         CompileFunction(const char *sectionName, const char *code, int lineOffset, asDWORD reserved, asIScriptFunction **outFunc);
	asEBytecodePublisher GetLastBytecodePublisher() const;
	void SetLastBytecodePublisher(asEBytecodePublisher publisher);
	// Build-provenance diagnostic. This is intentionally fork-internal rather
	// than public ABI: it lets the canonical cutover tests prove that the
	// selected canonical Build path did not enter asCCompiler at all.
	asUINT GetLastLegacyCompilerInvocationCount() const;
	void ResetLegacyCompilerInvocationCount();
	void RecordLegacyCompilerInvocation();
	// Build-provenance diagnostic. Fork-internal: proves CANONICAL Build did not
	// walk asCBuilder::CreateDataTypeFromNode. Type authority is Sema QualType.
	asUINT GetLastCreateDataTypeFromNodeCount() const;
	void ResetCreateDataTypeFromNodeCount();
	void RecordCreateDataTypeFromNode();
	// A deterministic, pointer-free digest of the sealed Canonical AST that
	// successfully reached CodeGen Commit(). It is diagnostic state only; cache
	// identity remains owned by Cache V2 rather than this transient build record.
	bool GetLastCanonicalCodeGenAstDigest(asQWORD& outDigest) const;
	void SetLastCanonicalCodeGenAstDigest(asQWORD digest);
	void ResetLastCanonicalCodeGenAstDigest();
	int PublishRestoredCanonicalASTSnapshot();
	void                SetBuildArtifactInvocationCallback(
		asBUILDARTIFACTINVOCATIONCALLBACK_t callback,
		void *callbackUserData);
	void                SetBuildArtifactRestoreCallback(
		asBUILDARTIFACTRESTORECALLBACK_t callback,
		void *callbackUserData);
	void                SetBuildArtifactCompileResultCallback(
		asBUILDARTIFACTCOMPILERESULTCALLBACK_t callback,
		void *callbackUserData);
	virtual asDWORD     SetAccessMask(asDWORD accessMask);
	virtual int         SetDefaultNamespace(const char *nameSpace);
	virtual const char *GetDefaultNamespace() const;

	// Script functions
	virtual asUINT             GetFunctionCount() const;
	virtual asIScriptFunction *GetFunctionByIndex(asUINT index) const;
	virtual asIScriptFunction *GetFunctionByDecl(const char *decl) const;
	virtual asIScriptFunction *GetFunctionByName(const char *name) const;
	virtual int                RemoveFunction(asIScriptFunction *func);

	// Script global variables
	// TODO: interface: Should be called InitGlobalVars, and should have a bool to reset in case already initialized
	virtual int         ResetGlobalVars(asIScriptContext *ctx);
	virtual asUINT      GetGlobalVarCount() const;
	//[UE++]: Expose stock 2.38 global lookup APIs on the APV2 module surface.
	virtual int         GetGlobalVarIndexByName(const char *name) const;
	virtual int         GetGlobalVarIndexByDecl(const char *decl) const;
	//[UE--]
	virtual const char *GetGlobalVarDeclaration(asUINT index, bool includeNamespace) const;
	virtual int         GetGlobalVar(asUINT index, const char **name, const char **nameSpace, int *typeId, bool *isConst) const;
	virtual void       *GetAddressOfGlobalVar(asUINT index);
	virtual int         RemoveGlobalVar(asUINT index);

	// Type identification
	virtual asUINT         GetObjectTypeCount() const;
	virtual asITypeInfo   *GetObjectTypeByIndex(asUINT index) const;
	virtual int            GetTypeIdByDecl(const char *decl) const;
	virtual asITypeInfo   *GetTypeInfoByName(const char *name) const;
	virtual asITypeInfo   *GetTypeInfoByDecl(const char *decl) const;

	// Enums
	virtual asUINT       GetEnumCount() const;
	virtual asITypeInfo *GetEnumByIndex(asUINT index) const;

	// Typedefs
	virtual asUINT       GetTypedefCount() const;
	virtual asITypeInfo *GetTypedefByIndex(asUINT index) const;

	// Dynamic binding between modules
	virtual asUINT      GetImportedFunctionCount() const;
	virtual int         GetImportedFunctionIndexByDecl(const char *decl) const;
	virtual const char *GetImportedFunctionDeclaration(asUINT importIndex) const;
	virtual const char *GetImportedFunctionSourceModule(asUINT importIndex) const;
	virtual int         BindImportedFunction(asUINT index, asIScriptFunction *func);
	virtual int         UnbindImportedFunction(asUINT importIndex);
	virtual int         BindAllImportedFunctions();
	virtual int         UnbindAllImportedFunctions();

	// Bytecode Saving/Loading
	virtual int SaveByteCode(asIBinaryStream *out, bool stripDebugInfo) const;
	virtual int LoadByteCode(asIBinaryStream *in, bool *wasDebugInfoStripped);

	// User data
	virtual void *SetUserData(void *data, asPWORD type);
	virtual void *GetUserData(asPWORD type) const;

	virtual void ImportModule(asIScriptModule* module);
	virtual void ClearImports();
	virtual int         SetASTRetentionPolicy(asEASTRetentionPolicy policy);
	virtual asEASTRetentionPolicy GetASTRetentionPolicy() const;
	virtual asIASTSnapshot* AcquireASTSnapshot(asDWORD apiVersion) const;

	void RemoveTypesAndGlobalsFromEngineAvailability();

//-----------------------------------------------
// Internal
//-----------------------------------------------
	asCModule(const char *name, asCScriptEngine *engine);
	~asCModule();

	void AddPreClassData(const char* name, asPreClassData Data);
	TMap<asCString, asPreClassData> PreClassData;
	const asSCanonicalPreClassFact* FindCanonicalPreClassFact(
		const asCString& className) const;
	TMap<asCString, asSCanonicalPreClassFact> canonicalPreClassFacts;

//protected:
	friend class asCScriptEngine;
	friend class asCBuilder;
	friend class asCContext;
	friend class asCRestore;

	void InternalReset();
	void ResetExecutableGenerationForReplacement();
	void RestoreTypesAndGlobalsToEngineAvailability();
	void PrepareCanonicalBuildCandidate(asCModule& candidate) const;
	void PromoteCanonicalBuildCandidate(asCModule& candidate);
	int EnsureCanonicalRuntimeTypeGeneration();
	void AdoptCanonicalRuntimeTypeBindings(
		asCRuntimeTypeBindingTable& bindings);
	void RetireCanonicalRuntimeTypeGeneration();
	void TransferExecutableGenerationTo(asCModule& target);
	void PublishCanonicalASTSnapshot(const char* provenance = "source-build");
	void ReleaseCanonicalASTSnapshot();
	asEASTRetentionPolicy astRetentionPolicy;
	bool astRetentionFrozen;
	int astGeneration;
	mutable FCriticalSection astSnapshotLock;
	asIASTSnapshot* astSnapshot;
	asCRuntimeTypeGeneration* runtimeTypeGeneration;
	asEBytecodePublisher lastBytecodePublisher;
	asUINT lastLegacyCompilerInvocationCount;
	asUINT lastCreateDataTypeFromNodeCount;
	asQWORD lastCanonicalCodeGenAstDigest;
	bool hasLastCanonicalCodeGenAstDigest;
#if WITH_ANGELSCRIPT_UNITTESTS
	void SetCanonicalSnapshotPreparationFailureForTesting(int failureCode);
	int testCanonicalSnapshotPreparationFailure;
#endif
	bool IsEmpty() const;
	bool HasExternalReferences(bool shuttingDown);

	int  CallInit(asIScriptContext *ctx);
	void CallExit();

	void JITCompile();

#ifndef AS_NO_COMPILER
	int  AddScriptFunction(int sectionIdx, int declaredAt, int id, const asCString &name, const asCDataType &returnType, const asCArray<asCDataType> &params, const asCArray<asCString> &paramNames, const asCArray<asETypeModifiers> &inOutFlags, const asCArray<asCString *> &defaultArgs, bool isInterface, asCObjectType *objType = 0, bool isGlobalFunction = false, asSFunctionTraits funcTraits = asSFunctionTraits(), asSNameSpace *ns = 0);
	int  AddScriptFunction(asCScriptFunction *func);
	//[UE++]: Preserve imported function traits when porting the stock 2.38 import surface.
	int  AddImportedFunction(int id, const asCString &name, const asCDataType &returnType, const asCArray<asCDataType> &params, const asCArray<asETypeModifiers> &inOutFlags, const asCArray<asCString *> &defaultArgs, asSFunctionTraits funcTraits, asSNameSpace *ns, const asCString &moduleName);
	int  AddImportedFunction(int id, const asCString &name, const asCDataType &returnType, const asCArray<asCDataType> &params, const asCArray<asETypeModifiers> &inOutFlags, const asCArray<asCString *> &defaultArgs, asSNameSpace *ns, const asCString &moduleName);
	//[UE--]
	int  AddCallableType(const asCString &name, asSNameSpace *ns, asCObjectType *parent);
#endif

	int                GetNextImportedFunctionId();
	asCScriptFunction *GetImportedFunction(int funcId) const;
	asCTypeInfo       *GetType(const char *type, asSNameSpace *ns);
	asCObjectType     *GetObjectType(const char *type, asSNameSpace *ns);
	asCGlobalProperty *AllocateGlobalProperty(const char *name, const asCDataType &dt, asSNameSpace *ns);
	void               UninitializeGlobalProp(asCGlobalProperty *prop);
	//[UE++]: Reintroduce the bounded stock restore helper surface while keeping APV2 storage containers.
	void               AddClassType(asCObjectType* type);
	void               AddEnumType(asCEnumType* type);
	void               AddTypeDef(asCTypedefType* type);
	void               AddCallableType(asCCallableType* type);
	void               ReplaceCallableType(asCCallableType *oldType, asCCallableType *newType);
	void               DetachDefinitionOwnedTypes();
	int  AttachDeclaredGlobalFunction(asCScriptFunction *func);
	//[UE--]

	asCString name;

	// Base name of the module, excluding any suffixes that get added during hotreload
	asCString baseModuleName;

	asCScriptEngine  *engine;
	asCBuilder       *builder;
	asBUILDARTIFACTINVOCATIONCALLBACK_t buildArtifactInvocationCallback;
	void             *buildArtifactInvocationUserData;
	asBUILDARTIFACTRESTORECALLBACK_t buildArtifactRestoreCallback;
	void             *buildArtifactRestoreUserData;
	asBUILDARTIFACTCOMPILERESULTCALLBACK_t buildArtifactCompileResultCallback;
	void             *buildArtifactCompileResultUserData;
	asCArray<asPWORD> userData;
	asDWORD           accessMask;
	asSNameSpace     *defaultNamespace;

	// This array holds all functions, class members, factories, etc that were compiled with the module.
	// These references hold an internal reference to the function object.
	asCArray<asCScriptFunction *>     scriptFunctions; // increases ref count
	// This array holds global functions declared in the module. These references are not counted,
	// as the same pointer is always present in the scriptFunctions array too.
	asCSymbolMap<asCScriptFunction*> globalFunctions; // doesn't increase ref count
	asCArray<asCScriptFunction*> globalFunctionList; // doesn't increase ref count
	// This array holds imported functions in the module.
	asCArray<sBindInfo *>             bindInformations; // increases ref count
	// This array holds template instance types created for the module's object types
	TArray<asCObjectType*>          templateInstances; // increases ref count

	// This array holds the global variables declared in the script
	asCSymbolMap<asCGlobalProperty*> scriptGlobals; // increases ref count
	asCArray<asCGlobalProperty*> scriptGlobalsList; // increases ref count
	bool                              isGlobalVarInitialized;
	bool hasBreakPoints = false;
	bool discarded = false;

	asCMapByName<asCTypeInfo*>    allLocalTypes;
	asCArray<asCModule*> importedModules;

	struct FModuleDependencyInfo
	{
		int FirstLineNumber;
		int FirstColumn;
		bool bIsHardValueDependency = false;
		bool bIsStructuralDependency = false;
	};

	TMap<asCModule*, FModuleDependencyInfo> moduleDependencies;

	// This array holds class and interface types
	asCArray<asCObjectType*>       classTypes; // increases ref count
	// This array holds enum types
	asCArray<asCEnumType*>         enumTypes; // increases ref count
	// This array holds typedefs
	asCArray<asCTypedefType*>      typeDefs; // increases ref count
	// This array holds the funcdefs declared in the module
	asCArray<asCCallableType*>      callableTypes; // increases ref count

	// This array holds types that have been explicitly declared with 'external'
	asCArray<asCTypeInfo*>       externalTypes; // doesn't increase ref count
	// This array holds functions that have been explicitly declared with 'external'
	asCArray<asCScriptFunction*> externalFunctions; // doesn't increase ref count

	enum class EReloadState
	{
		None,
		UpdateReferences,
		RecompiledOnlyCodeChanges,
		RecompiledWithStructuralChanges,
		QueuedForCompilation,
	};

	EReloadState ReloadState = EReloadState::None;
	asCModule* ReloadOldModule = nullptr;
	asCModule* ReloadNewModule = nullptr;

	asIScriptFunction *GetFunctionByDecl(asSNameSpace* ns, asCScriptFunction& func) const;
	asIScriptFunction *GetFunctionByName(asSNameSpace* ns, const char* name) const;
	asCGlobalProperty* GetGlobalProperty(asSNameSpace* ns, const char* prop);

	void CollectUpdatedTypeReferences(asCModule* OldModule, asModuleReferenceUpdateMap& OutUpdateMap);
	void DiffForReferenceUpdate(asCModule* OldModule, asModuleReferenceUpdateMap& OutUpdateMap, bool& OutHadStructuralChanges);
	void UpdateReferencesInReflectionDataOnly(const asModuleReferenceUpdateMap& UpdateMap);
	void UpdateReferencesInScriptBytecode(const asModuleReferenceUpdateMap& UpdateMap);

	void FindGlobalFunctions(const char* name, asSNameSpace* ns, asCArray<int>& outFuncs, bool lookForMixins);

	static asCGlobalProperty* InitializingGlobalProperty;
};

END_AS_NAMESPACE

#endif
