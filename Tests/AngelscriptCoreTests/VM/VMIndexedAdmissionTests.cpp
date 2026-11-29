#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_verifier.h"

namespace AngelscriptCoreTests_VM_VMIndexedAdmissionTests
{
enum class ECase { Valid, Underflow, LifetimeBypass, JoinMismatch, WrongEntry, Truncated, Oversized, Negative };
 struct FTableCase
 {
  FDetachedDefinitionFixture F;
  asCScriptFunction* Run=nullptr;
  asCScriptFunction* Recovery=nullptr;
  bool Define()
  {
   asSDefinitionParameter P; P.Type=F.Set->Primitive(ttInt);
   Run=F.DefineFunction(TEXT("Run"),TEXT(""),asFUNC_SCRIPT,F.Set->Primitive(ttInt),MakeArrayView(&P,1));
   Recovery=F.DefineFunction(TEXT("Recovery"),TEXT(""),asFUNC_SCRIPT,F.Set->Primitive(ttInt),{});
   return Run && Recovery && F.FinalizeAndFreeze();
  }
  TUniquePtr<asCByteCodeImage> Make(ECase Which)
  {
   asCByteCodeImageBuilder B; asUINT Slot=0;
   if (B.AddFunctionRequirement(*Run,Slot)!=asEByteCodeImageStatus::Succeeded ||
    B.BeginFunction(Recovery->GetStableKey(),Recovery->GetStableKey(),4,0)!=asEByteCodeImageStatus::Succeeded) return nullptr;
   auto Emit=[&](asEBCInstr Op,std::initializer_list<asSByteCodeOperand> Args)
   { return B.Emit(Op,MakeArrayView(Args.begin(),static_cast<int32>(Args.size())))==asEByteCodeImageStatus::Succeeded; };
   if (!Emit(asBC_SetV4,{ByteLocal(1),ByteImm32(97)}) || !Emit(asBC_CpyVtoR4,{ByteLocal(1)}) ||
    !Emit(asBC_RET,{ByteImm16(0)}) || B.EndFunction()!=asEByteCodeImageStatus::Succeeded ||
    B.BeginFunction(Run->GetStableKey(),Run->GetStableKey(),8,1)!=asEByteCodeImageStatus::Succeeded) return nullptr;
   const asUINT A=B.NewLabel(), C=B.NewLabel(), Join=B.NewLabel();
   auto Label=[](asUINT Id) { asSByteCodeOperand O; O.Kind=asEByteCodeOperandKind::Label; O.Label=Id; O.Immediate=Id; return O; };
   const int32 Max=Which==ECase::Negative ? -1 : Which==ECase::Truncated ? 20 : Which==ECase::Oversized ? MAX_int32 : 1;
   if (!Emit(asBC_JMPP,{ByteLocal(0),ByteImm32(Max)}) || !Emit(asBC_JMP,{Label(A)})) return nullptr;
   if (Which==ECase::WrongEntry) { if (!Emit(asBC_SUSPEND,{})) return nullptr; }
   else if (!Emit(asBC_JMP,{Label(C)})) return nullptr;
   if (B.BindLabel(A)!=asEByteCodeImageStatus::Succeeded || !Emit(asBC_SetV4,{ByteLocal(1),ByteImm32(11)})) return nullptr;
   if (Which==ECase::JoinMismatch && !Emit(asBC_PshC4,{ByteImm32(1)})) return nullptr;
   if (!Emit(asBC_JMP,{Label(Join)}) || B.BindLabel(C)!=asEByteCodeImageStatus::Succeeded) return nullptr;
   if (Which==ECase::Underflow && !Emit(asBC_PopPtr,{})) return nullptr;
   if (!Emit(asBC_SetV4,{ByteLocal(1),ByteImm32(22)}) || !Emit(asBC_JMP,{Label(Join)}) ||
    B.BindLabel(Join)!=asEByteCodeImageStatus::Succeeded || !Emit(asBC_CpyVtoR4,{ByteLocal(1)}) ||
    !Emit(asBC_RET,{ByteImm16(1)}) || B.EndFunction()!=asEByteCodeImageStatus::Succeeded) return nullptr;
   TUniquePtr<asCByteCodeImage> Image;
   if (B.Finish(Image)!=asEByteCodeImageStatus::Succeeded) return nullptr;
   return Image;
  }
 };
 void Check(ECase Which, asEByteCodeVerifyStatus Expected)
 {
  FTableCase T; CHECK(T.Define()); auto I=T.Make(Which);
  REQUIRE((I.Get()) != nullptr);
  CHECK((asCByteCodeVerifier::Verify(*I)) == (Expected));
  TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> D;
  CHECK((asCByteCodeImageCodec::Encode(*I,Bytes)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((asCByteCodeImageCodec::Decode(Bytes,D)) == (Expected==asEByteCodeVerifyStatus::Succeeded?asEByteCodeImageStatus::Succeeded:asEByteCodeImageStatus::InvalidOperand));
 }
 void ExecuteIndex(int32 Index, bool bValid)
 {
  FTableCase T; CHECK(T.Define());
  if (!bValid)
  {
   // Old admission must fail this assertion before any invalid index executes.
   auto Malformed=T.Make(ECase::WrongEntry);
   REQUIRE((Malformed.Get()) != nullptr);
   CHECK((asCByteCodeVerifier::Verify(*Malformed)) == (asEByteCodeVerifyStatus::InvalidJump));
  }
  auto I=T.Make(ECase::Valid); REQUIRE((I.Get()) != nullptr);
  TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> D;
  CHECK((asCByteCodeImageCodec::Encode(*I,Bytes)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((asCByteCodeImageCodec::Decode(Bytes,D)) == (asEByteCodeImageStatus::Succeeded));
  FNativeEngineOwner E;
  CHECK((E.Ptr->RegisterExternalDefinitions(T.F.TakeSet())) == (asERegistrationResult::Succeeded));
  asCExecutableSnapshot* S=nullptr;
  CHECK((asLinkByteCodeImage(*E.Ptr, *D,S)) == (asEByteCodeLinkStatus::Succeeded));
  auto* C=E.Ptr->CreateContext();
  for (int Repeat=0;Repeat<3;++Repeat)
  {
   CHECK((C->Prepare(T.Run)) == (0));
   CHECK((C->SetArgDWord(0,static_cast<asDWORD>(Index))) == (0));
   CHECK((C->Execute()) == (bValid?asEXECUTION_FINISHED:asEXECUTION_EXCEPTION));
   if (bValid) { CHECK((static_cast<int32>(C->GetReturnDWord())) == (Index==0?11:22)); }
   else { CHECK((FString(UTF8_TO_TCHAR(C->GetExceptionString()))) == (FString(TEXT("Indexed jump index out of range")))); }
   CHECK((C->Prepare(T.Recovery)) == (0));
   CHECK((C->Execute()) == (asEXECUTION_FINISHED));
   CHECK((static_cast<int32>(C->GetReturnDWord())) == (97));
  }
  C->Release(); S->Release();
 }

 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.NonFirstEntryUnderflowRejectsDirectAndDecoded", "[VM][VMIndexedAdmission]") { Check(ECase::Underflow,asEByteCodeVerifyStatus::StackUnderflow); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.NonFirstEntryStackJoinRejectsDirectAndDecoded", "[VM][VMIndexedAdmission]") { Check(ECase::JoinMismatch,asEByteCodeVerifyStatus::InvalidJump); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.EveryEntryMustBeFixedWidthJump", "[VM][VMIndexedAdmission]") { Check(ECase::WrongEntry,asEByteCodeVerifyStatus::InvalidJump); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.TruncatedTableRejectsDirectAndDecoded", "[VM][VMIndexedAdmission]") { Check(ECase::Truncated,asEByteCodeVerifyStatus::InvalidJump); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.OversizedTableRejectsWithoutArithmeticOverflow", "[VM][VMIndexedAdmission]") { Check(ECase::Oversized,asEByteCodeVerifyStatus::InvalidJump); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.NegativeMaximumRejectsDirectAndDecoded", "[VM][VMIndexedAdmission]") { Check(ECase::Negative,asEByteCodeVerifyStatus::InvalidJump); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.CompleteTablePassesDirectAndDecoded", "[VM][VMIndexedAdmission]") { Check(ECase::Valid,asEByteCodeVerifyStatus::Succeeded); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.EveryEntryExecutesItsDistinctResult", "[VM][VMIndexedAdmission]") { ExecuteIndex(0,true); ExecuteIndex(1,true); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.NegativeRuntimeIndexThrowsAndRecovers", "[VM][VMIndexedAdmission]") { ExecuteIndex(-1,false); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.MaximumPlusOneThrowsAndRecovers", "[VM][VMIndexedAdmission]") { ExecuteIndex(2,false); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.LargeRuntimeIndexThrowsAndRecovers", "[VM][VMIndexedAdmission]") { ExecuteIndex(MAX_int32,false); }
 TEST_CASE("AngelscriptCore.VM.VMIndexedAdmission.NonFirstEntryCannotBypassObjectConstruction", "[VM][VMIndexedAdmission]")
 {
  FDetachedDefinitionFixture F;
  auto* Type=F.DefineType(TEXT("Item"),TEXT(""),asOBJ_REF | asOBJ_SCRIPT_OBJECT);
  auto* Run=F.DefineFunction(TEXT("Run"),TEXT(""),asFUNC_SCRIPT,F.Set->Primitive(ttVoid),{});
  CHECK(F.FinalizeAndFreeze());
  asCByteCodeImageBuilder B; asUINT TypeSlot=0,RunSlot=0;
  CHECK((B.AddTypeRequirement(*Type,TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((B.AddFunctionRequirement(*Run,RunSlot)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((B.BeginFunction(Run->GetStableKey(),Run->GetStableKey(),8,0)) == (asEByteCodeImageStatus::Succeeded));
  asSByteCodeFrameDescriptor Frame; Frame.LocalDwords=8; Frame.InitializedObjectSlots.Add(2);
  CHECK((B.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
  auto Emit=[&](asEBCInstr Op,std::initializer_list<asSByteCodeOperand> Args)
  { return B.Emit(Op,MakeArrayView(Args.begin(),static_cast<int32>(Args.size()))); };
  auto Label=[](asUINT Id) { asSByteCodeOperand O; O.Kind=asEByteCodeOperandKind::Label; O.Label=Id; O.Immediate=Id; return O; };
  auto Action=[&](bool bInit)
  {
   asSByteCodeCleanupAction A; A.Kind=asEByteCodeCleanupKind::DestroyObject;
   A.Path=bInit?asEByteCodeCleanupPath::Exception:asEByteCodeCleanupPath::Normal;
   A.FrameOffset=2; A.TypeSlot=TypeSlot; A.InstructionIndex=B.GetInstructionCount()-1;
   return B.AddCleanupAction(A);
  };
  const auto Construct=B.NewLabel(), Free=B.NewLabel();
  CHECK((Emit(asBC_JMPP,{ByteLocal(4),ByteImm32(1)})) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Emit(asBC_JMP,{Label(Construct)})) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Emit(asBC_JMP,{Label(Free)})) == (asEByteCodeImageStatus::Succeeded));
  CHECK((B.BindLabel(Construct)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Emit(asBC_PSF,{ByteLocal(2)})) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Emit(asBC_ALLOC,{ByteSlot(asEByteCodeOperandKind::TypeSlot,TypeSlot),ByteImm32(0)})) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Action(true)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((B.BindLabel(Free)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Emit(asBC_FREE,{ByteLocal(2),ByteSlot(asEByteCodeOperandKind::TypeSlot,TypeSlot)})) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Action(false)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Emit(asBC_RET,{ByteImm16(0)})) == (asEByteCodeImageStatus::Succeeded));
  CHECK((B.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
  TUniquePtr<asCByteCodeImage> I;
  CHECK((B.Finish(I)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((asCByteCodeVerifier::Verify(*I)) == (asEByteCodeVerifyStatus::InvalidFrame));
  TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> D;
  CHECK((asCByteCodeImageCodec::Encode(*I,Bytes)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((asCByteCodeImageCodec::Decode(Bytes,D)) == (asEByteCodeImageStatus::InvalidOperand));
  // The same declared storage and cleanup is valid when both entries construct first.
  I->Functions[0].Instructions[2].Operands[0].Immediate=3;
  CHECK((asCByteCodeVerifier::Verify(*I)) == (asEByteCodeVerifyStatus::Succeeded));
  CHECK((asCByteCodeImageCodec::Encode(*I,Bytes)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((asCByteCodeImageCodec::Decode(Bytes,D)) == (asEByteCodeImageStatus::Succeeded));
 }
}
