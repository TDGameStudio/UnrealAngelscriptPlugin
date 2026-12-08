/* Maintained Unreal AngelScript fork — explicit declaration compilation phases. */
#pragma once

#include "frontend/Parser/as_parser.h"
#include "frontend/Compile/as_shared_symbol_index.h"
#include "frontend/Sema/as_list_initializer.h"
#include "frontend/Sema/as_external_semantics.h"
#include <memory>
#include "Containers/Set.h"
#include "as_definitions.h"

BEGIN_AS_NAMESPACE

class asCDefinitions;

enum class asECompilationPhase : uint8 { Collecting, DeclarationsCollected, DeclarationsResolved, BodiesAnalyzed, ASTVerified, Failed };

	struct asSBodyAnalysisStatistics
	{
		int32 RequestedWorkers = 0;
		int32 StartedWorkers = 0;
		int32 AnalyzedFragments = 0;
	};

	class ANGELSCRIPTCORE_API asCCompilationSession
	{
	public:
		asCCompilationSession(asCSourceManager Sources, asCDiagnosticsEngine& Diagnostics, FString StableScope);
		asCCompilationSession(asCSourceManager Sources, asCDiagnosticsEngine& Diagnostics,
			FString StableScope, TSharedRef<asCTypeContext, ESPMode::ThreadSafe> TypeContext,
            bool ReadOnlyValueParameters = false);
		bool CollectSource(asCPreprocessor& Preprocessor, const asSDirectiveProcessResult& Input, FString LogicalSourceKey);
		bool AddExternalDefinitions(asCDefinitions* Set);
		bool AttachSharedSymbolIndex(TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> Snapshot);
		bool RefreshSharedSymbolIndex(TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> Snapshot);
		const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>& GetSharedSymbolIndex() const { return SharedSymbolIndex; }
		asCTypeInfo* FindExternalTypeInfo(const asSStableKey& Key) const;
		TArray<asCDefinitions*> GetExternalDefinitionDependencies() const;
		int32 GetMaterializedExternalTypeCount() const;
		int32 GetMaterializedExternalCallableNameCount() const;
		int32 GetReferencedExternalDefinitionCount() const;
		bool RetainNativeTemplateDependencies(asCDefinitions& Definitions) const;
		bool AdoptBodyNativeTemplateDependencies(asCDefinitions& Definitions) const;
		asCQualType ResolveTypeSyntax(const asSTypeSyntax& Syntax, const asCDecl& Scope);
		bool ResolveListInitializer(asCQualType Type, asSListInitialization& Out);
		asCRecordDecl* FindRecordDeclaration(const asSStableKey& Identity) const;
		asCNamedDecl* FindNominalDeclaration(const asSStableKey& Identity) const;
		bool CloseDeclarationBarrier();
		bool AppendSyntheticSource(FString LogicalSourceKey, const FString& Code);
		bool AppendSyntheticRecordMembers(asCRecordDecl& Record, FString LogicalSourceKey, const FString& MemberCode);
		bool ResolveDeclarations(int32 WorkerCount);
		bool AnalyzeBodies(int32 WorkerCount);
		bool VerifyAST();
		const FString& GetVerificationError() const { return VerificationError; }
		const asSBodyAnalysisStatistics& GetBodyAnalysisStatistics() const { return BodyStatistics; }
		bool CollectSourceAfterBarrierForTesting() const { return false; }
		asECompilationPhase GetPhase() const { return Phase; }
		TConstArrayView<asCDeclarationFragment> GetFragments() const { return MakeArrayView(Fragments); }
		asCTranslationUnitDecl* GetTranslationUnit() const { return TranslationUnit; }
		TConstArrayView<asCDecl*> Lookup(const FString& Name) const;
		TConstArrayView<asCDecl*> LookupInScope(const FString& Name, const asCDecl& Declaration) const;
		TConstArrayView<asSExternalCallable> FindExternalCallables(const FString& Name) const;
		TArray<asSExternalCallable> FindExternalMemberCallables(const asSStableKey& Owner, const FString& Name) const;
		asSExternalProperty FindExternalProperty(const asSStableKey& Owner, const FString& Name) const;
		asSExternalGlobal FindExternalGlobal(const FString& Name, const asCDecl& Declaration) const;
		TConstArrayView<asCBodyFragment> GetBodyFragments() const { return MakeArrayView(BodyFragments); }
		FString SerializeStableProjection() const;
		FString SerializeStableBodyProjection() const;
		FString SerializeStableBodyDiagnostics() const;
		FString SerializeStableDiagnostics() const;
		bool IsPublishable() const { return (Phase == asECompilationPhase::DeclarationsResolved || Phase == asECompilationPhase::BodiesAnalyzed || Phase == asECompilationPhase::ASTVerified) && !bHasErrors; }
		bool AreBodiesAnalyzed() const { return (Phase == asECompilationPhase::BodiesAnalyzed || Phase == asECompilationPhase::ASTVerified) && !bHasErrors; }
		bool IsASTVerified() const { return Phase == asECompilationPhase::ASTVerified && !bHasErrors; }
		bool HasRecoveryNodes() const { return bHasRecoveryNodes; }
		asCASTContext& GetASTContext() { return Context; }
		const asCASTContext& GetASTContext() const { return Context; }
		asSStableKey GetModuleIdentity(const FString& LogicalSourceKey) const { const auto* Key = ModuleIdentities.Find(LogicalSourceKey); return Key ? *Key : asSStableKey{}; }
		asCType* GetDeclaredType(const asSStableKey& Identity) const { auto* Type = DeclaredTypes.Find(Identity); return Type ? *Type : nullptr; }
		asQWORD GetInheritedReferenceFlags(const asSStableKey& Identity) const;
		asEReferenceTypeRelation GetReferenceTypeRelation(const asSStableKey& From, const asSStableKey& To) const;
		asCSema& GetSema() { return Sema; }
		asCDiagnosticsEngine& GetDiagnosticsEngine() const { return Diagnostics; }
		const asCDefinitions* GetFrozenDefinitions() const { return FrozenDefinitions; }
		void BindFrozenDefinitions(const asCDefinitions* Set);
		void SetTwoPhaseDeclarationFirst(bool bEnabled) { bTwoPhaseDeclarationFirst = bEnabled; }
		bool IsTwoPhaseDeclarationFirst() const { return bTwoPhaseDeclarationFirst; }

	private:
		bool ImportExternalDefinitions(asCDefinitions* Set);
		void RecordReferencedExternalDefinitionUnlocked(asCDefinitions* Set) const;
		asCType* FindExternalType(const FString& Name) const;
		asCObjectType* FindExternalObject(const asSStableKey& Key) const;
		asCObjectType* FindExternalObjectUnlocked(const asSStableKey& Key) const;
		void MaterializeExternalCallablesUnlocked(const FString& Name) const;
		bool EnsureNativeTemplateInstance(const asCGenericType& Generic);
		bool ResolveConstantDeclarations();
		bool ResolveInferredDeclarations();
		bool ResolveAccessPolicies();
		bool ValidateRecordDeclarations();
		asSDirectiveProcessResult GetRetainedBodyInput(const asCSourceRange& Range) const;
		TConstArrayView<asCDecl*> LookupInBodyScope(const FString& Name, const asCDecl& Declaration) const;
		asCQualType ResolveStructuredType(const asSTypeSyntax& Syntax,
			const TFunction<asCType*(const FString&, bool)>& LookupType, int32 Depth = 0,
			FString* OutReason = nullptr);
		void SubmitSemanticGroup(const asCSourceRange& Range, FStringView CatalogReason, FStringView FragmentKey,
			TConstArrayView<asCSourceRange> RelatedRanges = {});

		asECompilationPhase Phase = asECompilationPhase::Collecting;
		mutable asCASTContext Context;
		asCDiagnosticsEngine& Diagnostics;
		asCSema Sema;
		FString StableScope;
        const bool bReadOnlyValueParameters;
		TArray<asSDirectiveProcessResult> SourceInputs;
		TArray<asCDeclarationFragment> Fragments;
		TArray<asCBodyFragment> BodyFragments;
		asCTranslationUnitDecl* TranslationUnit = nullptr;
		TMap<FString, TArray<asCDecl*>> CanonicalLookup;
		TMap<FString, TArray<asCDecl*>> QualifiedLookup;
		TMap<FString, asSStableKey> ModuleIdentities;
		TMap<asSStableKey, asCType*> DeclaredTypes;
		TMap<asSStableKey, asCRecordDecl*> RecordDeclarations;
		TMap<asSStableKey, asCNamedDecl*> NominalDeclarations;
		mutable TMap<FString, asCType*> ExternalTypes;
		TMap<FString, TArray<const asCGlobalProperty*>> ExternalGlobals;
		TMap<FString, asSExternalGlobal> ExternalEnumConstants;
		TArray<asCDefinitions*> ExternalDefinitions;
		mutable TMap<FString, TSharedPtr<const TArray<asSExternalCallable>, ESPMode::ThreadSafe>> ExternalCallables;
		// Keep prior immutable views alive while another body imports a new closed instance.
		mutable TArray<TSharedPtr<const TArray<asSExternalCallable>, ESPMode::ThreadSafe>> ExternalCallableStorage;
		TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> FrozenHostLayer;
		TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> SharedSymbolIndex;
		mutable TSet<FString> MaterializedSharedCallableNames;
		mutable TArray<asCDefinitions*> ReferencedExternalDefinitions;
		mutable TSet<asCDefinitions*> ReferencedExternalDefinitionSet;
		TSet<asSStableKey> DeclaredNativeTemplateInstances;
		TArray<asCDefinitionGraphLease> GeneratedExternalDefinitions;
		mutable std::mutex ExternalDefinitionsMutex;
		TMap<asSStableKey, asCObjectType*> ExternalObjects;
		TMap<asSStableKey, TMap<FString, asSExternalProperty>> ExternalProperties;
		TArray<FString> StableProjection;
		TArray<FString> StableDiagnostics;
		TArray<FString> StableBodyProjection;
		TArray<FString> StableBodyDiagnostics;
		bool bHasErrors = false;
		bool bHasRecoveryNodes = false;
		FString VerificationError;
		asSBodyAnalysisStatistics BodyStatistics;
		const asCDefinitions* FrozenDefinitions = nullptr;
		bool bTwoPhaseDeclarationFirst = false;
	};

END_AS_NAMESPACE
