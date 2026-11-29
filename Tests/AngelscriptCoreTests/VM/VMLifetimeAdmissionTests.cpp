#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_verifier.h"

namespace AngelscriptCoreTests_VM_VMLifetimeAdmissionTests
{
struct FImageCase
	{
		FDetachedDefinitionFixture Definitions;
		asCByteCodeImageBuilder Builder;
		asCObjectType* Type = nullptr;
		asCScriptFunction* Constructor = nullptr;
		asCScriptFunction* Run = nullptr;
		asUINT TypeSlot = 0;
		asUINT ConstructorSlot = 0;

		bool Start(bool bConstructor = false)
		{
			Type = Definitions.DefineType(TEXT("Item"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
			if (!Type) return false;
			if (bConstructor)
				Constructor = Definitions.DefineFunction(TEXT("Item"), TEXT(""), asFUNC_SCRIPT,
					Definitions.Set->Primitive(ttVoid), {}, Type, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
			Run = Definitions.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Definitions.Set->Primitive(ttVoid), {});
			if (!Run || (bConstructor && !Constructor) || !Definitions.FinalizeAndFreeze()) return false;
			asUINT RunSlot = 0;
			if (Builder.AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded
				|| Builder.AddFunctionRequirement(*Run, RunSlot) != asEByteCodeImageStatus::Succeeded) return false;
			if (Constructor && Builder.AddFunctionRequirement(*Constructor, ConstructorSlot) != asEByteCodeImageStatus::Succeeded) return false;
			if (Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, 0) != asEByteCodeImageStatus::Succeeded) return false;
			asSByteCodeFrameDescriptor Frame;
			Frame.LocalDwords = 8;
			Frame.InitializedObjectSlots.Add(2);
			return Builder.SetFrameDescriptor(Frame) == asEByteCodeImageStatus::Succeeded;
		}

		bool Record(asEByteCodeCleanupPath Path)
		{
			asSByteCodeCleanupAction Action;
			Action.Kind = asEByteCodeCleanupKind::DestroyObject;
			Action.Path = Path;
			Action.FrameOffset = 2;
			Action.TypeSlot = TypeSlot;
			Action.InstructionIndex = Builder.GetInstructionCount() - 1;
			return Builder.AddCleanupAction(Action) == asEByteCodeImageStatus::Succeeded;
		}

		bool Allocate(bool bInitialized = true)
		{
			asSByteCodeOperand Local = ByteLocal(2);
			asSByteCodeOperand Alloc[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
			return Builder.Emit(asBC_PSF, MakeArrayView(&Local, 1)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_ALLOC, MakeArrayView(Alloc, 2)) == asEByteCodeImageStatus::Succeeded
				&& (!bInitialized || Record(asEByteCodeCleanupPath::Exception));
		}

		bool Construct()
		{
			asSByteCodeOperand Receiver = ByteLocal(2);
			asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, ConstructorSlot);
			return Builder.Emit(asBC_PshVPtr, MakeArrayView(&Receiver, 1)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_CALL, MakeArrayView(&Call, 1)) == asEByteCodeImageStatus::Succeeded
				&& Record(asEByteCodeCleanupPath::Exception);
		}

		bool Destroy()
		{
			asSByteCodeOperand Free[2] = {ByteLocal(2), ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
			return Builder.Emit(asBC_FREE, MakeArrayView(Free, 2)) == asEByteCodeImageStatus::Succeeded
				&& Record(asEByteCodeCleanupPath::Normal);
		}

		bool Jump(asEBCInstr Opcode, asUINT Label)
		{
			asSByteCodeOperand Target;
			Target.Kind = asEByteCodeOperandKind::Label;
			Target.Label = Label;
			return Builder.Emit(Opcode, MakeArrayView(&Target, 1)) == asEByteCodeImageStatus::Succeeded;
		}

		TUniquePtr<asCByteCodeImage> Finish()
		{
			asSByteCodeOperand Ret = ByteImm16(0);
			if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded
				|| Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
			TUniquePtr<asCByteCodeImage> Image;
			if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
			return Image;
		}
	};


	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.LinearConstructionAndDestructionPassDirectAndDecoded", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		CHECK(Case.Allocate());
		CHECK(Case.Destroy());
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((asCByteCodeVerifier::Verify(*Decoded)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.BranchBypassingAllocationBeforeDestroyRejects", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		const asUINT Free = Case.Builder.NewLabel();
		CHECK(Case.Jump(asBC_JZ, Free));
		CHECK(Case.Allocate());
		CHECK((Case.Builder.BindLabel(Free)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Case.Destroy());
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::InvalidOperand));
		CHECK((Decoded.Get()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.BranchBypassingOnlyNormalCleanupRejects", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		CHECK(Case.Allocate());
		const asUINT Done = Case.Builder.NewLabel();
		CHECK(Case.Jump(asBC_JNZ, Done));
		CHECK(Case.Destroy());
		CHECK((Case.Builder.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.CleanupRecordsMustDescribeActualOperations", "[VM][VMLifetimeAdmission]")
	{
		for (asEByteCodeCleanupPath Path : {asEByteCodeCleanupPath::Normal, asEByteCodeCleanupPath::Exception})
		{
			FImageCase Case;
			CHECK(Case.Start());
			CHECK(Case.Allocate());
			CHECK(Case.Destroy());
			TUniquePtr<asCByteCodeImage> Image = Case.Finish();
			REQUIRE((Image.Get()) != nullptr);
			for (auto& Action : Image->Functions[0].Cleanup)
				if (Action.Path == Path) Action.InstructionIndex = 3; // RET is neither init nor free.
			CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.DestroyRevisitedWithoutReconstructionRejects", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		CHECK(Case.Allocate());
		const asUINT Free = Case.Builder.NewLabel();
		CHECK((Case.Builder.BindLabel(Free)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Case.Destroy());
		CHECK(Case.Jump(asBC_JNZ, Free));
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.ReconstructedInstancesMayEachBeDestroyed", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		CHECK(Case.Allocate());
		CHECK(Case.Destroy());
		CHECK(Case.Allocate());
		CHECK(Case.Destroy());
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.ExclusiveBranchesEachConstructAndDestroyPass", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		const asUINT Else = Case.Builder.NewLabel(), Join = Case.Builder.NewLabel();
		CHECK(Case.Jump(asBC_JZ, Else));
		CHECK(Case.Allocate());
		CHECK(Case.Destroy());
		CHECK(Case.Jump(asBC_JMP, Join));
		CHECK((Case.Builder.BindLabel(Else)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Case.Allocate());
		CHECK(Case.Destroy());
		CHECK((Case.Builder.BindLabel(Join)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.ConstructionAndDestructionBalanceLoop", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		const asUINT Start = Case.Builder.NewLabel();
		CHECK((Case.Builder.BindLabel(Start)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Case.Allocate());
		CHECK(Case.Destroy());
		CHECK(Case.Jump(asBC_JNZ, Start));
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.SkippedConstructorBeforeDestroyRejects", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start(true));
		CHECK(Case.Allocate(false));
		const asUINT Free = Case.Builder.NewLabel();
		CHECK(Case.Jump(asBC_JZ, Free));
		CHECK(Case.Construct());
		CHECK((Case.Builder.BindLabel(Free)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Case.Destroy());
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.CompletedConstructorBeforeDestroyPasses", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start(true));
		CHECK(Case.Allocate(false));
		CHECK(Case.Construct());
		CHECK(Case.Destroy());
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.MissingInitializationGuardRejects", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		CHECK(Case.Allocate(false));
		CHECK(Case.Destroy());
		TUniquePtr<asCByteCodeImage> Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMLifetimeAdmission.ExceptionExitUsesLiveGuardWithoutNormalDestroy", "[VM][VMLifetimeAdmission]")
	{
		FImageCase Case;
		CHECK(Case.Start());
		CHECK(Case.Allocate());
		asSByteCodeOperand Kind = ByteImm16(0);
		CHECK((Case.Builder.Emit(asBC_ThrowException, MakeArrayView(&Kind, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = Case.Finish(); // Unreachable RET does not require normal destruction.
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
	}
}
