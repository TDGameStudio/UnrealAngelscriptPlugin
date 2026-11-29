#include "TestHarness.h"
#include "TypeOwnershipTestSupport.h"
#include "as_type_id_registry.h"
#include "Misc/ScopeExit.h"

#include <atomic>
#include <thread>


namespace TypeOwnershipAllocationPrivate
{
	using namespace TypeOwnershipTest;

	bool RangesOverlap(int FirstA, asUINT CountA, int FirstB, asUINT CountB)
	{
		if (CountA == 0 || CountB == 0) return false;
		const int EndA = FirstA + static_cast<int>(CountA);
		const int EndB = FirstB + static_cast<int>(CountB);
		return FirstA < EndB && FirstB < EndA;
	}

	bool QwordRangesOverlap(asQWORD FirstA, asUINT CountA, asQWORD FirstB, asUINT CountB)
	{
		if (CountA == 0 || CountB == 0) return false;
		const asQWORD EndA = FirstA + CountA;
		const asQWORD EndB = FirstB + CountB;
		return FirstA < EndB && FirstB < EndA;
	}

	struct FWorkerBundles
	{
		TArray<asSTypeIdReservation> Ok;
		std::atomic<int32> Failures{0};
	};
}

TEST_CASE("AngelscriptCore.TypeOwnership.Allocation.Parallel", "[TypeOwnership][Allocation]")
{
	using namespace TypeOwnershipAllocationPrivate;
	asCTypeIdAllocator Allocator;
	constexpr int32 WorkerCount = 8;
	constexpr int32 BundlesPerWorker = 128;
	FTestBarrier Barrier(WorkerCount);
	TArray<FWorkerBundles> Workers;
	Workers.SetNum(WorkerCount);
	TArray<TUniquePtr<std::thread>> Threads;
	ON_SCOPE_EXIT
	{
		for (TUniquePtr<std::thread>& Thread : Threads)
		{
			if (Thread && Thread->joinable()) Thread->join();
		}
	};
	for (int32 Index = 0; Index < WorkerCount; ++Index)
	{
		Threads.Add(MakeUnique<std::thread>([&, Index]()
		{
			Barrier.ArriveAndWait();
			for (int32 Bundle = 0; Bundle < BundlesPerWorker; ++Bundle)
			{
				asSTypeIdReservationRequest Request;
				Request.TypeSequenceCount = 2;
				Request.FunctionIdCount = 3;
				Request.GenerationCount = 1;
				asSTypeIdReservation Reservation;
				if (Allocator.Reserve(Request, Reservation) != asTYPE_ID_RESERVE_SUCCEEDED)
				{
					Workers[Index].Failures.fetch_add(1);
					return;
				}
				Workers[Index].Ok.Add(Reservation);
			}
		}));
	}
	for (TUniquePtr<std::thread>& Thread : Threads)
	{
		Thread->join();
	}
	Threads.Reset();
	TSet<int> Types;
	TSet<int> Functions;
	TSet<asQWORD> Generations;
	TArray<asSTypeIdReservation> All;
	for (int32 Index = 0; Index < WorkerCount; ++Index)
	{
		CHECK(Workers[Index].Failures.load() == 0);
		CHECK(Workers[Index].Ok.Num() == BundlesPerWorker);
		All.Append(Workers[Index].Ok);
	}
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		const asSTypeIdReservation& Item = All[Index];
		CHECK(static_cast<int32>(Item.TypeSequenceCount) == 2);
		CHECK(static_cast<int32>(Item.FunctionIdCount) == 3);
		CHECK(static_cast<int32>(Item.GenerationCount) == 1);
		for (asUINT Offset = 0; Offset < Item.TypeSequenceCount; ++Offset)
		{
			const int Value = Item.FirstTypeSequence + static_cast<int>(Offset);
			CHECK_FALSE(Types.Contains(Value));
			Types.Add(Value);
		}
		for (asUINT Offset = 0; Offset < Item.FunctionIdCount; ++Offset)
		{
			const int Value = Item.FirstFunctionId + static_cast<int>(Offset);
			CHECK_FALSE(Functions.Contains(Value));
			Functions.Add(Value);
		}
		for (asUINT Offset = 0; Offset < Item.GenerationCount; ++Offset)
		{
			const asQWORD Value = Item.FirstGeneration + Offset;
			CHECK_FALSE(Generations.Contains(Value));
			Generations.Add(Value);
		}
		for (int32 Other = Index + 1; Other < All.Num(); ++Other)
		{
			CHECK_FALSE(RangesOverlap(
				Item.FirstTypeSequence, Item.TypeSequenceCount,
				All[Other].FirstTypeSequence, All[Other].TypeSequenceCount));
			CHECK_FALSE(RangesOverlap(
				Item.FirstFunctionId, Item.FunctionIdCount,
				All[Other].FirstFunctionId, All[Other].FunctionIdCount));
			CHECK_FALSE(QwordRangesOverlap(
				Item.FirstGeneration, Item.GenerationCount,
				All[Other].FirstGeneration, All[Other].GenerationCount));
		}
	}
	CHECK(Types.Num() == 2048);
	CHECK(Functions.Num() == 3072);
	CHECK(Generations.Num() == 1024);
}

