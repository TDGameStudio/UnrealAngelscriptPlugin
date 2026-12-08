#pragma once

#include "CoreMinimal.h"
#include "RuntimeJIT/AngelscriptRuntimeJITBackend.h"

#include <atomic>

#include "RuntimeJITMockBackends.generated.h"

namespace RuntimeJITMockState
{
	struct FBackendCounters
	{
		std::atomic<int32> SessionCreates{ 0 };
		std::atomic<int32> CompileCalls{ 0 };
		std::atomic<int32> CancelCalls{ 0 };
		std::atomic<int32> ExecuteCalls{ 0 };
		std::atomic<int32> LiveLeases{ 0 };
		std::atomic<int32> ReleasedLeases{ 0 };
		std::atomic<int32> ReturnOffset{ 0 };
		std::atomic<uint32> LastSymbolCount{ 0 };
		std::atomic<bool> bLastHadHelperTable{ false };
		std::atomic<bool> bLastHadSwitchEdge{ false };
		std::atomic<EAngelscriptRuntimeJITFunctionProfile> LastProfile{
			EAngelscriptRuntimeJITFunctionProfile::Unknown
		};

		void Reset(const int32 InReturnOffset = 0)
		{
			SessionCreates.store(0);
			CompileCalls.store(0);
			CancelCalls.store(0);
			ExecuteCalls.store(0);
			LiveLeases.store(0);
			ReleasedLeases.store(0);
			ReturnOffset.store(InReturnOffset);
			LastSymbolCount.store(0);
			bLastHadHelperTable.store(false);
			bLastHadSwitchEdge.store(false);
			LastProfile.store(EAngelscriptRuntimeJITFunctionProfile::Unknown);
		}
	};

	inline FBackendCounters& GetCountersA()
	{
		static FBackendCounters Counters;
		return Counters;
	}

	inline FBackendCounters& GetCountersB()
	{
		static FBackendCounters Counters;
		return Counters;
	}

	struct FLeasePayload
	{
		FBackendCounters* Counters = nullptr;
	};

	inline void ReleaseMockLease(void* UserData)
	{
		FLeasePayload* const Payload = static_cast<FLeasePayload*>(UserData);
		if (Payload != nullptr)
		{
			if (Payload->Counters != nullptr)
			{
				Payload->Counters->LiveLeases.fetch_sub(1);
				Payload->Counters->ReleasedLeases.fetch_add(1);
			}
			delete Payload;
		}
	}

	inline void MockEntryA(FScriptExecution&, asDWORD* FramePointer, asQWORD* OutValue)
	{
		FBackendCounters& C = GetCountersA();
		C.ExecuteCalls.fetch_add(1);
		if (OutValue != nullptr)
		{
			const int32 FirstArg = FramePointer != nullptr ? static_cast<int32>(FramePointer[0]) : 0;
			*OutValue = static_cast<asQWORD>(static_cast<uint32>(FirstArg + C.ReturnOffset.load()));
		}
	}

	inline void MockEntryB(FScriptExecution&, asDWORD* FramePointer, asQWORD* OutValue)
	{
		FBackendCounters& C = GetCountersB();
		C.ExecuteCalls.fetch_add(1);
		if (OutValue != nullptr)
		{
			const int32 FirstArg = FramePointer != nullptr ? static_cast<int32>(FramePointer[0]) : 0;
			*OutValue = static_cast<asQWORD>(static_cast<uint32>(FirstArg + C.ReturnOffset.load()));
		}
	}

	class FMockSession final : public IAngelscriptRuntimeJITBackendSession
	{
	public:
		FMockSession(FBackendCounters* InCounters, asJITFunction InEntry)
			: Counters(InCounters)
			, Entry(InEntry)
		{
			Counters->SessionCreates.fetch_add(1);
		}

		FAngelscriptRuntimeJITCompileResult Compile(
			const FAngelscriptRuntimeJITCompileSnapshotView& Snapshot) override
		{
			Counters->CompileCalls.fetch_add(1);
			Counters->LastSymbolCount.store(Snapshot.SymbolCount);
			Counters->bLastHadHelperTable.store(Snapshot.HelperTable != nullptr);
			Counters->LastProfile.store(Snapshot.Header.FunctionProfile);

			bool bSawSwitch = false;
			for (uint32 i = 0; i < Snapshot.ControlFlowEdgeCount; ++i)
			{
				if (Snapshot.ControlFlowEdges[i].Kind == EAngelscriptRuntimeJITControlFlowEdgeKind::Switch)
				{
					bSawSwitch = true;
					break;
				}
			}
			Counters->bLastHadSwitchEdge.store(bSawSwitch);

			FLeasePayload* Payload = new FLeasePayload{ Counters };
			Counters->LiveLeases.fetch_add(1);

			FAngelscriptRuntimeJITCodeLeaseView LeaseView;
			LeaseView.UserData = Payload;
			LeaseView.Release = &ReleaseMockLease;

			FAngelscriptRuntimeJITCompileResult Result;
			Result.Outcome = EAngelscriptRuntimeJITCompileOutcome::Compiled;
			Result.Reason = EAngelscriptRuntimeJITDiagnosticReason::None;
			Result.FunctionRevision = Snapshot.Header.FunctionRevision;
			Result.EntryAbiHash = Snapshot.Header.EntryAbiHash;
			Result.VMEntry = Entry;
			Result.CodeLease = FAngelscriptRuntimeJITCodeLease::Adopt(LeaseView);
			Result.CompileLatencyMicroseconds = 5;
			Result.CodeSize = 64;
			return Result;
		}

