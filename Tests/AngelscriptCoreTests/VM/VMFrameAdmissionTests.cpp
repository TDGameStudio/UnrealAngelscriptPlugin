#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_verifier.h"

namespace AngelscriptCoreTests_VM_VMFrameAdmissionTests
{
struct FFrameCase
	{
		FDetachedDefinitionFixture Definitions;
		asCScriptFunction* Run = nullptr;
		asCObjectType* Type = nullptr;
		asCByteCodeImageBuilder Builder;
		asUINT Parameters = 0;
		asUINT TypeSlot = 0;

		bool Start(asUINT Locals, asUINT Arguments = 0, bool bObjects = false, bool bWideReturn = false)
		{
			Parameters = Arguments;
			TArray<asSDefinitionParameter> Params;
			for (asUINT Index = 0; Index < Arguments; ++Index)
			{
				asSDefinitionParameter Param;
				Param.Type = Definitions.Set->Primitive(ttInt);
				Params.Add(Param);
			}
			if (bObjects) Type = Definitions.DefineType(TEXT("Item"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
			Run = Definitions.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Definitions.Set->Primitive(bWideReturn ? ttInt64 : ttInt), Params);
			if (!Run || !Definitions.FinalizeAndFreeze()) return false;
			asUINT RunSlot = 0;
			if (Builder.AddFunctionRequirement(*Run, RunSlot) != asEByteCodeImageStatus::Succeeded) return false;
			if (Type && Builder.AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded) return false;
			return Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), Locals, Arguments) == asEByteCodeImageStatus::Succeeded;
		}

