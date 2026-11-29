#include "TestHarness.h"
#include "as_bytecode_image_builder.h"
#include "as_bytecode_verifier.h"
#include "frontend/Basic/as_stable_key.h"

namespace AngelscriptCoreTests_VM_VMFlowPathTests
{
static asSStableKey PathKey(uint8 Marker)
	{
		uint8 Bytes[32] = {};
		Bytes[0] = 0xF0;
		Bytes[1] = Marker;
		asSStableKey Result;
		asSStableKey::TryCreate(MakeArrayView(Bytes, 32), Result);
		return Result;
	}

	static asSByteCodeOperand Imm16(int16 Value)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::ImmediateS16;
		Operand.Immediate = Value;
		return Operand;
	}

	static asSByteCodeOperand Imm32(int32 Value)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::ImmediateS32;
		Operand.Immediate = Value;
		return Operand;
	}

	static asSByteCodeOperand FunctionSlot(asUINT Slot)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::FunctionSlot;
		Operand.Slot = Slot;
		return Operand;
	}

	static asSByteCodeRequirement MakeTwoIntAddRequirement(const asSStableKey& Key)
	{
		asSByteCodeRequirement Requirement;
		Requirement.Role = asEByteCodeRequirementRole::Function;
		Requirement.Key = Key;
		Requirement.Name = TEXT("Add");
		asSByteCodeParameterContract A;
		A.TypeUse = PathKey(0xA1);
		A.StorageDwords = 1;
		A.StorageKind = asEByteCodeStorageKind::Value;
		asSByteCodeParameterContract B;
		B.TypeUse = PathKey(0xA2);
		B.StorageDwords = 1;
		B.StorageKind = asEByteCodeStorageKind::Value;
		Requirement.Parameters.Add(A);
		Requirement.Parameters.Add(B);
		Requirement.ReturnTypeUse = PathKey(0xA3);
		Requirement.ReturnDwords = 1;
		Requirement.ReturnStorageKind = asEByteCodeStorageKind::Value;
		return Requirement;
	}

	static TUniquePtr<asCByteCodeImage> FinishImage(asCByteCodeImageBuilder& Builder)
	{
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return Image;
	}


	TEST_CASE("AngelscriptCore.VM.VMFlowPath.PshC4WithoutReturnRejectsFallthrough", "[VM][VMFlowPath]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = PathKey(1);
		CHECK((Builder.BeginFunction(Function, Function, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = Imm32(42);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::InvalidJump));
		CHECK((Fault.InstructionIndex) == (0));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowPath.CallSysWithoutArgumentPushesRejects", "[VM][VMFlowPath]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey AddKey = PathKey(2);
		const asSStableKey RunKey = PathKey(3);
		asUINT AddSlot = 0;
		CHECK((Builder.AddRequirement(MakeTwoIntAddRequirement(AddKey), AddSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(RunKey, RunKey, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = FunctionSlot(AddSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::StackUnderflow));
		CHECK((Fault.InstructionIndex) == (0));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowPath.CallSysWithTwoPushesThenReturnSucceeds", "[VM][VMFlowPath]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey AddKey = PathKey(4);
		const asSStableKey RunKey = PathKey(5);
		asUINT AddSlot = 0;
		CHECK((Builder.AddRequirement(MakeTwoIntAddRequirement(AddKey), AddSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(RunKey, RunKey, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Right = Imm32(22);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Right, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Left = Imm32(20);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Left, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = FunctionSlot(AddSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowPath.DisjointNormalAndExceptionCleanupSucceeds", "[VM][VMFlowPath]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = PathKey(6);
		asSByteCodeRequirement TypeReq;
		TypeReq.Role = asEByteCodeRequirementRole::Type;
		TypeReq.Key = PathKey(0x40);
		asUINT TypeSlot = 0;
		CHECK((Builder.AddRequirement(TypeReq, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function, Function, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ObjectLocal;
		ObjectLocal.Kind = asEByteCodeOperandKind::Local;
		ObjectLocal.Immediate = 2;
		asSByteCodeOperand ObjectType;
		ObjectType.Kind = asEByteCodeOperandKind::TypeSlot;
		ObjectType.Slot = TypeSlot;
		asSByteCodeOperand Zero;
		Zero.Kind = asEByteCodeOperandKind::ImmediateS32;
		Zero.Immediate = 0;
		asSByteCodeOperand AllocOps[2] = {ObjectType, Zero};
		asSByteCodeOperand FreeOps[2] = {ObjectLocal, ObjectType};
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&ObjectLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Normal;
		Normal.Kind = asEByteCodeCleanupKind::DestroyObject;
		Normal.Path = asEByteCodeCleanupPath::Normal;
		Normal.FrameOffset = 2;
		Normal.TypeSlot = TypeSlot;
		Normal.InstructionIndex = 2;
		asSByteCodeCleanupAction Exception = Normal;
		Exception.Path = asEByteCodeCleanupPath::Exception;
		Exception.InstructionIndex = 1;
		CHECK((Builder.AddCleanupAction(Normal)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddCleanupAction(Exception)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowPath.CleanupPastBodyAndMissingTypeReject", "[VM][VMFlowPath]")
	{
		asCByteCodeImageBuilder PastBuilder;
		const asSStableKey PastKey = PathKey(7);
		CHECK((PastBuilder.BeginFunction(PastKey, PastKey, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((PastBuilder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Past;
		Past.Kind = asEByteCodeCleanupKind::DestroyObject;
		Past.Path = asEByteCodeCleanupPath::Both;
		Past.FrameOffset = 2;
		Past.InstructionIndex = 99;
		CHECK((PastBuilder.AddCleanupAction(Past)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((PastBuilder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> PastImage = FinishImage(PastBuilder);
		REQUIRE((PastImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*PastImage)) == (asEByteCodeVerifyStatus::InvalidFrame));

		asCByteCodeImageBuilder TypeBuilder;
		const asSStableKey TypeKey = PathKey(8);
		CHECK((TypeBuilder.BeginFunction(TypeKey, TypeKey, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((TypeBuilder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction MissingType;
		MissingType.Kind = asEByteCodeCleanupKind::DestroyObject;
		MissingType.Path = asEByteCodeCleanupPath::Both;
		MissingType.FrameOffset = 2;
		MissingType.TypeSlot = 0;
		CHECK((TypeBuilder.AddCleanupAction(MissingType)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((TypeBuilder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> TypeImage = FinishImage(TypeBuilder);
		REQUIRE((TypeImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*TypeImage)) == (asEByteCodeVerifyStatus::MissingRequirement));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowPath.BothPathDuplicateDestroyStillRejects", "[VM][VMFlowPath]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = PathKey(9);
		asSByteCodeRequirement TypeReq;
		TypeReq.Role = asEByteCodeRequirementRole::Type;
		TypeReq.Key = PathKey(0x41);
		asUINT TypeSlot = 0;
		CHECK((Builder.AddRequirement(TypeReq, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function, Function, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction First;
		First.Kind = asEByteCodeCleanupKind::DestroyObject;
		First.Path = asEByteCodeCleanupPath::Both;
		First.FrameOffset = 2;
		First.TypeSlot = TypeSlot;
		asSByteCodeCleanupAction Second = First;
		CHECK((Builder.AddCleanupAction(First)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddCleanupAction(Second)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}
}