TEST_CASE("AngelscriptCore.TypeOwnership.Allocation.LastBundle", "[TypeOwnership][Allocation]")
{
	using namespace TypeOwnershipAllocationPrivate;
	struct FLimitCase
	{
		int MaxType = 0;
		int MaxFunction = 0;
		asQWORD MaxGeneration = 0;
	};
	const FLimitCase Cases[] = {
		{asTYPEID_LAST_PRIMITIVE + 2, MAX_int32 - 1, 1000},
		{asTYPEID_MASK_SEQNBR, 3, 1000},
		{asTYPEID_MASK_SEQNBR, MAX_int32 - 1, 1},
	};
	for (const FLimitCase& Case : Cases)
	{
		asCTypeIdAllocator Allocator(Case.MaxType, Case.MaxFunction, Case.MaxGeneration);
		std::atomic<int32> Successes{0};
		std::atomic<int32> Failures{0};
		FTestBarrier Barrier(2);
		TArray<TUniquePtr<std::thread>> Threads;
		ON_SCOPE_EXIT
		{
			for (TUniquePtr<std::thread>& Thread : Threads)
			{
				if (Thread && Thread->joinable()) Thread->join();
			}
		};
		for (int32 Index = 0; Index < 2; ++Index)
		{
			Threads.Add(MakeUnique<std::thread>([&]()
			{
				Barrier.ArriveAndWait();
				asSTypeIdReservationRequest Request;
				Request.TypeSequenceCount = 2;
				Request.FunctionIdCount = 3;
				Request.GenerationCount = 1;
				asSTypeIdReservation Reservation;
				if (Allocator.Reserve(Request, Reservation) == asTYPE_ID_RESERVE_SUCCEEDED)
				{
					Successes.fetch_add(1);
				}
				else
				{
					Failures.fetch_add(1);
				}
			}));
		}
		for (TUniquePtr<std::thread>& Thread : Threads)
		{
			Thread->join();
		}
		Threads.Reset();
		CHECK(Successes.load() == 1);
		CHECK(Failures.load() == 1);
		asSTypeIdReservationRequest Later;
		Later.TypeSequenceCount = 2;
		Later.FunctionIdCount = 3;
		Later.GenerationCount = 1;
		asSTypeIdReservation Unused;
		CHECK(Allocator.Reserve(Later, Unused) == asTYPE_ID_RESERVE_EXHAUSTED);
		CHECK(Allocator.PeekNextTypeSequence() <= asTYPEID_MASK_SEQNBR + 1);
		CHECK(Allocator.PeekNextFunctionId() <= MAX_int32);
		CHECK(Allocator.PeekNextGeneration() >= 1);
	}
}

