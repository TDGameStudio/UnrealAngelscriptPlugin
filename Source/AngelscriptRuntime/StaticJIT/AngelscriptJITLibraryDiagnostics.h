#pragma once

#include "CoreMinimal.h"

#include "StaticJIT/AngelscriptJITLibrary.h"

#include <type_traits>

namespace FAngelscriptJITLibraryDiagnosticsAbi
{
	inline constexpr uint32 SchemaRevision = 3;
	inline constexpr uint32 MaximumFallbackChainCount = 8;
	inline constexpr uint32 MaximumBackendAttemptCount = 1u << 20;
	inline constexpr uint32 MaximumSemanticFunctionCount = 1u << 20;
	inline constexpr uint32 MaximumCallCount = 1u << 20;
}

enum class EAngelscriptJITLibraryDiagnosticSourceFlags : uint32
{
	None = 0,
	HasAuthoredSource = 1u << 0,
	HasGeneratedSource = 1u << 1,
};
ENUM_CLASS_FLAGS(EAngelscriptJITLibraryDiagnosticSourceFlags)

enum class EAngelscriptJITLibraryDiagnosticAttemptFlags : uint32
{
	None = 0,
	HasTypedDiagnostic = 1u << 0,
	HasSemanticFunction = 1u << 1,
	HasCallClosure = 1u << 2,
};
ENUM_CLASS_FLAGS(EAngelscriptJITLibraryDiagnosticAttemptFlags)

/** One owned-by-provider source coordinate; empty Section means unavailable. */
struct ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryDiagnosticSource
{
	uint32 StructSize = sizeof(FAngelscriptJITLibraryDiagnosticSource);
	const TCHAR* Section = TEXT("");
	uint32 Row = 0;
	uint32 Column = 0;
};

/** Flat semantic-function row referenced by one backend attempt. */
struct ANGELSCRIPTRUNTIME_API
FAngelscriptJITLibraryCanonicalFunctionDiagnostic
{
	uint32 StructSize =
		sizeof(FAngelscriptJITLibraryCanonicalFunctionDiagnostic);
	FAngelscriptStableFunctionKey FunctionKey;
	const TCHAR* Role = TEXT("NonRoot");
	uint32 RawTraitBits = 0;
	uint32 UnknownTraitBits = 0;
	const TCHAR* InvocationKind = TEXT("Global");
	const TCHAR* ReceiverKind = TEXT("None");
	int32 ReceiverParameterIndex = INDEX_NONE;
	const TCHAR* CanonicalASTState = TEXT("Missing");
	const TCHAR* CleanupPlanState = TEXT("Unverified");
	uint32 LifetimeProtocolRevision = 0;
	FAngelscriptHash256 LifetimeStableKey;
	FAngelscriptHash256 LifetimeABIKey;
	uint32 LifetimeActionFlags = 0;
	uint32 LifetimeExitPlanFlags = 0;
	uint32 LifetimeSupportedExitMask = 0;
	uint32 LifetimeRecordCount = 0;
	uint32 LifetimeExitPlanCount = 0;
	uint32 bNativeObjectFrameABIAvailable = 0;
	uint32 bHasSuspendState = 0;
	uint32 bHasExceptionCleanup = 0;
	uint32 bCleanupPlanCoversAllTransfers = 0;
	int32 ComponentIndex = INDEX_NONE;
	uint32 bRecursiveComponent = 0;
	const TCHAR* EligibilityReason = TEXT("None");
	const TCHAR* EligibilityDetail = TEXT("");
	FAngelscriptJITLibraryDiagnosticSource EligibilitySource;
};

/** Flat call row retaining both planner facts and actual emitted metadata. */
struct ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryTypedCallDiagnostic
{
	uint32 StructSize = sizeof(FAngelscriptJITLibraryTypedCallDiagnostic);
	FAngelscriptStableFunctionKey CallerFunctionKey;
	FAngelscriptStableFunctionKey CalleeFunctionKey;
	uint32 ExpressionIndex = MAX_uint32;
	EAngelscriptJITLibraryDiagnosticSourceFlags SourceFlags =
		EAngelscriptJITLibraryDiagnosticSourceFlags::None;
	FAngelscriptJITLibraryDiagnosticSource ProcessedSource;
	FAngelscriptJITLibraryDiagnosticSource AuthoredSource;
	FAngelscriptJITLibraryDiagnosticSource GeneratedSource;
	const TCHAR* TargetKind = TEXT("Unspecified");
	const TCHAR* Disposition = TEXT("Unsupported");
	const TCHAR* CalleeEligibilityReason = TEXT("None");
	const TCHAR* CalleeEligibilityDetail = TEXT("");
	FAngelscriptJITLibraryDiagnosticSource CalleeEligibilitySource;
	uint32 bHasNativeLinkageValidation = 0;
	const TCHAR* NativeLinkageValidation = TEXT("NotApplicable");
	const TCHAR* NativeLinkageValidationDetail = TEXT("");
	const TCHAR* CanonicalDeclaration = TEXT("");
	EAngelscriptJITNativeCallSiteRoute EmittedRoute =
		EAngelscriptJITNativeCallSiteRoute::Invalid;
	const TCHAR* EmittedCppCallee = TEXT("");
	const TCHAR* RuntimeDllCore = TEXT("");
	const TCHAR* MetadataRowSymbol = TEXT("");
	const TCHAR* RegisteredTarget = TEXT("");
	const TCHAR* DirectCppSymbol = TEXT("");
	FAngelscriptHash256 StableTargetKey;
	FAngelscriptHash256 ExpectedAbi;
	int32 ReferenceSlotIndex = INDEX_NONE;
};

