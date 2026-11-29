/* Maintained Unreal AngelScript fork — concrete UE-aware frontend result. */
#pragma once

#include "Core/AngelscriptDescriptors.h"
#include "frontend/Compile/as_builder_stages.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/Compile/as_dependency_graph.h"

BEGIN_AS_NAMESPACE

enum class EAngelscriptPreprocessResultState : uint8
	{
		Failed,
		Parsed,
		Resolved,
	};

	struct ANGELSCRIPTRUNTIME_API FAngelscriptPreprocessResult
	{
		bool IsSuccess() const
		{
			return State == EAngelscriptPreprocessResultState::Resolved
				&& SemanticSession.IsValid()
				&& DeclarationDependencies.IsFinalized()
				&& BodyInvalidation.IsFinalized();
		}
		bool HasPublishableDescriptors() const { return IsSuccess() && !Modules.IsEmpty(); }
		EAngelscriptPreprocessResultState GetState() const { return State; }
		uint64 GetConfigurationDigest() const { return ConfigurationDigest; }
		TConstArrayView<TSharedRef<FAngelscriptModuleDesc>> GetModules() const { return MakeArrayView(Modules); }
		TConstArrayView<asSDiagnosticRecord> GetDiagnostics() const { return MakeArrayView(Diagnostics); }

		EAngelscriptPreprocessResultState State = EAngelscriptPreprocessResultState::Failed;
		uint64 ConfigurationDigest = 0;
		TSharedPtr<asCCompilationSession> SemanticSession;
		TArray<TSharedPtr<asSDirectiveProcessResult>> PreprocessingResults;
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FAngelscriptModuleDependencyGraph DeclarationDependencies;
		FAngelscriptBodyInvalidationGraph BodyInvalidation;
		TArray<asSDiagnosticRecord> Diagnostics;

		void RejectPublishableOutput();
	};

	ANGELSCRIPTRUNTIME_API FAngelscriptPreprocessResult asCompileDeclarations(
		const asCSourceManager& SourceManager,
		const asCPreprocessorConfiguration& Configuration,
		asCDiagnosticsEngine& Diagnostics,
		TConstArrayView<asSSemanticSourceInput> Sources,
		FString StableScope,
		int32 WorkerCount = 1);

END_AS_NAMESPACE
