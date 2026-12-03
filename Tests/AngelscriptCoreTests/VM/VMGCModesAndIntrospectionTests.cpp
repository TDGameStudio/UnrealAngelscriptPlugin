#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_gc.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_scriptobject.h"

namespace VMGCModesAndIntrospectionTests_Private
{
	static int32 GModeDtorCount = 0;

	static void OnModeGcDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GModeDtorCount;
	}

	static asCObjectType* DefineCycleNode(FDetachedDefinitionFixture& Fixture, const TCHAR* Name, asCScriptFunction*& OutDtor)
	{
		asCObjectType* Type = Fixture.DefineType(Name, TEXT(""), asOBJ_REF | asOBJ_GC | asOBJ_SCRIPT_OBJECT);
		if (!Type)
		{
			return nullptr;
		}

		asCObjectProperty* Next = nullptr;
		if (Fixture.Set->AddProperty(*Type, "Next", asCDataType::CreateObjectHandle(Type, false), Next) != asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}

		OutDtor = Fixture.DefineFunction(TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		if (!OutDtor)
		{
			return nullptr;
		}
		if (Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *OutDtor) != asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		return Type;
	}

	static asCExecutableSnapshot* BuildAllocSelfCycleImage(
		asCScriptEngine& Engine,
		asCObjectType* Type,
		asCScriptFunction* RunFn,
		int32 NextOffset)
	{
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		if (Builder.AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded
			|| Builder.AddFunctionRequirement(*RunFn, RunSlot) != asEByteCodeImageStatus::Succeeded
			|| Builder.BeginFunction(RunFn->GetStableKey(), RunFn->GetStableKey(), 16, ByteArgumentDwords(*RunFn)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}

		asSByteCodeOperand Obj = ByteLocal(2);
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		asSByteCodeOperand Offset = ByteImm16(static_cast<int16>(NextOffset));
		asSByteCodeOperand RefType = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		asSByteCodeOperand Zero = ByteImm32(0);
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*RunFn));

		Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1));
		Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2));
		Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1));
		Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1));
		Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1));
		Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1));
		Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2));
		Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1));
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();

		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded || !Image)
		{
			return nullptr;
		}

		asCExecutableSnapshot* Snapshot = nullptr;
		if (asLinkByteCodeImage(Engine, *Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
		{
			return nullptr;
		}
		return Snapshot;
	}
}

namespace AngelscriptCoreTests_VM_VMGCModesAndIntrospectionTests
{
	using namespace VMGCModesAndIntrospectionTests_Private;

	TEST_CASE("AngelscriptCore.VM.VMGC.SplitDetectAndDestroyPhases", "[VM][VMGC]")
	{
		GModeDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineCycleNode(Fixture, TEXT("SplitPhaseNode"), Dtor);
		asCScriptFunction* RunFn = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE(Type != nullptr);
		REQUIRE(RunFn != nullptr);
		REQUIRE(Fixture.FinalizeAndFreeze());
		const int32 NextOffset = Type->localProperties.GetLength() ? Type->localProperties[0]->byteOffset : 0;

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		Engine.Ptr->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
		REQUIRE(Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(OnModeGcDestruct), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);

		asCExecutableSnapshot* Snapshot = BuildAllocSelfCycleImage(*Engine.Ptr, Type, RunFn, NextOffset);
		REQUIRE(Snapshot != nullptr);

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);
		REQUIRE(Context->Prepare(RunFn) == asSUCCESS);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		Context->Release();

		asUINT CurrentSize = 0;
		asUINT TotalDestroyed = 0;
		asUINT TotalDetected = 0;
		Engine.Ptr->GetGCStatistics(&CurrentSize, &TotalDestroyed, &TotalDetected, nullptr, nullptr);
		CHECK(CurrentSize >= 1);

		// Introspect the live cyclic object in GC before collection
		asUINT SeqNbr = 0;
		void* GcObj = nullptr;
		asITypeInfo* GcType = nullptr;
		CHECK(Engine.Ptr->GetObjectInGC(0, &SeqNbr, &GcObj, &GcType) == asSUCCESS);
		CHECK(GcObj != nullptr);
		CHECK(GcType == Type);
		CHECK(Engine.Ptr->GetObjectInGC(999, &SeqNbr, &GcObj, &GcType) == asINVALID_ARG);

