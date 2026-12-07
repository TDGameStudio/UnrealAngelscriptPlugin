#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "HAL/Event.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "Templates/Atomic.h"
#include "Templates/SharedPointer.h"

class asCDefinitionGraphLease;

namespace UE::Angelscript::ModuleCache
{
	/**
	 * Self-contained owned value snapshot handed off to FAsyncModuleCacheWriter.
	 * Holds zero raw pointers to live FAngelscriptEngine, FAngelscriptModuleDesc,
	 * or mutable asCDefinitions instances.
	 */
	struct ANGELSCRIPTRUNTIME_API FModuleCacheWriteBatch
	{
		FModuleCacheStoreConfig StoreConfig;
		TArray<FModuleCacheArtifact> UpdatedArtifacts;
		TArray<FString> DeletedModules;
		TArray<uint8> OptionalHostSnapshot;
		/** Optional retained immutable HostProcess graph lease to encode off the main thread. */
		TSharedPtr<asCDefinitionGraphLease, ESPMode::ThreadSafe> OptionalHostGraphLease;
		uint64 SequenceId = 0;
	};

	/**
	 * Thread-safe, single-consumer FIFO asynchronous writer for ModuleCache.aspack.
	 * Coalesces overlapping rapid updates/deletions per module in strict causal order
	 * so concurrent HotReload bursts can never invert versions or resurrect deleted modules.
	 */
	class ANGELSCRIPTRUNTIME_API FAsyncModuleCacheWriter
		: public TSharedFromThis<FAsyncModuleCacheWriter, ESPMode::ThreadSafe>
	{
	public:
		FAsyncModuleCacheWriter();
		~FAsyncModuleCacheWriter();

		/**
		 * Enqueue an owned write batch. When bSynchronous is true (or ThreadPool is unavailable /
		 * engine exit is requested), drains prior in-flight work and commits synchronously.
		 */
		void Enqueue(FModuleCacheWriteBatch&& Batch, bool bSynchronous = false);

		/** Block until all in-flight and coalesced pending batches finish writing to disk. */
		void Flush();

		/** Returns true if a background commit is currently running or pending batches remain queued. */
		bool HasPendingWrites() const;

		/** Total number of disk commits completed by this writer (for diagnostics & tests). */
		uint64 GetCompletedCommitCount() const { return CompletedCommitCount.Load(); }

		/** Total number of batches accepted via Enqueue() (for coalescing diagnostics & tests). */
		uint64 GetEnqueuedBatchCount() const { return EnqueuedBatchCount.Load(); }

	private:
		struct FCoalescedTargetBatch
		{
			FModuleCacheStoreConfig StoreConfig;
			TMap<FString, FModuleCacheArtifact> UpdatedByModuleName;
			TSet<FString> DeletedModules;
			TArray<uint8> OptionalHostSnapshot;
			TSharedPtr<asCDefinitionGraphLease, ESPMode::ThreadSafe> OptionalHostGraphLease;
			uint64 LatestSequenceId = 0;
		};

		static FString MakeTargetKey(const FModuleCacheStoreConfig& Config);
		static void CommitBatchToDisk(FModuleCacheWriteBatch&& Batch);
		void WorkerLoop();

		mutable FCriticalSection QueueMutex;
		TArray<FString> PendingTargetOrder;
		TMap<FString, FCoalescedTargetBatch> PendingByTarget;
		bool bWorkerRunning = false;
		FEventRef IdleEvent;
		TAtomic<uint64> NextSequenceId{ 1 };
		TAtomic<uint64> EnqueuedBatchCount{ 0 };
		TAtomic<uint64> CompletedCommitCount{ 0 };
	};
}
