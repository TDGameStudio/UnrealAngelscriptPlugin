#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_verifier.h"
#include "as_generic.h"

namespace AngelscriptCoreTests_VM_VMManualAdmissionTests
{
enum class EMutation { Kind, Immediate, WrongRole, MissingSlot, DeadOpcode, DeadFrame, DeadJump,
  DuplicateBody, DuplicateRequirement, ConflictingRequirement, HugeFrame, ZeroBodyKey, LateReturn };
 inline static int32 Calls=0;
 inline static int32 Cells[3]={91,17,92};
 static void Observe(asIScriptGeneric* G) { ++Calls; Cells[1]=static_cast<int32>(G->GetArgDWord(0)); G->SetReturnDWord(G->GetArgDWord(0)+1); }
 struct FManualCase
 {
  FDetachedDefinitionFixture F;
  asCScriptFunction *Run=nullptr,*Peer=nullptr,*Recovery=nullptr,*Probe=nullptr;
  asCObjectType* Type=nullptr;
  bool Define()
  {
   asSDefinitionParameter P; P.Type=F.Set->Primitive(ttInt);
   Probe=F.DefineFunction(TEXT("Probe"),TEXT(""),asFUNC_SYSTEM,F.Set->Primitive(ttInt),MakeArrayView(&P,1));
   Run=F.DefineFunction(TEXT("Run"),TEXT(""),asFUNC_SCRIPT,F.Set->Primitive(ttInt),{});
   Peer=F.DefineFunction(TEXT("Peer"),TEXT(""),asFUNC_SCRIPT,F.Set->Primitive(ttInt),{});
   Recovery=F.DefineFunction(TEXT("Recovery"),TEXT(""),asFUNC_SCRIPT,F.Set->Primitive(ttInt),{});
   Type=F.DefineType(TEXT("Item"),TEXT(""),asOBJ_REF | asOBJ_SCRIPT_OBJECT);
   return Probe && Run && Peer && Recovery && Type && F.FinalizeAndFreeze();
  }
  static bool Constant(asCByteCodeImageBuilder& B,asCScriptFunction* Fn,int32 Value)
  {
   auto Set=ByteLocal(1),Ret=ByteImm16(0); asSByteCodeOperand Ops[2]={Set,ByteImm32(Value)};
   return B.BeginFunction(Fn->GetStableKey(),Fn->GetStableKey(),4,0)==asEByteCodeImageStatus::Succeeded &&
    B.Emit(asBC_SetV4,MakeArrayView(Ops,2))==asEByteCodeImageStatus::Succeeded &&
    B.Emit(asBC_CpyVtoR4,MakeArrayView(&Set,1))==asEByteCodeImageStatus::Succeeded &&
    B.Emit(asBC_RET,MakeArrayView(&Ret,1))==asEByteCodeImageStatus::Succeeded && B.EndFunction()==asEByteCodeImageStatus::Succeeded;
  }
  TUniquePtr<asCByteCodeImage> Make(bool bRecovery=false)
  {
   asCByteCodeImageBuilder B; asUINT Slot=0;
   if (bRecovery) { if (!Constant(B,Recovery,97)) return nullptr; }
   else
   {
    if (B.AddTypeRequirement(*Type,Slot)!=asEByteCodeImageStatus::Succeeded ||
     B.AddFunctionRequirement(*Peer,Slot)!=asEByteCodeImageStatus::Succeeded ||
     B.AddFunctionRequirement(*Run,Slot)!=asEByteCodeImageStatus::Succeeded ||
     B.AddFunctionRequirement(*Probe,Slot)!=asEByteCodeImageStatus::Succeeded ||
     B.BeginFunction(Run->GetStableKey(),Run->GetStableKey(),4,0)!=asEByteCodeImageStatus::Succeeded) return nullptr;
    auto Push=ByteImm32(41),Call=ByteSlot(asEByteCodeOperandKind::FunctionSlot,Slot),Ret=ByteImm16(0);
    if (B.Emit(asBC_PshC4,MakeArrayView(&Push,1))!=asEByteCodeImageStatus::Succeeded ||
     B.Emit(asBC_CALLSYS,MakeArrayView(&Call,1))!=asEByteCodeImageStatus::Succeeded ||
     B.Emit(asBC_RET,MakeArrayView(&Ret,1))!=asEByteCodeImageStatus::Succeeded ||
     B.EndFunction()!=asEByteCodeImageStatus::Succeeded || !Constant(B,Peer,17)) return nullptr;
   }
   TUniquePtr<asCByteCodeImage> I;
   if (B.Finish(I)!=asEByteCodeImageStatus::Succeeded) return nullptr;
   if (!bRecovery && I->Functions[0].FunctionKey!=Run->GetStableKey()) Swap(I->Functions[0],I->Functions[1]);
   return I;
  }
 };
 void Reject(EMutation Mutation,asEByteCodeVerifyStatus Expected,asUINT Variant=0)
 {
  FManualCase T; CHECK(T.Define()); auto I=T.Make();
  REQUIRE((I.Get()) != nullptr); CHECK((asCByteCodeVerifier::Verify(*I)) == (asEByteCodeVerifyStatus::Succeeded));
  CHECK(T.Run->GetStableKey()==I->Functions[0].FunctionKey);
  auto& Peer=I->Functions[1];
  asEByteCodeImageStatus DecodeExpected=asEByteCodeImageStatus::InvalidOperand;
  switch(Mutation)
  {
  case EMutation::Kind: Peer.Instructions[0].Operands[0].Kind=asEByteCodeOperandKind::ImmediateS32; break;
  case EMutation::Immediate: Peer.Instructions[0].Operands[1].Immediate=int64(1)<<40; break;
  case EMutation::WrongRole:
   for (int32 N=0;N<I->Requirements.Num();++N) if (I->Requirements[N].Role==asEByteCodeRequirementRole::Type)
    { I->Functions[0].Instructions[1].Operands[0].Slot=N; break; }
   break;
  case EMutation::MissingSlot: I->Functions[0].Instructions[1].Operands[0].Slot=MAX_uint32; break;
  case EMutation::DeadOpcode:
   { asSByteCodeInstruction Tail; Tail.Opcode=asBC_STR; Peer.Instructions.Add(Tail); DecodeExpected=asEByteCodeImageStatus::UnknownOpcode; } break;
  case EMutation::DeadFrame:
   { auto Tail=Peer.Instructions[0]; Tail.Operands[0].Immediate=0; Peer.Instructions.Add(Tail); } break;
  case EMutation::DeadJump:
   { asSByteCodeInstruction Tail; Tail.Opcode=asBC_JMP; asSByteCodeOperand O; O.Kind=asEByteCodeOperandKind::Label; O.Immediate=999; O.Label=999; Tail.Operands.Add(O); Peer.Instructions.Add(Tail); } break;
  case EMutation::DuplicateBody:
   { auto Duplicate=I->Functions[0]; Duplicate.Instructions[0].Operands[0].Immediate=400;
    I->Functions.Add(Duplicate); if (Variant) Swap(I->Functions[0],I->Functions.Last()); } break;
  case EMutation::DuplicateRequirement:
  case EMutation::ConflictingRequirement:
   for (const auto& Req:I->Requirements) if (Req.Key==T.Probe->GetStableKey())
   { auto Duplicate=Req; if (Mutation==EMutation::ConflictingRequirement) { Duplicate.Parameters[0].StorageDwords=2; asEncodeByteCodeRequirementContract(Duplicate,Duplicate.ContractWitness); }
    I->Requirements.Add(Duplicate); break; }
   DecodeExpected=asEByteCodeImageStatus::Duplicate; break;
  case EMutation::HugeFrame: Peer.FrameSize=Variant; Peer.Frame.LocalDwords=Variant; break;
  case EMutation::ZeroBodyKey: Peer.FunctionKey={}; break;
  case EMutation::LateReturn: Peer.Instructions.Last().Operands[0].Immediate=1; break;
  }
  const auto Fault=asCByteCodeVerifier::VerifyWithFault(*I);
  CHECK((Fault.Status) == (Expected));
  CHECK_FALSE((I->bValidated));
  TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> D;
  CHECK((asCByteCodeImageCodec::Encode(*I,Bytes)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((asCByteCodeImageCodec::Decode(Bytes,D)) == (DecodeExpected));
  CHECK((D.Get()) == nullptr);
  FNativeEngineOwner E;
  CHECK((E.Ptr->RegisterExternalDefinitions(T.F.TakeSet())) == (asERegistrationResult::Succeeded));
  CHECK((E.Ptr->BindNativeFunction(T.Probe->GetStableKey(),asFUNCTION(Observe),asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  auto Recovery=T.Make(true); asCExecutableSnapshot* Kept=nullptr;
  CHECK((asLinkByteCodeImage(*E.Ptr, *Recovery,Kept)) == (asEByteCodeLinkStatus::Succeeded));
  auto* KeptExecutable=E.Ptr->FindPublishedExecutable(T.Recovery->GetStableKey()); Kept->Release();
  Cells[0]=91; Cells[1]=17; Cells[2]=92; Calls=0;
  // A caller-controlled validation bit cannot authorize publication.
  I->bValidated=true;
  asCExecutableSnapshot* Rejected=nullptr;
  auto Status=asLinkByteCodeImage(*E.Ptr, *I,Rejected); if (Rejected) Rejected->Release();
  CHECK((Status) == (asEByteCodeLinkStatus::Unverified));
  CHECK((Rejected) == nullptr);
  CHECK_FALSE((I->bValidated));
  CHECK((E.Ptr->FindPublishedExecutable(T.Run->GetStableKey())) == nullptr);
  CHECK((E.Ptr->FindPublishedExecutable(T.Peer->GetStableKey())) == nullptr);
  CHECK(KeptExecutable==E.Ptr->FindPublishedExecutable(T.Recovery->GetStableKey()));
  auto* C=E.Ptr->CreateContext();
  CHECK((C->Prepare(T.Recovery)) == (0));
  CHECK((C->Execute()) == (asEXECUTION_FINISHED));
  CHECK((static_cast<int32>(C->GetReturnDWord())) == (97));
  C->Release();
  CHECK((Calls) == (0)); CHECK((Cells[0]) == (91)); CHECK((Cells[1]) == (17)); CHECK((Cells[2]) == (92));
 }

 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.WrongOperandKindRejectsEveryAdmission", "[VM][VMManualAdmission]") { Reject(EMutation::Kind,asEByteCodeVerifyStatus::InvalidOperand); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.ImmediateNarrowingRejectsEveryAdmission", "[VM][VMManualAdmission]") { Reject(EMutation::Immediate,asEByteCodeVerifyStatus::InvalidOperand); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.WrongRoleFunctionSlotRejectsEveryAdmission", "[VM][VMManualAdmission]") { Reject(EMutation::WrongRole,asEByteCodeVerifyStatus::InvalidOperand); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.MissingFunctionSlotRejectsEveryAdmission", "[VM][VMManualAdmission]") { Reject(EMutation::MissingSlot,asEByteCodeVerifyStatus::MissingRequirement); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.UnreachableUnknownOpcodeStillRejects", "[VM][VMManualAdmission]") { Reject(EMutation::DeadOpcode,asEByteCodeVerifyStatus::UnknownOpcode); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.UnreachableInvalidLocalStillRejects", "[VM][VMManualAdmission]") { Reject(EMutation::DeadFrame,asEByteCodeVerifyStatus::InvalidFrame); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.UnreachableInvalidBranchStillRejects", "[VM][VMManualAdmission]") { Reject(EMutation::DeadJump,asEByteCodeVerifyStatus::InvalidJump); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.DuplicateBodyCannotSelectAnOrderDependentWinner", "[VM][VMManualAdmission]") { Reject(EMutation::DuplicateBody,asEByteCodeVerifyStatus::InvalidFrame,0); Reject(EMutation::DuplicateBody,asEByteCodeVerifyStatus::InvalidFrame,1); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.IdenticalDuplicateRequirementStillRejectsDirectAdmission", "[VM][VMManualAdmission]") { Reject(EMutation::DuplicateRequirement,asEByteCodeVerifyStatus::CorruptClosure); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.ConflictingDuplicateRequirementRejectsEveryAdmission", "[VM][VMManualAdmission]") { Reject(EMutation::ConflictingRequirement,asEByteCodeVerifyStatus::CorruptClosure); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.OversizedFrameCannotWrapRuntimeReservation", "[VM][VMManualAdmission]") { for (asUINT Size:{0x7fffffffu,0x80000000u,0xffffffffu}) Reject(EMutation::HugeFrame,asEByteCodeVerifyStatus::InvalidFrame,Size); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.ZeroFunctionIdentityCannotEnterDirectAdmission", "[VM][VMManualAdmission]") { Reject(EMutation::ZeroBodyKey,asEByteCodeVerifyStatus::InvalidOperand); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.LateInvalidBodyAndForgedValidationPublishNothing", "[VM][VMManualAdmission]") { Reject(EMutation::LateReturn,asEByteCodeVerifyStatus::InvalidFrame); }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.LegalCounterpartsExecuteThroughDirectAndDecodedAdmission", "[VM][VMManualAdmission]")
 {
  for (bool bDecode:{false,true})
  {
   FManualCase T; CHECK(T.Define()); auto I=T.Make(); REQUIRE((I.Get()) != nullptr);
   if (bDecode)
   {
    TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> D;
    CHECK((asCByteCodeImageCodec::Encode(*I,Bytes)) == (asEByteCodeImageStatus::Succeeded));
    CHECK((asCByteCodeImageCodec::Decode(Bytes,D)) == (asEByteCodeImageStatus::Succeeded)); I=MoveTemp(D);
   }
   FNativeEngineOwner E;
   CHECK((E.Ptr->RegisterExternalDefinitions(T.F.TakeSet())) == (asERegistrationResult::Succeeded));
   CHECK((E.Ptr->BindNativeFunction(T.Probe->GetStableKey(),asFUNCTION(Observe),asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
   asCExecutableSnapshot* S=nullptr;
   CHECK((asLinkByteCodeImage(*E.Ptr, *I,S)) == (asEByteCodeLinkStatus::Succeeded)); S->Release();
   auto* C=E.Ptr->CreateContext(); Calls=0; Cells[0]=91; Cells[1]=17; Cells[2]=92;
   CHECK((C->Prepare(T.Run)) == (0)); CHECK((C->Execute()) == (asEXECUTION_FINISHED));
   CHECK((static_cast<int32>(C->GetReturnDWord())) == (42));
   CHECK((Calls) == (1)); CHECK((Cells[0]) == (91)); CHECK((Cells[1]) == (41)); CHECK((Cells[2]) == (92));
   CHECK((C->Prepare(T.Peer)) == (0)); CHECK((C->Execute()) == (asEXECUTION_FINISHED));
   CHECK((static_cast<int32>(C->GetReturnDWord())) == (17)); C->Release();
  }
 }
 TEST_CASE("AngelscriptCore.VM.VMManualAdmission.TemporaryStackPeakIsReservedInAdditionToLocals", "[VM][VMManualAdmission]")
 {
  FManualCase T; CHECK(T.Define());
  asCByteCodeImageBuilder B;
  CHECK((B.BeginFunction(T.Run->GetStableKey(),T.Run->GetStableKey(),4,0)) == (asEByteCodeImageStatus::Succeeded));
  auto Push=ByteImm64(21);
  for (int32 N=0;N<32;++N) CHECK((B.Emit(asBC_PshC8,MakeArrayView(&Push,1))) == (asEByteCodeImageStatus::Succeeded));
  for (int32 N=0;N<32;++N) CHECK((B.Emit(asBC_PopPtr,{})) == (asEByteCodeImageStatus::Succeeded));
  asSByteCodeOperand Set[2]={ByteLocal(1),ByteImm32(42)}; auto Ret=ByteImm16(0);
  CHECK((B.Emit(asBC_SetV4,MakeArrayView(Set,2))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((B.Emit(asBC_CpyVtoR4,MakeArrayView(Set,1))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((B.Emit(asBC_RET,MakeArrayView(&Ret,1))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((B.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
  TUniquePtr<asCByteCodeImage> I;
  CHECK((B.Finish(I)) == (asEByteCodeImageStatus::Succeeded));
  FNativeEngineOwner E;
  CHECK((E.Ptr->SetEngineProperty(asEP_INIT_STACK_SIZE,64)) == (0));
  CHECK((E.Ptr->RegisterExternalDefinitions(T.F.TakeSet())) == (asERegistrationResult::Succeeded));
  asCExecutableSnapshot* S=nullptr;
  CHECK((asLinkByteCodeImage(*E.Ptr, *I,S)) == (asEByteCodeLinkStatus::Succeeded)); S->Release();
  auto* Executable=E.Ptr->FindPublishedExecutable(T.Run->GetStableKey());
  REQUIRE((Executable) != nullptr);
  // Four local DWORDs plus thirty-two literal QWORD pushes require at least 68 DWORDs.
  CHECK(Executable->scriptData->stackNeeded>=68);
  auto* C=E.Ptr->CreateContext();
  for (int32 Repeat=0;Repeat<3;++Repeat)
  {
   CHECK((C->Prepare(T.Run)) == (0)); CHECK((C->Execute()) == (asEXECUTION_FINISHED));
   CHECK((static_cast<int32>(C->GetReturnDWord())) == (42));
  }
  C->Release();
 }
}