		// Phase 1: Detect garbage only (breaks cycles)
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE | asGC_DETECT_GARBAGE);
		Engine.Ptr->GetGCStatistics(&CurrentSize, &TotalDestroyed, &TotalDetected, nullptr, nullptr);
		CHECK(TotalDetected >= 1);

		// Phase 2: Destroy garbage
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE | asGC_DESTROY_GARBAGE);
		Engine.Ptr->GetGCStatistics(&CurrentSize, &TotalDestroyed, &TotalDetected, nullptr, nullptr);
		CHECK(CurrentSize == 0);
		CHECK(TotalDestroyed >= 1);
		CHECK(GModeDtorCount == 1);

		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.DiscardUnconstructedObjectRemovesFromGC", "[VM][VMGC]")
	{
		GModeDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineCycleNode(Fixture, TEXT("UnconstructedNode"), Dtor);
		REQUIRE(Type != nullptr);
		REQUIRE(Fixture.FinalizeAndFreeze());

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		Engine.Ptr->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
		REQUIRE(Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(OnModeGcDestruct), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);

		// Allocate a raw script object and register it in GC as if constructor is about to run
		asCScriptObject* Obj = static_cast<asCScriptObject*>(Engine.Ptr->CreateUninitializedScriptObject(Type));
		REQUIRE(Obj != nullptr);
		Engine.Ptr->NotifyGarbageCollectorOfNewObject(Obj, Type);

		asUINT SizeBefore = 0;
		Engine.Ptr->GetGCStatistics(&SizeBefore, nullptr, nullptr, nullptr, nullptr);
		CHECK(SizeBefore >= 1);

		// Discard unconstructed object (simulates constructor throwing before completion)
		CHECK(Engine.Ptr->gc.DiscardUnconstructedObject(Obj) == asSUCCESS);
		asUINT SizeAfter = 0;
		Engine.Ptr->GetGCStatistics(&SizeAfter, nullptr, nullptr, nullptr, nullptr);
		CHECK(SizeAfter == 0);
		CHECK(GModeDtorCount == 0);

		// Discarding an unknown pointer returns asNO_FUNCTION, null returns asERROR
		int32 Dummy = 0;
		CHECK(Engine.Ptr->gc.DiscardUnconstructedObject(&Dummy) == asNO_FUNCTION);
		CHECK(Engine.Ptr->gc.DiscardUnconstructedObject(nullptr) == asERROR);
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.AutoGarbageCollectReclaimsUnderAllocationChurn", "[VM][VMGC]")
	{
		GModeDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineCycleNode(Fixture, TEXT("AutoGcNode"), Dtor);
		asCScriptFunction* RunFn = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE(Type != nullptr);
		REQUIRE(RunFn != nullptr);
		REQUIRE(Fixture.FinalizeAndFreeze());
		const int32 NextOffset = Type->localProperties.GetLength() ? Type->localProperties[0]->byteOffset : 0;

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		Engine.Ptr->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 1);
		REQUIRE(Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(OnModeGcDestruct), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);

		asCExecutableSnapshot* Snapshot = BuildAllocSelfCycleImage(*Engine.Ptr, Type, RunFn, NextOffset);
		REQUIRE(Snapshot != nullptr);

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);

		constexpr int32 Iterations = 400;
		for (int32 I = 0; I < Iterations; ++I)
		{
			REQUIRE(Context->Prepare(RunFn) == asSUCCESS);
			REQUIRE(Context->Execute() == asEXECUTION_FINISHED);
		}
		Context->Release();

		// Auto-GC runs incremental Detect/Destroy steps on each AddScriptObjectToGC,
		// so some cyclic garbage is already detected/destroyed before any manual sweep
		asUINT CurrentBeforeSweep = 0;
		asUINT DestroyedBeforeSweep = 0;
		asUINT DetectedBeforeSweep = 0;
		Engine.Ptr->GetGCStatistics(&CurrentBeforeSweep, &DestroyedBeforeSweep, &DetectedBeforeSweep, nullptr, nullptr);
		CHECK((DestroyedBeforeSweep > 0 || DetectedBeforeSweep > 0));

		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		asUINT CurrentAfterSweep = 0;
		Engine.Ptr->GetGCStatistics(&CurrentAfterSweep, nullptr, nullptr, nullptr, nullptr);
		CHECK(CurrentAfterSweep == 0);
		CHECK(GModeDtorCount == Iterations);

		Snapshot->Release();
	}
}