/** One ordered backend attempt and its optional Typed diagnostic ranges. */
struct ANGELSCRIPTRUNTIME_API
FAngelscriptJITLibraryBackendAttemptDiagnostic
{
	uint32 StructSize =
		sizeof(FAngelscriptJITLibraryBackendAttemptDiagnostic);
	const TCHAR* BackendId = TEXT("");
	const TCHAR* Disposition = TEXT("Unsupported");
	const TCHAR* Detail = TEXT("");
	EAngelscriptJITLibraryDiagnosticAttemptFlags Flags =
		EAngelscriptJITLibraryDiagnosticAttemptFlags::None;
	const TCHAR* FallbackReason = TEXT("");
	const TCHAR* TypedDetail = TEXT("");
	FAngelscriptJITLibraryDiagnosticSource ProcessedSource;
	int32 PrimarySemanticFunctionIndex = INDEX_NONE;
	uint32 SemanticFunctionStart = 0;
	uint32 SemanticFunctionCount = 0;
	uint32 CallStart = 0;
	uint32 CallCount = 0;
	EAngelscriptJITExecutionCapability RequiredCapabilities =
		EAngelscriptJITExecutionCapability::None;
	EAngelscriptJITExecutionCapability AvailableCapabilities =
		EAngelscriptJITExecutionCapability::None;
	FAngelscriptHash256 ExecutionRequirementsIdentity;
	FAngelscriptHash256 AvailableCapabilityProfileIdentity;
	const TCHAR* ProfileKind = TEXT("Unavailable");
	const TCHAR* ExceptionControlState = TEXT("Unavailable");
	const TCHAR* ExceptionPayloadState = TEXT("Unavailable");
	uint32 bRecursionGuardAvailable = 0;
};

/** One packaged function row and its contiguous backend-attempt range. */
struct ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryFunctionDiagnostic
{
	uint32 StructSize = sizeof(FAngelscriptJITLibraryFunctionDiagnostic);
	FAngelscriptStableFunctionKey FunctionKey;
	const TCHAR* ActualBackendId = TEXT("");
	const TCHAR* Disposition = TEXT("Unsupported");
	const TCHAR* Detail = TEXT("");
	uint32 BackendAttemptStart = 0;
	uint32 BackendAttemptCount = 0;
};

/**
 * Optional immutable flat diagnostic catalog attached to one Provider view.
 * It is diagnostic metadata only and does not participate in artifact,
 * function, profile, entry-ABI, reference-slot, or route identity.
 */
struct ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryDiagnostics
{
	uint32 StructSize = sizeof(FAngelscriptJITLibraryDiagnostics);
	uint32 SchemaRevision =
		FAngelscriptJITLibraryDiagnosticsAbi::SchemaRevision;
	FAngelscriptHash256 DiagnosticDigest;
	const TCHAR* RequestKind = TEXT("StaticJITArtifact");
	const TCHAR* RequestedBackendId = TEXT("");
	const TCHAR* CaptureState = TEXT("Bytecode");
	const TCHAR* const* FallbackChain = nullptr;
	uint32 FallbackChainCount = 0;
	uint32 SourceCompilePassCount = 0;
	uint32 CompiledModuleCount = 0;
	uint32 CompiledFunctionCount = 0;
	uint32 CompiledTypeCount = 0;
	uint32 CompiledGlobalCount = 0;
	uint32 CompiledDescriptorCount = 0;
	uint32 CompiledDependencyCount = 0;
	uint32 CompiledExternalNativeCallCount = 0;
	uint32 EmitModuleCount = 0;
	uint32 bHasVerifiedCanonicalAST = 0;
	const TCHAR* TaskError = TEXT("");
	const FAngelscriptJITLibraryFunctionDiagnostic* Functions = nullptr;
	uint32 FunctionCount = 0;
	const FAngelscriptJITLibraryBackendAttemptDiagnostic* BackendAttempts =
		nullptr;
	uint32 BackendAttemptCount = 0;
	const FAngelscriptJITLibraryCanonicalFunctionDiagnostic*
		SemanticFunctions = nullptr;
	uint32 SemanticFunctionCount = 0;
	const FAngelscriptJITLibraryTypedCallDiagnostic* Calls = nullptr;
	uint32 CallCount = 0;
};

static_assert(std::is_standard_layout_v<FAngelscriptJITLibraryDiagnosticSource>);
static_assert(std::is_standard_layout_v<
	FAngelscriptJITLibraryCanonicalFunctionDiagnostic>);
static_assert(std::is_standard_layout_v<
	FAngelscriptJITLibraryTypedCallDiagnostic>);
static_assert(std::is_standard_layout_v<
	FAngelscriptJITLibraryBackendAttemptDiagnostic>);
static_assert(std::is_standard_layout_v<
	FAngelscriptJITLibraryFunctionDiagnostic>);
static_assert(std::is_standard_layout_v<FAngelscriptJITLibraryDiagnostics>);
