#include "RuntimeJIT/AngelscriptRuntimeJITBackendRegistry.h"

#include "UObject/UObjectHash.h"

namespace AngelscriptRuntimeJITBackendRegistry_Private
{
	static bool IsConcreteBackendClass(const UClass* CandidateClass)
	{
		if (CandidateClass == nullptr)
		{
			return false;
		}
		if (CandidateClass->HasAnyClassFlags(
			CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
		{
			return false;
		}
		const FString Name = CandidateClass->GetName();
		if (Name.StartsWith(TEXT("SKEL_")) || Name.StartsWith(TEXT("REINST_")))
		{
			return false;
		}
		return true;
	}

	static FAngelscriptRuntimeJITFactoryMetadataSnapshot CopyMetadata(
		const FAngelscriptRuntimeJITBackendFactoryMetadata& Metadata)
	{
		FAngelscriptRuntimeJITFactoryMetadataSnapshot Out;
		Out.BackendId = Metadata.BackendId;
		Out.DisplayName = Metadata.DisplayName != nullptr ? Metadata.DisplayName : TEXT("");
		Out.SupportedPlatforms = Metadata.SupportedPlatforms;
		Out.SupportedConfigurations = Metadata.SupportedConfigurations;
		Out.SupportedCapabilities = Metadata.SupportedCapabilities;
		Out.CompileConcurrency = Metadata.CompileConcurrency;
		return Out;
	}
}

TArray<FAngelscriptRuntimeJITDiscoveredBackend>
	FAngelscriptRuntimeJITBackendRegistry::DiscoverAll()
{
	using namespace AngelscriptRuntimeJITBackendRegistry_Private;
	TArray<FAngelscriptRuntimeJITDiscoveredBackend> Results;

	if (!UObjectInitialized())
	{
		return Results;
	}

	TArray<UClass*> DerivedClasses;
	GetDerivedClasses(UAngelscriptRuntimeJITBackend::StaticClass(), DerivedClasses, true);
	for (UClass* CandidateClass : DerivedClasses)
	{
		if (!IsConcreteBackendClass(CandidateClass))
		{
			continue;
		}
		const UAngelscriptRuntimeJITBackend* const CDO =
			Cast<UAngelscriptRuntimeJITBackend>(CandidateClass->GetDefaultObject(false));
		if (CDO == nullptr)
		{
			continue;
		}

		FAngelscriptRuntimeJITDiscoveredBackend Entry;
		Entry.BackendClass = CandidateClass;
		Entry.CDO = CDO;
		Entry.bAvailable = CDO->IsBackendAvailable();
		Entry.Summary = CDO->GetBackendSummary();
		if (const FAngelscriptRuntimeJITBackendFactoryMetadata* const Meta = CDO->GetMetadata())
		{
			Entry.Metadata = CopyMetadata(*Meta);
			Entry.bMetadataValid = FAngelscriptRuntimeJITContract::ValidateFactoryMetadata(*Meta).IsValid();
		}
		Results.Add(MoveTemp(Entry));
	}

	Results.Sort([](
		const FAngelscriptRuntimeJITDiscoveredBackend& Left,
		const FAngelscriptRuntimeJITDiscoveredBackend& Right)
	{
		if (Left.Metadata.BackendId != Right.Metadata.BackendId)
		{
			return Left.Metadata.BackendId < Right.Metadata.BackendId;
		}
		const FString LeftName = Left.BackendClass ? Left.BackendClass->GetName() : FString();
		const FString RightName = Right.BackendClass ? Right.BackendClass->GetName() : FString();
		return LeftName < RightName;
	});
	return Results;
}

bool FAngelscriptRuntimeJITBackendRegistry::TryResolveBackendId(
	const FStringView Text,
	FAngelscriptRuntimeJITBackendId& OutBackendId,
	const TConstArrayView<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories)
{
	const FString Trimmed = FString(Text).TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return false;
	}

	// Check injected factories first by BackendId (case-insensitive)
	for (IAngelscriptRuntimeJITBackendFactory* Factory : InjectedFactories)
	{
		if (Factory == nullptr)
		{
			continue;
		}
		const FAngelscriptRuntimeJITBackendFactoryMetadata* const Meta = Factory->GetMetadata();
		if (Meta != nullptr && Meta->BackendId.IsValid()
			&& Trimmed.Equals(Meta->BackendId.ToString(), ESearchCase::IgnoreCase))
		{
			OutBackendId = Meta->BackendId;
			return true;
		}
	}

	// Check reflected UAngelscriptRuntimeJITBackend subclasses by BackendId or UClass name
	const TArray<FAngelscriptRuntimeJITDiscoveredBackend> Discovered = DiscoverAll();
	for (const FAngelscriptRuntimeJITDiscoveredBackend& Entry : Discovered)
	{
		if (!Entry.Metadata.BackendId.IsValid())
		{
			continue;
		}
		const FString IdStr = Entry.Metadata.BackendId.ToString();
		if (Trimmed.Equals(IdStr, ESearchCase::IgnoreCase))
		{
			OutBackendId = Entry.Metadata.BackendId;
			return true;
		}
		if (Entry.BackendClass != nullptr)
		{
			const FString ClassName = Entry.BackendClass->GetName();
			if (Trimmed.Equals(ClassName, ESearchCase::IgnoreCase)
				|| Trimmed.Equals(TEXT("U") + ClassName, ESearchCase::IgnoreCase))
			{
				OutBackendId = Entry.Metadata.BackendId;
				return true;
			}
		}
	}

	// Fall back to direct canonical BackendId syntax parse (lowercase kebab-case)
	const FString Lower = Trimmed.ToLower();
	return FAngelscriptRuntimeJITBackendId::TryParse(Lower, OutBackendId);
}

FString FAngelscriptRuntimeJITBackendRegistry::FormatDiscoveredBackendList(
	const TConstArrayView<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories)
{
	TArray<FString> Items;
	for (IAngelscriptRuntimeJITBackendFactory* Factory : InjectedFactories)
	{
		if (Factory != nullptr && Factory->GetMetadata() != nullptr
			&& Factory->GetMetadata()->BackendId.IsValid())
		{
			Items.AddUnique(Factory->GetMetadata()->BackendId.ToString());
		}
	}
	for (const FAngelscriptRuntimeJITDiscoveredBackend& Entry : DiscoverAll())
	{
		if (Entry.Metadata.BackendId.IsValid())
		{
			Items.AddUnique(FString::Printf(
				TEXT("%s (%s)"),
				*Entry.Metadata.BackendId.ToString(),
				Entry.bAvailable ? TEXT("available") : TEXT("unavailable")));
		}
	}
	if (Items.IsEmpty())
	{
		return TEXT("<none>");
	}
	return FString::Join(Items, TEXT(", "));
}

FAngelscriptRuntimeJITFactorySelection
	FAngelscriptRuntimeJITBackendRegistry::Select(
		const FAngelscriptRuntimeJITBackendId& BackendId,
		const EAngelscriptRuntimeJITPlatform Platform,
		const EAngelscriptRuntimeJITBuildConfiguration Configuration,
		const TConstArrayView<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories)
{
	using namespace AngelscriptRuntimeJITBackendRegistry_Private;
	FAngelscriptRuntimeJITFactorySelection Result;
	if (!BackendId.IsValid())
	{
		Result.Code =
			EAngelscriptRuntimeJITFactorySelectionCode::InvalidFactoryMetadata;
		Result.ValidationCode =
			EAngelscriptRuntimeJITContractValidationCode::InvalidBackendId;
		return Result;
	}

	struct FCandidate
	{
		IAngelscriptRuntimeJITBackendFactory* InjectedFactory = nullptr;
		const UAngelscriptRuntimeJITBackend* ReflectedBackend = nullptr;
		const FAngelscriptRuntimeJITBackendFactoryMetadata* Metadata = nullptr;
		bool bAvailable = true;
	};

	TArray<FCandidate> Matches;

	// 1. Check explicitly injected pure C++ factories (test / EngineConfig isolation)
	for (IAngelscriptRuntimeJITBackendFactory* Factory : InjectedFactories)
	{
		if (Factory == nullptr)
		{
			continue;
		}
		const FAngelscriptRuntimeJITBackendFactoryMetadata* const Metadata =
			Factory->GetMetadata();
		if (Metadata == nullptr)
		{
			continue;
		}
		if (Metadata->BackendId == BackendId)
		{
			Matches.Add({Factory, nullptr, Metadata, true});
		}
	}

	// 2. If no injected factory matched, scan reflection-discovered UObject backends
	if (Matches.IsEmpty())
	{
		const TArray<FAngelscriptRuntimeJITDiscoveredBackend> Discovered = DiscoverAll();
		for (const FAngelscriptRuntimeJITDiscoveredBackend& Entry : Discovered)
		{
			if (Entry.CDO == nullptr)
			{
				continue;
			}
			const FAngelscriptRuntimeJITBackendFactoryMetadata* const Metadata =
				Entry.CDO->GetMetadata();
			if (Metadata != nullptr && Metadata->BackendId == BackendId)
			{
				Matches.Add({nullptr, Entry.CDO, Metadata, Entry.bAvailable});
			}
		}
	}

	if (Matches.IsEmpty())
	{
		Result.Code =
			EAngelscriptRuntimeJITFactorySelectionCode::MissingBackend;
		return Result;
	}
	if (Matches.Num() != 1)
	{
		Result.Code =
			EAngelscriptRuntimeJITFactorySelectionCode::DuplicateBackendId;
		return Result;
	}
	if (!Matches[0].bAvailable)
	{
		Result.Code =
			EAngelscriptRuntimeJITFactorySelectionCode::MissingBackend;
		return Result;
	}
	const FAngelscriptRuntimeJITContractValidationResult Validation =
		FAngelscriptRuntimeJITContract::ValidateFactoryMetadata(
			*Matches[0].Metadata);
	if (!Validation.IsValid())
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			InvalidFactoryMetadata;
		Result.ValidationCode = Validation.Code;
		return Result;
	}
	const FAngelscriptRuntimeJITBackendFactoryMetadata& SelectedMetadata =
		*Matches[0].Metadata;
	if (!EnumHasAnyFlags(SelectedMetadata.SupportedPlatforms, Platform))
	{
		Result.Code =
			EAngelscriptRuntimeJITFactorySelectionCode::UnsupportedPlatform;
		return Result;
	}
	if (!EnumHasAnyFlags(
		SelectedMetadata.SupportedConfigurations, Configuration))
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			UnsupportedConfiguration;
		return Result;
	}

	Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::Selected;
	Result.InjectedFactory = Matches[0].InjectedFactory;
	Result.ReflectedBackend = Matches[0].ReflectedBackend;
	Result.Metadata = CopyMetadata(SelectedMetadata);
	return Result;
}