		bool Store(int32 Offset, bool bWide = false, int64 Value = 21)
		{
			asSByteCodeOperand Ops[2] = {ByteLocal(Offset), bWide ? ByteImm64(Value) : ByteImm32(static_cast<int32>(Value))};
			return Builder.Emit(bWide ? asBC_SetV8 : asBC_SetV4, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
		}

		bool ObjectOp(int32 Offset, bool bInitialize)
		{
			asSByteCodeOperand Local = ByteLocal(Offset);
			if (bInitialize && Builder.Emit(asBC_PSF, MakeArrayView(&Local, 1)) != asEByteCodeImageStatus::Succeeded) return false;
			asSByteCodeOperand Ops[2] = {bInitialize ? ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot) : Local,
				bInitialize ? ByteImm32(0) : ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
			if (Builder.Emit(bInitialize ? asBC_ALLOC : asBC_FREE, MakeArrayView(Ops, 2)) != asEByteCodeImageStatus::Succeeded) return false;
			asSByteCodeCleanupAction Action;
			Action.Kind = asEByteCodeCleanupKind::DestroyObject;
			Action.Path = bInitialize ? asEByteCodeCleanupPath::Exception : asEByteCodeCleanupPath::Normal;
			Action.FrameOffset = Offset;
			Action.TypeSlot = TypeSlot;
			Action.InstructionIndex = Builder.GetInstructionCount() - 1;
			return Builder.AddCleanupAction(Action) == asEByteCodeImageStatus::Succeeded;
		}

		TUniquePtr<asCByteCodeImage> Finish()
		{
			asSByteCodeOperand Ret = ByteImm16(static_cast<int16>(Parameters));
			if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded
				|| Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
			TUniquePtr<asCByteCodeImage> Image;
			if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
			return Image;
		}
	};


	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.NoArgumentZeroLocalRejectsDirectAndDecoded", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(4));
		CHECK(Case.Store(0));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		const auto Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::InvalidFrame));
		CHECK((Fault.InstructionIndex) == (0));
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::InvalidOperand));
		CHECK((Decoded.Get()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.ArgumentPastItsLastDwordRejects", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(4, 1));
		CHECK(Case.Store(-1));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.WideLocalCannotCrossIntoArguments", "[VM][VMFrameAdmission]")
	{
		for (asUINT Arguments : {0u, 2u})
		{
			FFrameCase Case;
			CHECK(Case.Start(4, Arguments));
			CHECK(Case.Store(1, true));
			auto Image = Case.Finish();
			REQUIRE((Image.Get()) != nullptr);
			CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.WideArgumentCannotCrossItsEnd", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(4, 2));
		CHECK(Case.Store(-1, true));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.FirstAndLastCompleteLocalsPassDirectAndDecoded", "[VM][VMFrameAdmission]")
	{
		for (bool bWide : {false, true})
			for (int32 Offset : {bWide ? 2 : 1, 4})
			{
				FFrameCase Case;
				CHECK(Case.Start(4));
				CHECK(Case.Store(Offset, bWide));
				auto Image = Case.Finish();
				REQUIRE((Image.Get()) != nullptr);
				CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
				TArray<uint8> Bytes;
				CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
				TUniquePtr<asCByteCodeImage> Decoded;
				CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
			}
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.FirstAndLastCompleteArgumentsPass", "[VM][VMFrameAdmission]")
	{
		for (bool bWide : {false, true})
			for (int32 Offset : {0, bWide ? -2 : -3})
			{
				FFrameCase Case;
				CHECK(Case.Start(4, 4));
				CHECK(Case.Store(Offset, bWide));
				auto Image = Case.Finish();
				REQUIRE((Image.Get()) != nullptr);
				CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
			}
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.SignedPositiveEdgeUsesPhysicalStorageDirection", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(32767));
		CHECK(Case.Store(32767, true));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
		Image->Functions[0].Instructions[0].Operands[0].Immediate = 32768;
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidOperand));
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.ManagedStorageCannotOwnArgumentZero", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(8, 2, true));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 8;
		Frame.ParameterDwords = 2;
		Frame.InitializedObjectSlots.Add(0);
		CHECK((Case.Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Case.ObjectOp(0, true));
		CHECK(Case.ObjectOp(0, false));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.ManagedPointerSpansCannotOverlap", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(8, 0, true));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 8;
		Frame.InitializedObjectSlots = {2, 3};
		CHECK((Case.Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Case.ObjectOp(2, true));
		CHECK(Case.ObjectOp(3, true));
		CHECK(Case.ObjectOp(3, false));
		CHECK(Case.ObjectOp(2, false));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.ResultSpanMustStayWithinLocalStorage", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(4, 0, false, true));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.ResultDwords = 2;
		Frame.ResultOffset = 1;
		CHECK((Case.Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
		Image->Functions[0].Frame.ResultOffset = 4;
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.PointerLoadRequiresBothDwordsInsideTheFrame", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(4));
		asSByteCodeOperand Local = ByteLocal(1);
		CHECK((Case.Builder.Emit(asBC_PshVPtr, MakeArrayView(&Local, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Case.Builder.Emit(asBC_PopPtr, {})) == (asEByteCodeImageStatus::Succeeded));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.ConversionOperandsUseTheirOwnStorageWidths", "[VM][VMFrameAdmission]")
	{
		for (asEBCInstr Opcode : {asBC_iTOi64, asBC_i64TOi})
		{
			FFrameCase Case;
			CHECK(Case.Start(2));
			asSByteCodeOperand Ops[2] = {ByteLocal(Opcode == asBC_iTOi64 ? 2 : 1), ByteLocal(Opcode == asBC_iTOi64 ? 1 : 2)};
			CHECK((Case.Builder.Emit(Opcode, MakeArrayView(Ops, 2))) == (asEByteCodeImageStatus::Succeeded));
			auto Image = Case.Finish();
			REQUIRE((Image.Get()) != nullptr);
			CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMFrameAdmission.SafeLocalBoundaryExecutionReturnsFortyTwo", "[VM][VMFrameAdmission]")
	{
		FFrameCase Case;
		CHECK(Case.Start(4));
		CHECK(Case.Store(2, true, 21));
		CHECK(Case.Store(4, false, 21));
		asSByteCodeOperand Add[3] = {ByteLocal(3), ByteLocal(2), ByteLocal(4)};
		CHECK((Case.Builder.Emit(asBC_ADDi, MakeArrayView(Add, 3))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Result = ByteLocal(3);
		CHECK((Case.Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Result, 1))) == (asEByteCodeImageStatus::Succeeded));
		auto Image = Case.Finish();
		REQUIRE((Image.Get()) != nullptr);
		FNativeEngineOwner Engine;
		CHECK((Engine.Ptr->RegisterExternalDefinitions(Case.Definitions.TakeSet())) == (asERegistrationResult::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Case.Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}
}
