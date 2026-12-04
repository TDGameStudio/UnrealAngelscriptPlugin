#pragma once

#include "CoreMinimal.h"

#include "StaticJIT/AngelscriptJITProjectGeneration.h"
#include "StaticJIT/AngelscriptJITLibraryRegistry.h"
#include "StaticJIT/AngelscriptJITLibraryRouter.h"
#include "StaticJIT/AngelscriptJITSourceAuthority.h"
#include "StaticJIT/StaticJITDiagnostics.h"

namespace AngelscriptEditor::StaticJIT
{
	enum class EAngelscriptJITPatchCompletionCode : uint8
	{
		Applied = 0,
		NoChanges,
		CompileFailed,
		PatchFailed,
		Cancelled,
	};

	struct FAngelscriptJITPatchCompletion
	{
		EAngelscriptJITPatchCompletionCode Code =
			EAngelscriptJITPatchCompletionCode::PatchFailed;
		FString Detail;
	};

	/** Testable boundary over the Editor-only Live Coding module. */
	class ANGELSCRIPTEDITOR_API IAngelscriptJITPatchBackend
	{
	public:
		IAngelscriptJITPatchBackend();
		virtual ~IAngelscriptJITPatchBackend();
		virtual bool IsAvailable(FString& OutReason) const = 0;
		virtual bool IsCompileInProgress() const = 0;
		virtual bool RequestCompile(
			TFunction<void(FAngelscriptJITPatchCompletion)> Completion) = 0;
	};

	enum class EAngelscriptJITRefreshCode : uint8
	{
		Idle = 0,
		WaitingForPatch,
		Succeeded,
		AlreadyCurrent,
		AlreadyInProgress,
		EngineUnavailable,
		AuthoritativeEngineStale,
		ScriptCompileFailed,
		ScaffoldRequired,
		GenerationFailed,
		PublicationFailed,
		MissingFullBuild,
		RequiresFullBuild,
		LiveCodingUnavailable,
		LiveCodingCompileInProgress,
		LiveCodingRequestFailed,
		LiveCodingNoChanges,
		LiveCodingCompileFailed,
		LiveCodingPatchFailed,
		LiveCodingCancelled,
		ProviderMissing,
		StaleProviderGeneration,
		UnexpectedProviderGeneration,
		IncompatibleProvider,
		RouteRefreshFailed,
	};

	struct FAngelscriptJITRefreshPreparation
	{
		bool bSuccess = false;
		EAngelscriptJITRefreshCode FailureCode =
			EAngelscriptJITRefreshCode::GenerationFailed;
		FString Detail;
		TOptional<FStaticJITDiagnostics::FPrePublicationFailureRecord>
			PrePublicationFailure;
		bool bHostModuleLoaded = false;
		FAngelscriptJITGenerationOutput GeneratedOutput;
		FAngelscriptJITProjectGenerationResult Publication;
	};

	struct FAngelscriptJITObservedProvider
	{
		bool bFound = false;
		FAngelscriptJITLibraryValidationResult Validation;
		FAngelscriptJITLibraryId ProviderId;
		FAngelscriptJITLibraryGeneration ProviderGeneration;
		FAngelscriptHash256 ArtifactSetDigest;
		FAngelscriptArtifactProfileKey ArtifactProfile;
		FAngelscriptHash256 NativeEnvironmentFingerprint;
	};

	struct FAngelscriptJITRefreshResult
	{
		EAngelscriptJITRefreshCode Code = EAngelscriptJITRefreshCode::Idle;
		FString Detail;
		TOptional<FStaticJITDiagnostics::FPrePublicationFailureRecord>
			PrePublicationFailure;
		FAngelscriptJITLibraryId ProviderId;
		FAngelscriptJITLibraryGeneration PreviousGeneration;
		FAngelscriptJITLibraryGeneration ExpectedGeneration;
		FAngelscriptHash256 ExpectedArtifactSetDigest;
		TArray<FString> AddedModuleSources;
		TArray<FString> RemovedModuleSources;
		FAngelscriptJITLibraryRegistrationResult ProviderRegistration;
		FAngelscriptJITLibraryRouteRefreshResult RouteRefresh;

		bool IsSuccess() const
		{
			return Code == EAngelscriptJITRefreshCode::Succeeded
				|| Code == EAngelscriptJITRefreshCode::AlreadyCurrent;
		}

		bool IsInProgress() const
		{
			return Code == EAngelscriptJITRefreshCode::WaitingForPatch;
		}
	};

	using FAngelscriptJITRefreshSourceAuthority = TFunction<
		FAngelscriptJITSourceAuthoritySnapshot(FStringView)>;
	using FAngelscriptJITRefreshPrepare = TFunction<
		FAngelscriptJITRefreshPreparation(
			FStringView,
			const FAngelscriptJITSourceAuthoritySnapshot&)>;
	using FAngelscriptJITRefreshProviderSnapshot = TFunction<
		TSharedPtr<const FAngelscriptJITLibraryRegistrySnapshot,
			ESPMode::ThreadSafe>()>;
	using FAngelscriptJITRefreshProviderObservation = TFunction<
		FAngelscriptJITObservedProvider(
			const FAngelscriptJITLibraryId&)>;
	using FAngelscriptJITRefreshProviderRegistration = TFunction<
		FAngelscriptJITLibraryRegistrationResult(
			const FAngelscriptJITLibraryId&)>;
	using FAngelscriptJITRefreshRoutePublication = TFunction<
		FAngelscriptJITLibraryRouteRefreshResult()>;

	struct FAngelscriptJITRefreshDependencies
	{
		FAngelscriptJITRefreshSourceAuthority CaptureAuthority;
		FAngelscriptJITRefreshPrepare Prepare;
		FAngelscriptJITRefreshProviderSnapshot GetProviderSnapshot;
		FAngelscriptJITRefreshProviderObservation ObserveProvider;
		FAngelscriptJITRefreshProviderRegistration RefreshProvider;
		FAngelscriptJITRefreshRoutePublication RefreshRoutes;
	};

	/**
	 * Explicit Generate/Refresh state machine. The service owns no generated or
	 * Provider memory; every completion re-validates copied Registry state before
	 * publishing Engine-local bindings.
	 */
	class ANGELSCRIPTEDITOR_API FAngelscriptJITRefreshService final
		: public TSharedFromThis<FAngelscriptJITRefreshService>
	{
	public:
		static TSharedRef<FAngelscriptJITRefreshService> CreateDefault();

		FAngelscriptJITRefreshService(
			TSharedRef<IAngelscriptJITPatchBackend> InPatchBackend,
			FAngelscriptJITRefreshDependencies InDependencies);
		~FAngelscriptJITRefreshService();

		bool Start(FStringView ProjectFile = {});
		const FAngelscriptJITRefreshResult& GetLastResult() const
		{
			return LastResult;
		}

	private:
		void CompletePatch(FAngelscriptJITPatchCompletion Completion);
		void Finish(EAngelscriptJITRefreshCode Code, FString Detail);

		TSharedRef<IAngelscriptJITPatchBackend> PatchBackend;
		FAngelscriptJITRefreshDependencies Dependencies;
		FAngelscriptJITRefreshResult LastResult;
		FAngelscriptJITGenerationOutput ExpectedOutput;
		bool bRequestActive = false;
	};
}
