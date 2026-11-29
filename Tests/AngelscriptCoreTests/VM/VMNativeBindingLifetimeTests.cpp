#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_generic.h"
#include <atomic>
#include <thread>

namespace AngelscriptCoreTests_VM_VMNativeBindingLifetimeTests
{
static void First(asIScriptGeneric* G) { G->SetReturnDWord(41); }
 static void Second(asIScriptGeneric* G) { G->SetReturnDWord(42); }
 inline static std::weak_ptr<asSSystemFunctionInterface> ActiveGeneration;
 inline static bool ActiveSurvived = false;
 inline static asEByteCodeLinkStatus RebindStatus = asEByteCodeLinkStatus::InvalidArgument;
 static void Reentrant(asIScriptGeneric* G)
 {
  auto* E = static_cast<asCScriptEngine*>(G->GetEngine());
  auto* F = static_cast<asCScriptFunction*>(G->GetFunction());
  RebindStatus = E->BindNativeFunction(F->GetStableKey(), asFUNCTION(Second), asCALL_GENERIC);
  ActiveSurvived = !ActiveGeneration.expired();
  G->SetReturnDWord(41);
 }
 inline static int32 ObservedValue = 0;
 static void ReentrantValue(asIScriptGeneric* G)
 {
  ObservedValue = *static_cast<int32*>(G->GetArgObject(0));
  Reentrant(G);
 }
 struct FCase
 {
  FDetachedDefinitionFixture Definitions;
  asCScriptFunction* Function = nullptr;
  FNativeEngineOwner Engine;
  bool Start()
  {
   Function = Definitions.DefineFunction(TEXT("Native"), TEXT(""), asFUNC_SYSTEM, Definitions.Set->Primitive(ttInt), {});
   return Function && Definitions.FinalizeAndFreeze()
    && Engine.Ptr->RegisterExternalDefinitions(Definitions.TakeSet()) == asERegistrationResult::Succeeded;
  }
 };
 int32 InvokeLease(FCase& T, const std::shared_ptr<asSSystemFunctionInterface>& Lease)
 {
  asCGeneric Generic(T.Engine.Ptr, T.Function, nullptr, nullptr);
  reinterpret_cast<void (*)(asIScriptGeneric*)>(Lease->func)(&Generic);
  return static_cast<int32>(Generic.returnVal);
 }
 void Execute(FCase& T, int32 Expected)
 {
  auto* C = T.Engine.Ptr->CreateContext();
  CHECK((C->Prepare(T.Function)) == (0));
  CHECK((C->Execute()) == (asEXECUTION_FINISHED));
  CHECK((static_cast<int32>(C->GetReturnDWord())) == (Expected));
  C->Release();
 }

