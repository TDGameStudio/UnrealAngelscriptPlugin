#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_verifier.h"
#include "as_generic.h"

namespace AngelscriptCoreTests_VM_VMReturnAdmissionTests
{
struct FReturnCase
 {
  FDetachedDefinitionFixture Definitions;
  asCScriptFunction* Function = nullptr;
  bool Define(eTokenType Token = ttInt, asDWORD Mode = asTM_NONE, bool bMethod = false, eTokenType Return = ttInt, bool bStackReturn = false)
  {
   asCObjectType* Owner = bMethod ? Definitions.DefineType(TEXT("Item"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT) : nullptr;
   asSDefinitionParameter Param;
   Param.Type = Definitions.Set->Primitive(Token);
   Param.Flags = Mode;
   if (Mode != asTM_NONE) Param.Type.MakeReference(true);
   asCDataType ReturnType = Definitions.Set->Primitive(Return);
   if (bStackReturn)
   {
    auto* Value = Definitions.DefineType(TEXT("ValueResult"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
    if (!Value || !Definitions.DefineProperty(*Value, "x", Definitions.Set->Primitive(ttInt))) return false;
    ReturnType = asCDataType::CreateType(Value, false);
   }
   Function = Definitions.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, ReturnType, MakeArrayView(&Param, 1), Owner);
   return Function && Definitions.FinalizeAndFreeze();
  }
  TUniquePtr<asCByteCodeImage> Make(asUINT Parameters, int16 Pop, bool bRequirement = true, bool bShorthand = false)
  {
   asCByteCodeImageBuilder Builder;
   asUINT Slot = 0;
   if (bRequirement && Builder.AddFunctionRequirement(*Function, Slot) != asEByteCodeImageStatus::Succeeded) return nullptr;
   if (Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, Parameters) != asEByteCodeImageStatus::Succeeded) return nullptr;
   if (bShorthand)
   {
    auto Value = ByteImm32(42);
    if (Builder.Emit(asBC_PshC4, MakeArrayView(&Value, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
   }
   auto Ret = ByteImm16(Pop);
   if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded || Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
   TUniquePtr<asCByteCodeImage> Image;
   if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
   return Image;
  }
 };
 void RejectCount(int16 Pop)
 {
  FReturnCase Case;
  CHECK(Case.Define());
  auto Image = Case.Make(1, Pop);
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
 inline static TArray<int32> Observed;
 inline static TArray<asDWORD*> StackPositions;
 static void Observe(asIScriptGeneric* Generic)
 {
  Observed.Add(static_cast<int32>(Generic->GetArgDWord(0)));
  StackPositions.Add(static_cast<asCContext*>(asGetActiveContext())->m_regs.stackPointer);
 }

 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.ReturnCannotPopFewerArguments", "[VM][VMReturnAdmission]") { RejectCount(0); }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.ReturnCannotPopMoreArguments", "[VM][VMReturnAdmission]") { RejectCount(2); }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.ReturnCannotHaveNegativePop", "[VM][VMReturnAdmission]") { RejectCount(-1); }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.BodyParameterSizeMustMatchRealWideRequirement", "[VM][VMReturnAdmission]")
 {
  FReturnCase Case;
  CHECK(Case.Define(ttInt64));
  for (asUINT Count : {1u, 3u})
  {
   auto Image = Case.Make(Count, static_cast<int16>(Count));
   REQUIRE((Image.Get()) != nullptr);
   CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
  }
  auto Valid = Case.Make(2, 2);
  CHECK((asCByteCodeVerifier::Verify(*Valid)) == (asEByteCodeVerifyStatus::Succeeded));
 }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.BodyIncludesReferenceStorage", "[VM][VMReturnAdmission]")
 {
  FReturnCase Case;
  CHECK(Case.Define(ttInt, asTM_INREF));
  auto Invalid = Case.Make(1, 1);
  CHECK((asCByteCodeVerifier::Verify(*Invalid)) == (asEByteCodeVerifyStatus::InvalidFrame));
  auto Valid = Case.Make(AS_PTR_SIZE, AS_PTR_SIZE);
  CHECK((asCByteCodeVerifier::Verify(*Valid)) == (asEByteCodeVerifyStatus::Succeeded));
 }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.MethodBodyIncludesReceiverStorage", "[VM][VMReturnAdmission]")
 {
  FReturnCase Case;
  CHECK(Case.Define(ttInt, asTM_NONE, true));
  auto Invalid = Case.Make(1, 1);
  CHECK((asCByteCodeVerifier::Verify(*Invalid)) == (asEByteCodeVerifyStatus::InvalidFrame));
  auto Valid = Case.Make(1 + AS_PTR_SIZE, 1 + AS_PTR_SIZE);
  CHECK((asCByteCodeVerifier::Verify(*Valid)) == (asEByteCodeVerifyStatus::Succeeded));
 }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.BodyIncludesHiddenReturnDestination", "[VM][VMReturnAdmission]")
 {
  FReturnCase Case;
  CHECK(Case.Define(ttInt, asTM_NONE, false, ttInt, true));
  CHECK(Case.Function->DoesReturnOnStack());
  auto Invalid = Case.Make(1, 1);
  CHECK((asCByteCodeVerifier::Verify(*Invalid)) == (asEByteCodeVerifyStatus::InvalidFrame));
  auto Valid = Case.Make(1 + AS_PTR_SIZE, 1 + AS_PTR_SIZE);
  CHECK((asCByteCodeVerifier::Verify(*Valid)) == (asEByteCodeVerifyStatus::Succeeded));
 }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.TargetChecksBodyWithoutInImageRequirement", "[VM][VMReturnAdmission]")
 {
  FReturnCase Case;
  CHECK(Case.Define(ttInt64));
  auto Image = Case.Make(1, 1, false);
  REQUIRE((Image.Get()) != nullptr);
  CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
  FNativeEngineOwner Engine;
  CHECK((Engine.Ptr->RegisterExternalDefinitions(Case.Definitions.TakeSet())) == (asERegistrationResult::Succeeded));
  asCExecutableSnapshot* Snapshot = nullptr;
  const auto Status = asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot);
  if (Snapshot) Snapshot->Release();
  CHECK((Status) == (asEByteCodeLinkStatus::SchemaMismatch));
  CHECK((Engine.Ptr->FindPublishedExecutable(Case.Function->GetStableKey())) == nullptr);
 }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.ScalarShorthandRetainsMethodArgumentPop", "[VM][VMReturnAdmission]")
 {
  FReturnCase Case;
  CHECK(Case.Define(ttInt, asTM_NONE, true));
  auto Image = Case.Make(1 + AS_PTR_SIZE, 1 + AS_PTR_SIZE, true, true);
  FNativeEngineOwner Engine;
  CHECK((Engine.Ptr->RegisterExternalDefinitions(Case.Definitions.TakeSet())) == (asERegistrationResult::Succeeded));
  asCExecutableSnapshot* Snapshot = nullptr;
  CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
  const auto* Executable = Engine.Ptr->FindPublishedExecutable(Case.Function->GetStableKey());
  REQUIRE((Executable) != nullptr);
  const auto& Code = Executable->scriptData->byteCode;
  const asDWORD* Ret = &Code[Code.GetLength() - 1];
  const asWORD Pop = asBC_WORDARG0(Ret);
  Snapshot->Release();
  CHECK((Pop) == (static_cast<asWORD>(1 + AS_PTR_SIZE)));
 }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.ScalarShorthandRejectsWideReturn", "[VM][VMReturnAdmission]")
 {
  FReturnCase Case;
  CHECK(Case.Define(ttInt, asTM_NONE, false, ttInt64));
  auto Image = Case.Make(1, 1, true, true);
  FNativeEngineOwner Engine;
  CHECK((Engine.Ptr->RegisterExternalDefinitions(Case.Definitions.TakeSet())) == (asERegistrationResult::Succeeded));
  asCExecutableSnapshot* Snapshot = nullptr;
  auto Status = asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot);
  if (Snapshot) Snapshot->Release();
  CHECK((asEByteCodeLinkStatus::Succeeded) != (Status));
  CHECK((Engine.Ptr->FindPublishedExecutable(Case.Function->GetStableKey())) == nullptr);
 }
 TEST_CASE("AngelscriptCore.VM.VMReturnAdmission.RepeatedNestedCallsPreserveResultsArgumentsAndStackPosition", "[VM][VMReturnAdmission]")
 {
  FDetachedDefinitionFixture Definitions;
  asSDefinitionParameter Param; Param.Type = Definitions.Set->Primitive(ttInt);
  auto* Probe = Definitions.DefineFunction(TEXT("Probe"), TEXT(""), asFUNC_SYSTEM, Definitions.Set->Primitive(ttVoid), MakeArrayView(&Param, 1));
  auto* Inner = Definitions.DefineFunction(TEXT("Inner"), TEXT(""), asFUNC_SCRIPT, Definitions.Set->Primitive(ttInt), MakeArrayView(&Param, 1));
  auto* Run = Definitions.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Definitions.Set->Primitive(ttInt), {});
  CHECK(Definitions.FinalizeAndFreeze());
  FNativeEngineOwner Engine;
  CHECK((Engine.Ptr->RegisterExternalDefinitions(Definitions.TakeSet())) == (asERegistrationResult::Succeeded));
  CHECK((Engine.Ptr->BindNativeFunction(Probe->GetStableKey(), asFUNCTION(Observe), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  asCByteCodeImageBuilder Builder;
  asUINT ProbeSlot=0, InnerSlot=0, RunSlot=0;
  CHECK((Builder.AddFunctionRequirement(*Probe, ProbeSlot)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.AddFunctionRequirement(*Inner, InnerSlot)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.BeginFunction(Inner->GetStableKey(), Inner->GetStableKey(), 4, 1)) == (asEByteCodeImageStatus::Succeeded));
  auto Arg=ByteLocal(0), Call=ByteSlot(asEByteCodeOperandKind::FunctionSlot, ProbeSlot), Ret=ByteImm16(1);
  CHECK((Builder.Emit(asBC_PshV4, MakeArrayView(&Arg,1))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call,1))) == (asEByteCodeImageStatus::Succeeded));
  asSByteCodeOperand One[2]={ByteLocal(1),ByteImm32(1)}, Add[3]={ByteLocal(2),Arg,ByteLocal(1)};
  CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(One,2))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.Emit(asBC_ADDi, MakeArrayView(Add,3))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(Add,1))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret,1))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 4, 0)) == (asEByteCodeImageStatus::Succeeded));
  for (int32 Index=0; Index<2; ++Index)
  {
   auto Value=ByteImm32(Index==0 ? 10 : 20), Invoke=ByteSlot(asEByteCodeOperandKind::FunctionSlot, InnerSlot), Save=ByteLocal(Index+1);
   CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Value,1))) == (asEByteCodeImageStatus::Succeeded));
   CHECK((Builder.Emit(asBC_CALL, MakeArrayView(&Invoke,1))) == (asEByteCodeImageStatus::Succeeded));
   CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Save,1))) == (asEByteCodeImageStatus::Succeeded));
  }
  asSByteCodeOperand Sum[3]={ByteLocal(3),ByteLocal(1),ByteLocal(2)};
  CHECK((Builder.Emit(asBC_ADDi, MakeArrayView(Sum,3))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(Sum,1))) == (asEByteCodeImageStatus::Succeeded));
  Ret=ByteImm16(0);
  CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret,1))) == (asEByteCodeImageStatus::Succeeded));
  CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
  TUniquePtr<asCByteCodeImage> Image;
  CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
  asCExecutableSnapshot* Snapshot=nullptr;
  CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image,Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
  auto* Context=Engine.Ptr->CreateContext();
  Observed.Reset(); StackPositions.Reset();
  for (int32 Repeat=0;Repeat<3;++Repeat)
  {
   CHECK((Context->Prepare(Run)) == (0));
   CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
   CHECK((static_cast<int32>(Context->GetReturnDWord())) == (32));
  }
  CHECK(Observed==TArray<int32>({10,20,10,20,10,20}));
  CHECK((StackPositions.Num()) == (6));
  for (auto* Position : StackPositions) CHECK(Position==StackPositions[0]);
  Context->Release(); Snapshot->Release();
 }
}