		void Cancel(const uint64) override
		{
			Counters->CancelCalls.fetch_add(1);
		}

	private:
		FBackendCounters* Counters = nullptr;
		asJITFunction Entry = nullptr;
	};

	inline FAngelscriptRuntimeJITBackendFactoryMetadata MakeMockMetadata(
		const TCHAR* IdText,
		const TCHAR* DisplayName)
	{
		FAngelscriptRuntimeJITBackendFactoryMetadata Meta;
		FAngelscriptRuntimeJITBackendId::TryParse(IdText, Meta.BackendId);
		Meta.DisplayName = DisplayName;
		Meta.SupportedPlatforms = EAngelscriptRuntimeJITPlatform::Win64
			| EAngelscriptRuntimeJITPlatform::Linux
			| EAngelscriptRuntimeJITPlatform::Mac;
		Meta.SupportedConfigurations =
			EAngelscriptRuntimeJITBuildConfiguration::EditorDevelopment
			| EAngelscriptRuntimeJITBuildConfiguration::GameDevelopment
			| EAngelscriptRuntimeJITBuildConfiguration::Shipping;
		Meta.SupportedCapabilities =
			EAngelscriptRuntimeJITCapability::ScalarWholeFunction
			| EAngelscriptRuntimeJITCapability::ScriptCalls
			| EAngelscriptRuntimeJITCapability::SystemCalls
			| EAngelscriptRuntimeJITCapability::ScriptMethods
			| EAngelscriptRuntimeJITCapability::GlobalsAndStrings
			| EAngelscriptRuntimeJITCapability::ManagedValues
			| EAngelscriptRuntimeJITCapability::Exceptions
			| EAngelscriptRuntimeJITCapability::LoopInterrupt
			| EAngelscriptRuntimeJITCapability::SwitchJumpTable;
		Meta.CompileConcurrency =
			EAngelscriptRuntimeJITCompileConcurrency::ConcurrentPerSession;
		return Meta;
	}

	/** Pure C++ mock factory for EngineConfig::InjectedRuntimeJITFactories tests */
	class FInjectedMockFactory final : public IAngelscriptRuntimeJITBackendFactory
	{
	public:
		FInjectedMockFactory(
			const TCHAR* IdText,
			const TCHAR* DisplayName,
			FBackendCounters* InCounters,
			asJITFunction InEntry)
			: Meta(MakeMockMetadata(IdText, DisplayName))
			, Counters(InCounters)
			, Entry(InEntry)
		{
		}

		const FAngelscriptRuntimeJITBackendFactoryMetadata* GetMetadata() const override
		{
			return &Meta;
		}

		TUniquePtr<IAngelscriptRuntimeJITBackendSession> CreateSession(
			const FAngelscriptRuntimeJITBackendSessionConfig&) override
		{
			return MakeUnique<FMockSession>(Counters, Entry);
		}

	private:
		FAngelscriptRuntimeJITBackendFactoryMetadata Meta;
		FBackendCounters* Counters = nullptr;
		asJITFunction Entry = nullptr;
	};
}

/** Reflection-discovered mock Runtime JIT backend A (mock-a) */
UCLASS()
class UAngelscriptMockRuntimeJITBackendA : public UAngelscriptRuntimeJITBackend
{
	GENERATED_BODY()
public:
	const FAngelscriptRuntimeJITBackendFactoryMetadata* GetMetadata() const override
	{
		static const FAngelscriptRuntimeJITBackendFactoryMetadata Meta =
			RuntimeJITMockState::MakeMockMetadata(TEXT("mock-a"), TEXT("Mock Runtime JIT A"));
		return &Meta;
	}

	TUniquePtr<IAngelscriptRuntimeJITBackendSession> CreateSession(
		const FAngelscriptRuntimeJITBackendSessionConfig&) const override
	{
		return MakeUnique<RuntimeJITMockState::FMockSession>(
			&RuntimeJITMockState::GetCountersA(),
			&RuntimeJITMockState::MockEntryA);
	}
};

/** Reflection-discovered mock Runtime JIT backend B (mock-b) */
UCLASS()
class UAngelscriptMockRuntimeJITBackendB : public UAngelscriptRuntimeJITBackend
{
	GENERATED_BODY()
public:
	const FAngelscriptRuntimeJITBackendFactoryMetadata* GetMetadata() const override
	{
		static const FAngelscriptRuntimeJITBackendFactoryMetadata Meta =
			RuntimeJITMockState::MakeMockMetadata(TEXT("mock-b"), TEXT("Mock Runtime JIT B"));
		return &Meta;
	}

	TUniquePtr<IAngelscriptRuntimeJITBackendSession> CreateSession(
		const FAngelscriptRuntimeJITBackendSessionConfig&) const override
	{
		return MakeUnique<RuntimeJITMockState::FMockSession>(
			&RuntimeJITMockState::GetCountersB(),
			&RuntimeJITMockState::MockEntryB);
	}
};
