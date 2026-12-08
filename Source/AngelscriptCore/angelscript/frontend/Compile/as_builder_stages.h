/* Maintained Unreal AngelScript fork — engine-independent frontend stages. */
#pragma once
#include "as_callable_storage.h"

#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Compile/as_compilation_session.h"
#include "as_bytecode_emission.h"
#include "as_definitions.h"
#include "Templates/SharedPointer.h"

BEGIN_AS_NAMESPACE
class asCBuilderState;
	struct FAngelscriptPreprocessResult;
	struct asSSemanticSourceInput
	{
		FString LogicalSourceKey;
		TArray<asCToken> RawTokens;
	};
	enum class asEBuilderStage : uint8
	{
		SourceReady, Lexed, Preprocessed, DeclarationsCollected, DeclarationsResolved,
		BodiesAnalyzed, ASTVerified, DefinitionsBuilt, LayoutsFinalized, DefinitionsFrozen, ByteCodeEmitted, Failed
	};

	struct asSBuilderOptions
	{
		FString StableScope;
		int32 WorkerCount = 1;
		int32 LexBatchSize = 4;
		asSDiagnosticOptions Diagnostics;
		TMap<FString, bool> PreprocessorFlags;
		bool PreprocessorIfdefRequiresEnabled = false;
		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> TypeContext;
		TArray<asCDefinitions*> Dependencies;
		TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> SharedSymbolIndex;
		asSNativeCallableLayouts NativeCallableLayouts;
        // Native interop may require recoverable type identity in inline values.
        bool TagSourceValueStorage=false;
        // Embedders may borrow authored value parameters as const references and keep scalar parameters read-only.
        bool ReadOnlyValueParameters=false;
		// Opt-in L1/L2 symbolic bytecode image optimization (verifier-gated).
		bool bOptimizeByteCode = false;
		// Emit asBC_JitEntry at each script function entry so JIT compilers receive OnFunctionReady/OnJITEntry.
		bool bIncludeJITInstructions = false;
		// Two-phase declaration-first stage order:
		// DeclarationsResolved -> DefinitionsBuilt -> LayoutsFinalized -> DefinitionsFrozen
		// -> BodiesAnalyzed -> ASTVerified -> ByteCodeEmitted.
		bool bTwoPhaseDeclarationFirst = false;
	};

	// An immutable observation of a completed attempt, not another AST or an
	// input format. Concrete phase products are owned by the Builder/session.
	struct asSBuilderStageResult
	{
		asEBuilderStage Stage = asEBuilderStage::SourceReady;
		bool Succeeded = false;
		FString Error;
		FString Text;
		FString Json;
		TArray<asSDiagnosticRecord> Diagnostics;
		TOptional<asEDefinitionResult> MetadataStatus;
		TSharedPtr<const asCDiagnosticResult, ESPMode::ThreadSafe> DiagnosticResult;
		bool bHasEmission = false;
		asEByteCodeEmissionStatus EmissionStatus = asEByteCodeEmissionStatus::InvalidInput;
		asSByteCodeEmissionFailure EmissionFailure;
	};

	ANGELSCRIPTCORE_API void asIngestByteCodeEmissionResult(
		asSBuilderStageResult& Stage,
		const asSByteCodeEmissionResult& Emitted);
END_AS_NAMESPACE
