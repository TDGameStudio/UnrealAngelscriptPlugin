#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_vm_object.h"
#include "Misc/ScopeExit.h"

namespace AngelscriptCoreTests_VM_VMObjectLifetimeTests
{
namespace
{
	int32 GLifeCtor = 0;
	int32 GLifeDtor = 0;
	int32 GMemberDtor[2] = {0, 0};
	int32 GOuterDtor = 0;

	void ResetLifetimeTraces()
	{
		GLifeCtor = 0;
		GLifeDtor = 0;
		GMemberDtor[0] = 0;
		GMemberDtor[1] = 0;
		GOuterDtor = 0;
	}

	void GenericLifeConstruct(asIScriptGeneric* Generic)
	{
		int32* Payload = static_cast<int32*>(Generic->GetObject());
		*Payload = 17;
		++GLifeCtor;
	}

	void GenericLifeDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GLifeDtor;
	}

	void GenericMember0Destruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GMemberDtor[0];
	}

	void GenericMember1Destruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GMemberDtor[1];
	}

	void GenericOuterDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GOuterDtor;
	}

	asSDefinitionParameter MakeLifeIntParam(const char* Name)
	{
		asSDefinitionParameter Param;
		Param.Name = Name;
		return Param;
	}

	TUniquePtr<asCByteCodeImage> MakeAllocFreeImage(
		asCObjectType* Type,
		asCObjectProperty* Field,
		asCScriptFunction* Ctor,
		asCScriptFunction* Run)
	{
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT CtorSlot = 0;
		asUINT RunSlot = 0;
		if (Builder.AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Ctor && Builder.AddFunctionRequirement(*Ctor, CtorSlot) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.AddFunctionRequirement(*Run, RunSlot) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, 0) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand PtrLocal = ByteLocal(2);
		if (Builder.Emit(asBC_PSF, MakeArrayView(&PtrLocal, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		if (Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Ctor)
		{
			if (Builder.Emit(asBC_PshVPtr, MakeArrayView(&PtrLocal, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
			asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, CtorSlot);
			if (Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		}
		asSByteCodeOperand Temp = ByteLocal(4);
		asSByteCodeOperand LoadOps[2] = {PtrLocal, ByteImm16(static_cast<int16>(Field->byteOffset))};
		if (Builder.Emit(asBC_LoadRObjR, MakeArrayView(LoadOps, 2)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.Emit(asBC_RDR4, MakeArrayView(&Temp, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Temp, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		asSByteCodeOperand FreeOps[2] = {PtrLocal, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		if (Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		asSByteCodeOperand Ret = ByteImm16(0);
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return Image;
	}
}



	TEST_CASE("AngelscriptCore.VM.VMObjectLifetime.DestructorFiresThroughNativeBinding", "[VM][VMObjectLifetime]")
	{
		ResetLifetimeTraces();
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		asCObjectProperty* X = Fixture.DefineProperty(*Type, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Ctor = Fixture.DefineFunction(
			TEXT("Construct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		asCScriptFunction* Dtor = Fixture.DefineFunction(
			TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_CONSTRUCT, *Ctor)) == (asEDefinitionResult::Succeeded));
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Ctor->GetStableKey(), asFUNCTION(GenericLifeConstruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericLifeDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeAllocFreeImage(Type, X, Ctor, Run);
		REQUIRE((Image.Get()) != nullptr);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (17));
		CHECK((GLifeCtor) == (1));
		CHECK((GLifeDtor) == (1));
		Context->Release();
		Snapshot->Release();
	}

    TEST_CASE("AngelscriptCore.VM.VMObjectLifetime.ScalarBitsEqualToPayloadAddressDoNotCreateOwnedReferencesDuringExceptionCleanup", "[VM][VMObjectLifetime]")
    {
        ResetLifetimeTraces();
        FDetachedDefinitionFixture Fixture;
        auto* Type=Fixture.DefineType(TEXT("ScalarCleanupRoot"),TEXT(""),asOBJ_SCRIPT_OBJECT|asOBJ_REF);
        REQUIRE((Type) != nullptr);
        Fixture.DefineProperty(*Type,"Value",Fixture.Set->Primitive(ttInt));
        auto* Destructor=Fixture.DefineFunction(TEXT("Destruct"),TEXT(""),asFUNC_SYSTEM,Fixture.Set->Primitive(ttVoid),{},Type);
        REQUIRE((Destructor) != nullptr);
        CHECK((Fixture.Set->AddBehaviour(*Type,asBEHAVE_DESTRUCT,*Destructor)) == (asEDefinitionResult::Succeeded));
        asSDefinitionParameter Bits; Bits.Name="Bits"; Bits.Type=Fixture.Set->Primitive(ttUInt64);
        auto* Run=Fixture.DefineFunction(TEXT("CopyScalarThenFail"),TEXT(""),asFUNC_SCRIPT,Fixture.Set->Primitive(ttVoid),{Bits});
        REQUIRE((Run) != nullptr);
        CHECK(Fixture.FinalizeAndFreeze());
        FNativeEngineOwner Engine;
        CHECK((RegisterCompiledDefinitions(*Engine.Ptr,MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
        CHECK((Engine.Ptr->BindNativeFunction(Destructor->GetStableKey(),asFUNCTION(GenericLifeDestruct),asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
        void* Root=asVmAllocateObject(Type); REQUIRE((Root) != nullptr);
        asVmAddRef(Root);
        ON_SCOPE_EXIT { while(asVmHeaderFromPayload(Root)) asVmRelease(Root); };
        CHECK((asVmGetRefCount(Root)) == (2));
        asCByteCodeImageBuilder Builder; asUINT FunctionSlot=0;
        CHECK((Builder.AddFunctionRequirement(*Run,FunctionSlot)) == (asEByteCodeImageStatus::Succeeded));
        CHECK((Builder.BeginFunction(Run->GetStableKey(),Run->GetStableKey(),8,2)) == (asEByteCodeImageStatus::Succeeded));
        asSByteCodeOperand Copy[2]={ByteLocal(4),ByteLocal(0)};
        CHECK((Builder.Emit(asBC_CpyVtoV8,MakeArrayView(Copy))) == (asEByteCodeImageStatus::Succeeded));
        asSByteCodeOperand One[2]={ByteLocal(6),ByteImm32(1)},Zero[2]={ByteLocal(7),ByteImm32(0)};
        CHECK((Builder.Emit(asBC_SetV4,MakeArrayView(One))) == (asEByteCodeImageStatus::Succeeded));
        CHECK((Builder.Emit(asBC_SetV4,MakeArrayView(Zero))) == (asEByteCodeImageStatus::Succeeded));
        asSByteCodeOperand Divide[3]={ByteLocal(8),ByteLocal(6),ByteLocal(7)};
        CHECK((Builder.Emit(asBC_DIVi,MakeArrayView(Divide))) == (asEByteCodeImageStatus::Succeeded));
        auto Return=ByteImm16(2);
        CHECK((Builder.Emit(asBC_RET,MakeArrayView(&Return,1))) == (asEByteCodeImageStatus::Succeeded));
        CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
        TUniquePtr<asCByteCodeImage> Image;
        CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
        asCExecutableSnapshot* Snapshot=nullptr;
        CHECK((asLinkByteCodeImage(*Engine.Ptr,*Image,Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
        ON_SCOPE_EXIT { Snapshot->Release(); };
        auto* Context=Engine.Ptr->CreateContext(); REQUIRE((Context) != nullptr);
        CHECK((Context->Prepare(Run)) == (0));
        CHECK((Context->SetArgQWord(0,static_cast<asQWORD>(reinterpret_cast<asPWORD>(Root)))) == (0));
        CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
        CHECK((FString(UTF8_TO_TCHAR(Context->GetExceptionString()))) == (FString(TEXT("Divide by zero"))));
        Context->Release();
        // A scalar has exactly these bits, but owns no reference to the object.
        CHECK((asVmGetRefCount(Root)) == (2));
        CHECK((GLifeDtor) == (0));
    }

	TEST_CASE("AngelscriptCore.VM.VMObjectLifetime.HighAlignmentHeaderRecovers", "[VM][VMObjectLifetime]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Wide"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Type, "x", Fixture.Set->Primitive(ttInt));
		CHECK(Fixture.FinalizeAndFreeze());
		Type->alignment = 1024;
		void* Payload = asVmAllocateObject(Type);
		REQUIRE((Payload) != nullptr);
		CHECK((reinterpret_cast<asPWORD>(Payload) & 1023) == 0);
		asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
		REQUIRE((Header) != nullptr);
		CHECK(Header->Type == Type);
		*static_cast<int32*>(Payload) = 17;
		CHECK((*static_cast<int32*>(Payload)) == (17));
		asVmFreeObject(Payload);
		CHECK((asVmHeaderFromPayload(Payload)) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMObjectLifetime.NativeHandleIsNotProbedAsSdkHeader", "[VM][VMObjectLifetime]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Type, "x", Fixture.Set->Primitive(ttInt));
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		alignas(16) uint8 Native[64];
		FMemory::Memset(Native, 0xAB, sizeof(Native));
		*reinterpret_cast<asUINT*>(Native) = asSVmObjectHeader::MagicValue;
		void* FakePayload = Native + 16;
		*reinterpret_cast<void**>(static_cast<uint8*>(FakePayload) - sizeof(void*)) = Native;
		CHECK((asVmHeaderFromPayload(FakePayload)) == nullptr);
		asVmReleaseAllReferences(FakePayload, Engine.Ptr);
		CHECK((static_cast<int32>(Native[32])) == (0xAB));
	}

	TEST_CASE("AngelscriptCore.VM.VMObjectLifetime.PartialMemberFailureSkipsWholeObjectDestructor", "[VM][VMObjectLifetime]")
	{
		ResetLifetimeTraces();
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Box = Fixture.DefineType(TEXT("Box"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Box, "tag", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* BoxDtor = Fixture.DefineFunction(
			TEXT("BoxDestruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Box);
		CHECK((Fixture.Set->AddBehaviour(*Box, asBEHAVE_DESTRUCT, *BoxDtor)) == (asEDefinitionResult::Succeeded));
		asCObjectType* Outer = Fixture.DefineType(TEXT("Outer"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		asCDataType BoxValue = asCDataType::CreateType(Box, false);
		Fixture.DefineProperty(*Outer, "first", BoxValue);
		Fixture.DefineProperty(*Outer, "second", BoxValue);
		asCScriptFunction* OuterDtor = Fixture.DefineFunction(
			TEXT("OuterDestruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Outer);
		CHECK((Fixture.Set->AddBehaviour(*Outer, asBEHAVE_DESTRUCT, *OuterDtor)) == (asEDefinitionResult::Succeeded));
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(BoxDtor->GetStableKey(), asFUNCTION(GenericMember0Destruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(OuterDtor->GetStableKey(), asFUNCTION(GenericOuterDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		void* Payload = asVmAllocateObject(Outer);
		REQUIRE((Payload) != nullptr);
		asVmAbortPartialConstruction(Payload, 1);
		CHECK((GMemberDtor[0]) == (1));
		CHECK((GOuterDtor) == (0));
		CHECK((asVmHeaderFromPayload(Payload)) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMObjectLifetime.ObjectSurvivesCallerSnapshotRelease", "[VM][VMObjectLifetime]")
	{
		ResetLifetimeTraces();
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* Dtor = Fixture.DefineFunction(
			TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		asCDataType ReturnType = asCDataType::CreateType(Type, false);
		ReturnType.MakeReference(true);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, ReturnType, {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericLifeDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand PtrLocal = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&PtrLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&PtrLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Object = Context->GetReturnAddress();
		REQUIRE((Object) != nullptr);
		REQUIRE((asVmHeaderFromPayload(Object)) != nullptr);
		Snapshot->Release();
		Snapshot = nullptr;
		REQUIRE((asVmHeaderFromPayload(Object)) != nullptr);
		CHECK((GLifeDtor) == (0));
		asVmRelease(Object);
		CHECK((GLifeDtor) == (1));
		Context->Release();
	}
}