 TEST_CASE("AngelscriptCore.VM.VMNativeBindingLifetime.OldGenerationInvokesOriginalAfterReplacementAndExpiresOnRelease", "[VM][VMNativeBindingLifetime]")
 {
  FCase T; CHECK(T.Start());
  CHECK((T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), asFUNCTION(First), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  auto Old = T.Engine.Ptr->AcquireSystemInterface(T.Function);
  REQUIRE((Old.get()) != nullptr);
  std::weak_ptr<asSSystemFunctionInterface> Weak = Old;
  CHECK((T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), asFUNCTION(Second), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  auto Current = T.Engine.Ptr->AcquireSystemInterface(T.Function);
  REQUIRE((Current.get()) != nullptr);
  CHECK(Old != Current);
  CHECK((InvokeLease(T, Old)) == (41));
  CHECK((InvokeLease(T, Current)) == (42));
  Execute(T, 42);
  CHECK_FALSE(Weak.expired());
  Old.reset();
  CHECK(Weak.expired());
 }
 TEST_CASE("AngelscriptCore.VM.VMNativeBindingLifetime.InvalidReplacementPreservesInstalledCallback", "[VM][VMNativeBindingLifetime]")
 {
  FCase T; CHECK(T.Start());
  CHECK((T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), asFUNCTION(First), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  CHECK((T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), asFUNCTION(Second), asCALL_CDECL)) == (asEByteCodeLinkStatus::InvalidArgument));
  Execute(T, 41);
  CHECK((T.Function->sysFuncIntf) == nullptr);
 }
 TEST_CASE("AngelscriptCore.VM.VMNativeBindingLifetime.RetiredEngineRejectsReplacementBeforeBindingMutation", "[VM][VMNativeBindingLifetime]")
 {
  FCase T; CHECK(T.Start());
  CHECK((T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), asFUNCTION(First), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  T.Engine.Ptr->RetireExternalDefinitions();
  CHECK((T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), asFUNCTION(Second), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Retired));
 }
 TEST_CASE("AngelscriptCore.VM.VMNativeBindingLifetime.ReentrantReplacementRetainsActiveDescriptorThroughReturn", "[VM][VMNativeBindingLifetime]")
 {
  FCase T; CHECK(T.Start());
  CHECK((T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), asFUNCTION(Reentrant), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  auto Acquired = T.Engine.Ptr->AcquireSystemInterface(T.Function);
  REQUIRE((Acquired.get()) != nullptr); // Stop RED before any unowned self-replacement executes.
  ActiveGeneration = Acquired; Acquired.reset(); ActiveSurvived = false;
  Execute(T, 41);
  CHECK((RebindStatus) == (asEByteCodeLinkStatus::Succeeded));
  CHECK(ActiveSurvived);
  CHECK(ActiveGeneration.expired());
  Execute(T, 42);
 }
 TEST_CASE("AngelscriptCore.VM.VMNativeBindingLifetime.ReentrantReplacementCleansTransferredValueExactlyOnce", "[VM][VMNativeBindingLifetime]")
 {
  FDetachedDefinitionFixture F;
  auto* Value = F.DefineType(TEXT("Payload"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
  CHECK((F.Set->SetNativeLayout(*Value, sizeof(int32), alignof(int32))) == (asEDefinitionResult::Succeeded));
  asSDefinitionParameter P; P.Type = asCDataType::CreateType(Value, false);
  auto* Function = F.DefineFunction(TEXT("Consume"), TEXT(""), asFUNC_SYSTEM, F.Set->Primitive(ttInt), MakeArrayView(&P, 1));
  CHECK(F.FinalizeAndFreeze());
  FNativeEngineOwner E;
  CHECK((E.Ptr->RegisterExternalDefinitions(F.TakeSet())) == (asERegistrationResult::Succeeded));
  CHECK((E.Ptr->BindNativeFunction(Function->GetStableKey(), asFUNCTION(ReentrantValue), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  CHECK((Function->parameterOffsets.GetLength()) == (0u));
  CHECK((Function->spaceNeededForArguments) == (0));
  auto Lease = E.Ptr->AcquireSystemInterface(Function);
  REQUIRE((Lease.get()) != nullptr);
  ActiveGeneration = Lease; Lease.reset(); ActiveSurvived = false; ObservedValue = 0;
  auto* C = E.Ptr->CreateContext();
  CHECK((C->Prepare(Function)) == (0));
  auto* Payload = static_cast<int32*>(E.Ptr->CallAlloc(Value));
  REQUIRE((Payload) != nullptr); *Payload = 41;
  CHECK((C->SetArgObject(0, Payload)) == (0));
  void** Argument = static_cast<void**>(C->GetAddressOfArg(0));
  REQUIRE((Argument) != nullptr);
  CHECK((C->Execute()) == (asEXECUTION_FINISHED));
  CHECK((ObservedValue) == (41));
  CHECK((static_cast<int32>(C->GetReturnDWord())) == (41));
  CHECK((RebindStatus) == (asEByteCodeLinkStatus::Succeeded));
  CHECK(ActiveSurvived);
  CHECK(ActiveGeneration.expired());
  CHECK((Function->parameterOffsets.GetLength()) == (0u));
  CHECK((Function->spaceNeededForArguments) == (0));
  CHECK((*Argument) == nullptr); // The moved value was freed and the slot retired, including later Unprepare.
  CHECK((C->Unprepare()) == (0));
  C->Release();
 }
 TEST_CASE("AngelscriptCore.VM.VMNativeBindingLifetime.ConcurrentReadersSeeCompleteRetainedGenerations", "[VM][VMNativeBindingLifetime]")
 {
  FCase T; CHECK(T.Start());
  CHECK((T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), asFUNCTION(First), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
  auto Guard = T.Engine.Ptr->AcquireSystemInterface(T.Function);
  REQUIRE((Guard.get()) != nullptr);
  std::atomic<bool> Start = false;
  std::atomic<int32> Errors = 0;
  auto Reader = [&]
  {
   while (!Start.load()) std::this_thread::yield();
   for (int32 N = 0; N < 200; ++N)
   {
    auto Lease = T.Engine.Ptr->AcquireSystemInterface(T.Function);
    if (!Lease) { ++Errors; continue; }
    const int32 Result = InvokeLease(T, Lease);
    if (Result != 41 && Result != 42) ++Errors;
   }
  };
  std::thread A(Reader), B(Reader);
  Start = true;
  for (int32 N = 0; N < 100; ++N)
   if (T.Engine.Ptr->BindNativeFunction(T.Function->GetStableKey(), N % 2 ? asFUNCTION(First) : asFUNCTION(Second), asCALL_GENERIC) != asEByteCodeLinkStatus::Succeeded) ++Errors;
  A.join(); B.join();
  CHECK((Errors.load()) == (0));
  CHECK((InvokeLease(T, Guard)) == (41));
 }
 TEST_CASE("AngelscriptCore.VM.VMNativeBindingLifetime.DescriptorLeaseKeepsDeclarationReadableAfterEngineAndProducerRelease", "[VM][VMNativeBindingLifetime]")
 {
  std::shared_ptr<asSSystemFunctionInterface> Lease;
  asCScriptFunction* Function = nullptr;
  {
   FCase T; CHECK(T.Start()); Function = T.Function;
   CHECK((T.Engine.Ptr->BindNativeFunction(Function->GetStableKey(), asFUNCTION(First), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
   Lease = T.Engine.Ptr->AcquireSystemInterface(Function);
   REQUIRE((Lease.get()) != nullptr);
  }
  CHECK((FString(UTF8_TO_TCHAR(Function->GetName()))) == (FString(TEXT("Native"))));
  CHECK((Function->GetParamCount()) == (0u));
  std::weak_ptr<asSSystemFunctionInterface> Weak = Lease;
  Lease.reset();
  CHECK(Weak.expired());
 }
}