FAngelscriptRuntimeJITBackendSessionOwner::
	FAngelscriptRuntimeJITBackendSessionOwner(
		FAngelscriptRuntimeJITFactoryMetadataSnapshot InMetadata,
		const uint64 InEngineNamespace,
		const EAngelscriptRuntimeJITPlatform InPlatform,
		const EAngelscriptRuntimeJITBuildConfiguration InConfiguration,
		TUniquePtr<IAngelscriptRuntimeJITBackendSession> InSession)
	: Metadata(MoveTemp(InMetadata))
	, EngineNamespace(InEngineNamespace)
	, Platform(InPlatform)
	, Configuration(InConfiguration)
	, Session(MoveTemp(InSession))
{
}

FAngelscriptRuntimeJITBackendSessionOwner::
	~FAngelscriptRuntimeJITBackendSessionOwner() = default;

FAngelscriptRuntimeJITSessionCreateResult
	FAngelscriptRuntimeJITBackendSessionOwner::Create(
		const FAngelscriptRuntimeJITBackendSessionConfig& Config,
		const TConstArrayView<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories)
{
	FAngelscriptRuntimeJITSessionCreateResult Result;
	if (Config.StructSize != sizeof(Config))
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			InvalidFactoryMetadata;
		Result.ValidationCode =
			EAngelscriptRuntimeJITContractValidationCode::InvalidStructSize;
		return Result;
	}
	if (Config.AbiRevision != FAngelscriptRuntimeJITBackendAbi::Revision)
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			InvalidFactoryMetadata;
		Result.ValidationCode =
			EAngelscriptRuntimeJITContractValidationCode::UnsupportedRevision;
		return Result;
	}
	if (!Config.BackendId.IsValid())
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			InvalidFactoryMetadata;
		Result.ValidationCode =
			EAngelscriptRuntimeJITContractValidationCode::InvalidBackendId;
		return Result;
	}
	if (Config.Platform != EAngelscriptRuntimeJITPlatform::Win64
		&& Config.Platform != EAngelscriptRuntimeJITPlatform::Linux
		&& Config.Platform != EAngelscriptRuntimeJITPlatform::Mac)
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			InvalidFactoryMetadata;
		Result.ValidationCode =
			EAngelscriptRuntimeJITContractValidationCode::InvalidPlatform;
		return Result;
	}
	if (Config.Configuration
			!= EAngelscriptRuntimeJITBuildConfiguration::EditorDevelopment
		&& Config.Configuration
			!= EAngelscriptRuntimeJITBuildConfiguration::GameDevelopment
		&& Config.Configuration
			!= EAngelscriptRuntimeJITBuildConfiguration::Shipping)
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			InvalidFactoryMetadata;
		Result.ValidationCode =
			EAngelscriptRuntimeJITContractValidationCode::InvalidConfiguration;
		return Result;
	}
	if (Config.EngineNamespace == 0)
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			InvalidFactoryMetadata;
		Result.ValidationCode =
			EAngelscriptRuntimeJITContractValidationCode::InvalidEngineNamespace;
		return Result;
	}

	FAngelscriptRuntimeJITFactorySelection Selection =
		FAngelscriptRuntimeJITBackendRegistry::Select(
			Config.BackendId, Config.Platform, Config.Configuration, InjectedFactories);
	Result.Code = Selection.Code;
	Result.ValidationCode = Selection.ValidationCode;
	if (!Selection.IsSelected())
	{
		return Result;
	}

	// Strictly create pure C++ session on GameThread; worker threads never touch UObject
	TUniquePtr<IAngelscriptRuntimeJITBackendSession> Session =
		Selection.InjectedFactory != nullptr
			? Selection.InjectedFactory->CreateSession(Config)
			: Selection.ReflectedBackend->CreateSession(Config);
	if (!Session.IsValid())
	{
		Result.Code = EAngelscriptRuntimeJITFactorySelectionCode::
			InvalidFactoryMetadata;
		Result.ValidationCode = EAngelscriptRuntimeJITContractValidationCode::
			InvalidCompileResult;
		return Result;
	}
	Result.Owner = TUniquePtr<FAngelscriptRuntimeJITBackendSessionOwner>(
		new FAngelscriptRuntimeJITBackendSessionOwner(
			MoveTemp(Selection.Metadata),
			Config.EngineNamespace,
			Config.Platform,
			Config.Configuration,
			MoveTemp(Session)));
	return Result;
}