TEST_CASE("AngelscriptCore.TypeOwnership.Allocation.Encoding", "[TypeOwnership][Allocation]")
{
	for (int Primitive = asTYPEID_VOID; Primitive <= asTYPEID_LAST_PRIMITIVE; ++Primitive)
	{
		CHECK(asCTypeIdAllocator::IsFixedPrimitiveTypeId(Primitive));
	}
	const int Sequence = asTYPEID_LAST_PRIMITIVE + 9;
	const int Script = asCTypeIdAllocator::EncodeObjectTypeId(Sequence, asOBJ_SCRIPT_OBJECT);
	const int App = asCTypeIdAllocator::EncodeObjectTypeId(Sequence, asOBJ_APP_CLASS);
	CHECK(asCTypeIdAllocator::TypeSequenceFromTypeId(Script) == Sequence);
	CHECK(asCTypeIdAllocator::TypeSequenceFromTypeId(App) == Sequence);
	CHECK(Script != App);
	CHECK((Script & asTYPEID_SCRIPTOBJECT) != 0);
	CHECK((App & asTYPEID_APPOBJECT) != 0);
	const int Handle = asCTypeIdAllocator::ApplyTypeIdUseBits(Sequence, asTYPEID_OBJHANDLE);
	CHECK(asCTypeIdAllocator::TypeSequenceFromTypeId(Handle) == Sequence);
	CHECK((Handle & asTYPEID_OBJHANDLE) != 0);
	CHECK_FALSE(asCTypeIdAllocator::IsFixedPrimitiveTypeId(Script));

	asCTypeIdAllocator Allocator;
	const int TypeBefore = Allocator.PeekNextTypeSequence();
	const int FunctionBefore = Allocator.PeekNextFunctionId();
	const asQWORD GenerationBefore = Allocator.PeekNextGeneration();
	asSTypeIdReservation EmptyOut;
	asSTypeIdReservationRequest Empty;
	CHECK(Allocator.Reserve(Empty, EmptyOut) == asTYPE_ID_RESERVE_INVALID_ARGUMENT);
	CHECK(Allocator.PeekNextTypeSequence() == TypeBefore);
	CHECK(Allocator.PeekNextFunctionId() == FunctionBefore);
	CHECK(Allocator.PeekNextGeneration() == GenerationBefore);

	asSTypeIdReservationRequest UnusedType;
	UnusedType.FunctionIdCount = 1;
	asSTypeIdReservation FunctionOnly;
	CHECK(Allocator.Reserve(UnusedType, FunctionOnly) == asTYPE_ID_RESERVE_SUCCEEDED);
	CHECK(Allocator.PeekNextTypeSequence() == TypeBefore);
	CHECK(FunctionOnly.FirstFunctionId == FunctionBefore);
	CHECK(static_cast<int32>(FunctionOnly.FunctionIdCount) == 1);
	CHECK(static_cast<int32>(FunctionOnly.TypeSequenceCount) == 0);

	asSTypeIdReservationRequest Overlarge;
	Overlarge.TypeSequenceCount = asTYPEID_MASK_SEQNBR;
	asSTypeIdReservation OverlargeOut;
	const int TypeAfterFunction = Allocator.PeekNextTypeSequence();
	CHECK(Allocator.Reserve(Overlarge, OverlargeOut) == asTYPE_ID_RESERVE_EXHAUSTED);
	CHECK(Allocator.PeekNextTypeSequence() == TypeAfterFunction);

	asSTypeIdReservationRequest Overflow;
	Overflow.FunctionIdCount = static_cast<asUINT>(MAX_int32);
	asSTypeIdReservation OverflowOut;
	const int FunctionAfter = Allocator.PeekNextFunctionId();
	CHECK(Allocator.Reserve(Overflow, OverflowOut) == asTYPE_ID_RESERVE_EXHAUSTED);
	CHECK(Allocator.PeekNextFunctionId() == FunctionAfter);

	asSRuntimeTypeGeneration Generation = asReservedRuntimeTypeGeneration(7);
	CHECK(Generation.IsValid());
	asSRuntimeTypeId Typed = asReservedRuntimeTypeId(Script, 7);
	CHECK(Typed.IsValid());
	CHECK(Typed.Value == Script);
}

TEST_CASE("AngelscriptCore.TypeOwnership.Allocation.Service", "[TypeOwnership][Allocation]")
{
	asCTypeIdRegistry* First = &asCTypeIdRegistry::Get();
	asCTypeIdRegistry* Second = &asCTypeIdRegistry::Get();
	CHECK(First == Second);
	asSTypeIdReservationRequest TypeRequest;
	TypeRequest.TypeSequenceCount = 1;
	asSTypeIdReservation FirstType;
	CHECK(First->Reserve(TypeRequest, FirstType) == asTYPE_ID_RESERVE_SUCCEEDED);
	{
		FNativeEngineOwner Engine;
		Engine.Reset();
	}
	asSTypeIdReservation SecondType;
	CHECK(First->Reserve(TypeRequest, SecondType) == asTYPE_ID_RESERVE_SUCCEEDED);
	CHECK(SecondType.FirstTypeSequence > FirstType.FirstTypeSequence);
	const int TypeNext = First->Allocator().PeekNextTypeSequence();
	asSTypeIdReservationRequest FunctionRequest;
	FunctionRequest.FunctionIdCount = 2;
	asSTypeIdReservation Functions;
	CHECK(First->Reserve(FunctionRequest, Functions) == asTYPE_ID_RESERVE_SUCCEEDED);
	CHECK(First->Allocator().PeekNextTypeSequence() == TypeNext);
	CHECK(static_cast<int32>(Functions.FunctionIdCount) == 2);
	CHECK(Functions.FirstFunctionId > 0);
	CHECK(Functions.FirstFunctionId != SecondType.FirstTypeSequence);
}

