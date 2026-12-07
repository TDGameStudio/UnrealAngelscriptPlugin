#include "ModuleCache/AngelscriptModuleCacheWriter.h"

#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "CoreGlobals.h"

#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "as_definitions_codec.h"
#include "EndAngelscriptHeaders.h"

namespace UE::Angelscript::ModuleCache
{
	FAsyncModuleCacheWriter::FAsyncModuleCacheWriter()
		: IdleEvent(EEventMode::ManualReset)
	{
		IdleEvent->Trigger();
	}

	FAsyncModuleCacheWriter::~FAsyncModuleCacheWriter()
	{
		Flush();
	}

	FString FAsyncModuleCacheWriter::MakeTargetKey(const FModuleCacheStoreConfig& Config)
	{
		return Config.WritableOverlayRoot + TEXT("|") + Config.Compat.ToShortDirName();
	}

	void FAsyncModuleCacheWriter::CommitBatchToDisk(FModuleCacheWriteBatch&& Batch)
	{
		if (!Batch.StoreConfig.bAllowWrites)
		{
			return;
		}
		FModuleCacheStore WriterStore(Batch.StoreConfig);
		if (Batch.OptionalHostSnapshot.IsEmpty()
			&& Batch.OptionalHostGraphLease.IsValid()
			&& Batch.OptionalHostGraphLease->Get() != nullptr
			&& !IFileManager::Get().FileExists(*WriterStore.GetOverlayPackPath()))
		{
			AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::Encode(
				*Batch.OptionalHostGraphLease->Get(),
				Batch.OptionalHostSnapshot);
		}
		WriterStore.CommitOverlayBatch(
			Batch.UpdatedArtifacts,
			Batch.DeletedModules,
			Batch.OptionalHostSnapshot);
	}

	void FAsyncModuleCacheWriter::Enqueue(FModuleCacheWriteBatch&& Batch, bool bSynchronous)
	{
		if (!Batch.StoreConfig.bAllowWrites)
		{
			return;
		}
		if (Batch.UpdatedArtifacts.IsEmpty()
			&& Batch.DeletedModules.IsEmpty()
			&& Batch.OptionalHostSnapshot.IsEmpty()
			&& !Batch.OptionalHostGraphLease.IsValid())
		{
			return;
		}

		Batch.SequenceId = NextSequenceId.IncrementExchange();
		++EnqueuedBatchCount;

		if (bSynchronous || !GThreadPool || IsEngineExitRequested())
		{
			// Preserve strict causal ordering: drain prior async work before committing synchronously.
			Flush();
			CommitBatchToDisk(MoveTemp(Batch));
			++CompletedCommitCount;
			return;
		}

		bool bShouldSpawnWorker = false;
		{
			FScopeLock Lock(&QueueMutex);
			const FString TargetKey = MakeTargetKey(Batch.StoreConfig);
			FCoalescedTargetBatch* Existing = PendingByTarget.Find(TargetKey);
			if (!Existing)
			{
				PendingTargetOrder.Add(TargetKey);
				Existing = &PendingByTarget.Add(TargetKey);
				Existing->StoreConfig = Batch.StoreConfig;
			}
			else
			{
				Existing->StoreConfig = Batch.StoreConfig;
			}

			// Causal coalescing per module:
			//   update -> update  => keep newer artifact
			//   delete -> update  => cancel delete, keep newer artifact
			//   update -> delete  => drop stale artifact, keep delete
			for (FModuleCacheArtifact& Art : Batch.UpdatedArtifacts)
			{
				const FString ModName = Art.Header.ModuleName;
				Existing->DeletedModules.Remove(ModName);
				Existing->UpdatedByModuleName.Add(ModName, MoveTemp(Art));
			}
			for (const FString& DelName : Batch.DeletedModules)
			{
				Existing->UpdatedByModuleName.Remove(DelName);
				Existing->DeletedModules.Add(DelName);
			}
			if (!Batch.OptionalHostSnapshot.IsEmpty())
			{
				Existing->OptionalHostSnapshot = MoveTemp(Batch.OptionalHostSnapshot);
				Existing->OptionalHostGraphLease.Reset();
			}
			else if (Batch.OptionalHostGraphLease.IsValid() && Existing->OptionalHostSnapshot.IsEmpty())
			{
				Existing->OptionalHostGraphLease = MoveTemp(Batch.OptionalHostGraphLease);
			}
			Existing->LatestSequenceId = Batch.SequenceId;

			if (!bWorkerRunning)
			{
				bWorkerRunning = true;
				IdleEvent->Reset();
				bShouldSpawnWorker = true;
			}
		}

		if (bShouldSpawnWorker)
		{
			TSharedRef<FAsyncModuleCacheWriter, ESPMode::ThreadSafe> Self = AsShared();
			Async(EAsyncExecution::ThreadPool, [Self]()
			{
				Self->WorkerLoop();
			});
		}
	}

	void FAsyncModuleCacheWriter::WorkerLoop()
	{
		for (;;)
		{
			FModuleCacheWriteBatch NextBatch;
			{
				FScopeLock Lock(&QueueMutex);
				if (PendingTargetOrder.IsEmpty())
				{
					bWorkerRunning = false;
					IdleEvent->Trigger();
					return;
				}
				const FString TargetKey = PendingTargetOrder[0];
				PendingTargetOrder.RemoveAt(0);
				FCoalescedTargetBatch Coalesced;
				if (PendingByTarget.RemoveAndCopyValue(TargetKey, Coalesced))
				{
					NextBatch.StoreConfig = MoveTemp(Coalesced.StoreConfig);
					NextBatch.UpdatedArtifacts.Reserve(Coalesced.UpdatedByModuleName.Num());
					for (TPair<FString, FModuleCacheArtifact>& Pair : Coalesced.UpdatedByModuleName)
					{
						NextBatch.UpdatedArtifacts.Add(MoveTemp(Pair.Value));
					}
					NextBatch.DeletedModules = Coalesced.DeletedModules.Array();
					NextBatch.OptionalHostSnapshot = MoveTemp(Coalesced.OptionalHostSnapshot);
					NextBatch.OptionalHostGraphLease = MoveTemp(Coalesced.OptionalHostGraphLease);
					NextBatch.SequenceId = Coalesced.LatestSequenceId;
				}
			}

			CommitBatchToDisk(MoveTemp(NextBatch));
			++CompletedCommitCount;
		}
	}

	void FAsyncModuleCacheWriter::Flush()
	{
		IdleEvent->Wait();
	}

	bool FAsyncModuleCacheWriter::HasPendingWrites() const
	{
		FScopeLock Lock(&QueueMutex);
		return bWorkerRunning || !PendingTargetOrder.IsEmpty();
	}
}