FAngelscriptRuntimeJITCompileResult
	FAngelscriptRuntimeJITBackendSessionOwner::Compile(
		const FAngelscriptRuntimeJITCompileSnapshotView& Snapshot)
{
	auto InvalidResult = [&Snapshot](
		const EAngelscriptRuntimeJITDiagnosticReason Reason)
	{
		FAngelscriptRuntimeJITCompileResult Result;
		Result.Outcome = EAngelscriptRuntimeJITCompileOutcome::InvalidInput;
		Result.Reason = Reason;
		Result.FunctionRevision = Snapshot.Header.FunctionRevision;
		Result.EntryAbiHash = Snapshot.Header.EntryAbiHash;
		return Result;
	};
	auto UnsupportedResult = [&Snapshot](
		const EAngelscriptRuntimeJITDiagnosticReason Reason)
	{
		FAngelscriptRuntimeJITCompileResult Result;
		Result.Outcome = EAngelscriptRuntimeJITCompileOutcome::Unsupported;
		Result.Reason = Reason;
		Result.FunctionRevision = Snapshot.Header.FunctionRevision;
		Result.EntryAbiHash = Snapshot.Header.EntryAbiHash;
		return Result;
	};

	const FAngelscriptRuntimeJITContractValidationResult SnapshotValidation =
		FAngelscriptRuntimeJITContract::ValidateSnapshot(Snapshot);
	if (!SnapshotValidation.IsValid())
	{
		return InvalidResult(
			SnapshotValidation.Code
				== EAngelscriptRuntimeJITContractValidationCode::InvalidEntryAbi
					? EAngelscriptRuntimeJITDiagnosticReason::EntryAbiMismatch
					: EAngelscriptRuntimeJITDiagnosticReason::MalformedSnapshot);
	}
	if (Snapshot.Header.BackendId != Metadata.BackendId
		|| Snapshot.Header.EngineNamespace != EngineNamespace
		|| Snapshot.Header.Platform != Platform
		|| Snapshot.Header.Configuration != Configuration)
	{
		return InvalidResult(
			EAngelscriptRuntimeJITDiagnosticReason::MalformedSnapshot);
	}

	const EAngelscriptRuntimeJITCapability Caps = Metadata.SupportedCapabilities;
	if (Snapshot.Header.Receiver != EAngelscriptRuntimeJITReceiverKind::None
		&& !EnumHasAnyFlags(Caps, EAngelscriptRuntimeJITCapability::ScriptMethods))
	{
		return UnsupportedResult(
			EAngelscriptRuntimeJITDiagnosticReason::UnsupportedReceiver);
	}

	switch (Snapshot.Header.FunctionProfile)
	{
	case EAngelscriptRuntimeJITFunctionProfile::ScalarWholeFunction:
		if (!EnumHasAnyFlags(Caps, EAngelscriptRuntimeJITCapability::ScalarWholeFunction))
		{
			return UnsupportedResult(
				EAngelscriptRuntimeJITDiagnosticReason::UnsupportedOpcode);
		}
		break;
	case EAngelscriptRuntimeJITFunctionProfile::ManagedValues:
		if (!EnumHasAnyFlags(Caps, EAngelscriptRuntimeJITCapability::ManagedValues))
		{
			return UnsupportedResult(
				EAngelscriptRuntimeJITDiagnosticReason::UnsupportedManagedValue);
		}
		break;
	case EAngelscriptRuntimeJITFunctionProfile::ExceptionCleanup:
		if (!EnumHasAnyFlags(Caps, EAngelscriptRuntimeJITCapability::Exceptions))
		{
			return UnsupportedResult(
				EAngelscriptRuntimeJITDiagnosticReason::ExceptionCleanup);
		}
		break;
	case EAngelscriptRuntimeJITFunctionProfile::SuspendOrLatent:
		return UnsupportedResult(
			EAngelscriptRuntimeJITDiagnosticReason::SuspendOrLatent);
	default:
		return InvalidResult(
			EAngelscriptRuntimeJITDiagnosticReason::MalformedSnapshot);
	}

	auto CompileAndValidate = [this, &Snapshot, &InvalidResult]()
	{
		FAngelscriptRuntimeJITCompileResult BackendResult =
			Session->Compile(Snapshot);
		if (!FAngelscriptRuntimeJITContract::ValidateCompileResult(
			Snapshot, BackendResult).IsValid())
		{
			return InvalidResult(
				EAngelscriptRuntimeJITDiagnosticReason::InvalidBackendResult);
		}
		return BackendResult;
	};

	if (RequiresSerializedCompilation())
	{
		FScopeLock Lock(&CompileMutex);
		return CompileAndValidate();
	}
	return CompileAndValidate();
}

void FAngelscriptRuntimeJITBackendSessionOwner::Cancel(
	const uint64 CancellationGeneration)
{
	// CompileConcurrency constrains compile calls. Cancel is the interruption
	// channel and must remain callable while a serialized compile is blocked.
	Session->Cancel(CancellationGeneration);
}
