#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_scriptfunction.h"

#include <atomic>
#include <thread>
#include <vector>

namespace AngelscriptCoreTests_VM_VMJITLifecycleContractTests
{
	class FRecordingJITCompiler final : public asIJITCompiler
	{
	public:
		void OnFunctionReady(asIScriptFunction* Function) override
		{
			ReadyCount.fetch_add(1, std::memory_order_relaxed);
			LastReadyFunction = Function;
		}

		void OnJITEntry(asIScriptFunction* Function) override
		{
			EntryCount.fetch_add(1, std::memory_order_relaxed);
			LastEntryFunction = Function;
		}

		void ReleaseFunctionBinding(
			asIScriptFunction* Function,
			const asSJITFunctionBinding& Binding) override
		{
			ReleaseCount.fetch_add(1, std::memory_order_relaxed);
			LastReleasedFunction = Function;
			LastReleasedUserData = Binding.UserData;
		}

		std::atomic<int32> ReadyCount{0};
		std::atomic<int32> EntryCount{0};
		std::atomic<int32> ReleaseCount{0};
		asIScriptFunction* LastReadyFunction = nullptr;
		asIScriptFunction* LastEntryFunction = nullptr;
		asIScriptFunction* LastReleasedFunction = nullptr;
		void* LastReleasedUserData = nullptr;
	};

	void DummyJITVMEntry(FScriptExecution&, asDWORD*, asQWORD* OutValue)
	{
		if (OutValue != nullptr)
		{
			*OutValue = 777;
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMJITLifecycle.SetJITCompilerClearsDefinitionsOwnedBindings", "[VM][VMJITLifecycle]")
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE(Function != nullptr);

		FNativeEngineOwner Engine;
		FRecordingJITCompiler Compiler;
		REQUIRE(Engine.Ptr->SetJITCompiler(&Compiler) == asSUCCESS);
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		int32 SentinelA = 1;
		asSJITFunctionBinding Binding;
		Binding.VMEntry = &DummyJITVMEntry;
		Binding.UserData = &SentinelA;
		REQUIRE(Function->SetJITBinding(Binding) == asSUCCESS);
		REQUIRE(Function->GetJITBinding().VMEntry == &DummyJITVMEntry);

		REQUIRE(Engine.Ptr->SetJITCompiler(nullptr) == asSUCCESS);
		CHECK(Function->GetJITBinding().VMEntry == nullptr);
		CHECK(Function->GetJITBinding().UserData == nullptr);
		CHECK(Compiler.ReleaseCount.load() == 1);
		CHECK(Compiler.LastReleasedUserData == &SentinelA);
	}

	TEST_CASE("AngelscriptCore.VM.VMJITLifecycle.DefinitionsOwnedTeardownReleasesActiveJITBinding", "[VM][VMJITLifecycle]")
	{
		FRecordingJITCompiler Compiler;
		int32 SentinelB = 2;

		{
			FSourceExecutionInput Input(TEXT("int Run() { return 11; }"));
			asCBuilder Builder(Input.Sources, Input.Options);
			REQUIRE(Builder.RunThrough());
			asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
			REQUIRE(Function != nullptr);

			FNativeEngineOwner Engine;
			REQUIRE(Engine.Ptr->SetJITCompiler(&Compiler) == asSUCCESS);
			REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

			asSJITFunctionBinding Binding;
			Binding.VMEntry = &DummyJITVMEntry;
			Binding.UserData = &SentinelB;
			REQUIRE(Function->SetJITBinding(Binding) == asSUCCESS);
		}

		CHECK(Compiler.ReleaseCount.load() == 1);
		CHECK(Compiler.LastReleasedUserData == &SentinelB);
	}

	TEST_CASE("AngelscriptCore.VM.VMJITLifecycle.ActiveReaderDefersRetirementUntilRelease", "[VM][VMJITLifecycle]")
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 5; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE(Function != nullptr);

		FNativeEngineOwner Engine;
		FRecordingJITCompiler Compiler;
		REQUIRE(Engine.Ptr->SetJITCompiler(&Compiler) == asSUCCESS);
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		int32 Sentinel1 = 101;
		int32 Sentinel2 = 202;
		asSJITFunctionBinding Binding1;
		Binding1.VMEntry = &DummyJITVMEntry;
		Binding1.UserData = &Sentinel1;
		REQUIRE(Function->SetJITBinding(Binding1) == asSUCCESS);

		const asSJITFunctionBinding Acquired = Function->AcquireJITBindingForExecution();
		CHECK(Acquired.VMEntry == &DummyJITVMEntry);
		CHECK(Acquired.UserData == &Sentinel1);

		asSJITFunctionBinding Binding2;
		Binding2.VMEntry = &DummyJITVMEntry;
		Binding2.UserData = &Sentinel2;
		REQUIRE(Function->SetJITBinding(Binding2) == asSUCCESS);
		CHECK(Compiler.ReleaseCount.load() == 0);

		Function->ReleaseJITBindingAfterExecution();
		CHECK(Compiler.ReleaseCount.load() == 1);
		CHECK(Compiler.LastReleasedUserData == &Sentinel1);

		REQUIRE(Engine.Ptr->SetJITCompiler(nullptr) == asSUCCESS);
		CHECK(Compiler.ReleaseCount.load() == 2);
		CHECK(Compiler.LastReleasedUserData == &Sentinel2);
	}

	TEST_CASE("AngelscriptCore.VM.VMJITLifecycle.EmitJitEntryTriggersOnFunctionReadyAndOnJITEntry", "[VM][VMJITLifecycle]")
	{
		FSourceExecutionInput Input(TEXT("int Add(int a, int b) { return a + b; }"));
		Input.Options.bIncludeJITInstructions = true;
		Input.Options.bOptimizeByteCode = true;
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Add");
		REQUIRE(Function != nullptr);

		FNativeEngineOwner Engine;
		FRecordingJITCompiler Compiler;
		REQUIRE(Engine.Ptr->SetJITCompiler(&Compiler) == asSUCCESS);
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		CHECK(Compiler.ReadyCount.load() == 1);
		CHECK(Compiler.LastReadyFunction == Function);

		asUINT ByteCodeLen = 0;
		const asDWORD* ByteCode = Function->GetByteCode(&ByteCodeLen);
		REQUIRE(ByteCode != nullptr);
		REQUIRE(ByteCodeLen > 0);
		CHECK(static_cast<asEBCInstr>(*reinterpret_cast<const asBYTE*>(ByteCode)) == asBC_JitEntry);

		// Execute in VM twice: each call should hit asBC_JitEntry -> OnJITEntry
		asIScriptContext* Ctx = Engine.Ptr->CreateContext();
		REQUIRE(Ctx != nullptr);
		for (int32 Iter = 0; Iter < 2; ++Iter)
		{
			REQUIRE(Ctx->Prepare(Function) == asSUCCESS);
			REQUIRE(Ctx->SetArgDWord(0, 10 + Iter) == asSUCCESS);
			REQUIRE(Ctx->SetArgDWord(1, 32) == asSUCCESS);
			REQUIRE(Ctx->Execute() == asEXECUTION_FINISHED);
			CHECK(static_cast<int32>(Ctx->GetReturnDWord()) == 42 + Iter);
		}
		Ctx->Release();

		CHECK(Compiler.EntryCount.load() == 2);
		CHECK(Compiler.LastEntryFunction == Function);
		CHECK(Function->HasJITBinding() == false);

		// Switching JIT compiler re-notifies OnFunctionReady for definitions-owned functions
		FRecordingJITCompiler Compiler2;
		REQUIRE(Engine.Ptr->SetJITCompiler(&Compiler2) == asSUCCESS);
		CHECK(Compiler2.ReadyCount.load() == 1);
		CHECK(Compiler2.LastReadyFunction == Function);
	}

	TEST_CASE("AngelscriptCore.VM.VMJITLifecycle.ConcurrentReadersAndWriterStressDrainsEveryBinding", "[VM][VMJITLifecycle]")
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 7; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE(Function != nullptr);

		FNativeEngineOwner Engine;
		FRecordingJITCompiler Compiler;
		REQUIRE(Engine.Ptr->SetJITCompiler(&Compiler) == asSUCCESS);
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		constexpr int32 TotalGenerations = 400;
		constexpr int32 ReaderThreads = 4;
		std::vector<int32> Sentinels(TotalGenerations);
		for (int32 i = 0; i < TotalGenerations; ++i)
		{
			Sentinels[i] = i + 1;
		}

		std::atomic<bool> bStopReaders{false};
		std::atomic<int32> ReadersReady{0};
		std::atomic<int64> TotalAcquired{0};
		std::vector<std::thread> Readers;
		Readers.reserve(ReaderThreads);
		for (int32 t = 0; t < ReaderThreads; ++t)
		{
			Readers.emplace_back([&]()
			{
				ReadersReady.fetch_add(1, std::memory_order_release);
				while (!bStopReaders.load(std::memory_order_acquire))
				{
					if (Function->HasJITBinding())
					{
						const asSJITFunctionBinding Lease = Function->AcquireJITBindingForExecution();
						if (Lease.UserData != nullptr)
						{
							// Dereference the sentinel while holding the execution lease
							const int32 Val = *static_cast<const int32*>(Lease.UserData);
							if (Val > 0)
							{
								TotalAcquired.fetch_add(1, std::memory_order_relaxed);
							}
						}
						Function->ReleaseJITBindingAfterExecution();
					}
				}
			});
		}

		while (ReadersReady.load(std::memory_order_acquire) < ReaderThreads)
		{
			std::this_thread::yield();
		}

		for (int32 Gen = 0; Gen < TotalGenerations; ++Gen)
		{
			asSJITFunctionBinding Binding;
			Binding.VMEntry = &DummyJITVMEntry;
			Binding.UserData = &Sentinels[Gen];
			REQUIRE(Function->SetJITBinding(Binding) == asSUCCESS);
			if ((Gen & 7) == 0)
			{
				std::this_thread::yield();
			}
		}
		REQUIRE(Engine.Ptr->SetJITCompiler(nullptr) == asSUCCESS);

		bStopReaders.store(true, std::memory_order_release);
		for (std::thread& Reader : Readers)
		{
			Reader.join();
		}

		CHECK(Function->HasJITBinding() == false);
		CHECK(Compiler.ReleaseCount.load() == TotalGenerations);
		CHECK(TotalAcquired.load() > 0);
	}
}
