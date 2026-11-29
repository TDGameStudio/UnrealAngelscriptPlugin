#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_context.h"
#include "Misc/ScopeExit.h"

namespace SDKSurfaceTests
{
 template<class T> constexpr bool HasShared = requires(T& V) { V.IsShared(); };
 template<class T> constexpr bool HasSetShared = requires(T& V) { V.SetShared(true); };
 template<class T> constexpr bool HasLookup = requires(T& V) { V.GetModule("Old"); } && requires(T& V) { V.GetModuleCount(); } && requires(T& V) { V.GetModuleByIndex(0); };
 template<class T> constexpr bool HasFactory = requires(T& V) { V.DiscardModule("Old"); } || requires(T& V) { V.GetModuleFromFuncId(0); };
 template<class T> constexpr bool HasModulePointer = requires(T& V) { V.GetModule(); };
 template<class T> constexpr bool HasModuleName = requires(T& V) { V.GetModuleName(); };
 template<class T> constexpr bool HasCompile = requires(T& V) { V.AddScriptSection("Old", ""); } || requires(T& V) { V.Build(); } || requires(T& V) { V.CompileFunction("Old", "", 0, 0, nullptr); };
 template<class T> constexpr bool HasImports = requires(T& V) { V.BindAllImportedFunctions(); } || requires(T& V) { V.ClearImports(); } || requires(T& V) { V.ImportModule(nullptr); };
 static_assert(!HasShared<asIScriptFunction> && !HasShared<asCScriptFunction> && !HasShared<asCTypeInfo> && !HasSetShared<asCScriptFunction>);
 static_assert(HasLookup<asIScriptEngine> && HasLookup<asCScriptEngine>);
 static_assert(!HasFactory<asIScriptEngine> && !HasFactory<asCScriptEngine>);
 static_assert(!HasModulePointer<asITypeInfo> && !HasModulePointer<asCTypeInfo> && !HasModulePointer<asIScriptFunction> && !HasModulePointer<asCScriptFunction>);
 static_assert(!HasModuleName<asIScriptFunction> && !HasModuleName<asCScriptFunction>);
 static_assert(!HasCompile<asIScriptModule> && !HasImports<asIScriptModule>);
 int32 Destructions = 0;
 void Mark(asIScriptGeneric*) { ++Destructions; }
 void Pause(asIScriptGeneric*) { if (auto* C = asGetActiveContext()) C->Suspend(); }
 void Add(asIScriptGeneric* G) { G->SetReturnDWord(G->GetArgDWord(0) + G->GetArgDWord(1)); }
 struct FHost
 {
  FDetachedDefinitionFixture Fixture;
  asCScriptFunction *MarkFn = nullptr, *PauseFn = nullptr, *AddFn = nullptr;
  bool Initialize()
  {
   Fixture.Scope = TEXT("sdk-surface-host");
   MarkFn = Fixture.DefineFunction(TEXT("Mark"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
   PauseFn = Fixture.DefineFunction(TEXT("Pause"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
   asSDefinitionParameter P[2];
   P[0].Name = "A"; P[1].Name = "B"; P[0].Type = P[1].Type = Fixture.Set->Primitive(ttInt);
   AddFn = Fixture.DefineFunction(TEXT("Add"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(P, 2));
   return MarkFn && PauseFn && AddFn && Fixture.FinalizeAndFreeze();
  }
  bool Install(asCScriptEngine& E)
  {
   return RegisterCompiledDefinitions(E, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded
    && E.BindNativeFunction(MarkFn->GetStableKey(), asFUNCTION(Mark), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
    && E.BindNativeFunction(PauseFn->GetStableKey(), asFUNCTION(Pause), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
    && E.BindNativeFunction(AddFn->GetStableKey(), asFUNCTION(Add), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded;
  }
 };
}
TEST_CASE("AngelscriptCore.Compile.SDK.SharingPolicyInterfacesAreAbsent", "[Compile][SDK]")
{
  CHECK_FALSE(SDKSurfaceTests::HasShared<asIScriptFunction>);
  CHECK_FALSE(SDKSurfaceTests::HasShared<asCScriptFunction>);
  CHECK_FALSE(SDKSurfaceTests::HasShared<asCTypeInfo>);
  CHECK_FALSE(SDKSurfaceTests::HasSetShared<asCScriptFunction>);
 }

TEST_CASE("AngelscriptCore.Compile.SDK.ModuleManagementAndMutableProvenanceAreAbsent", "[Compile][SDK]")
{
  CHECK(SDKSurfaceTests::HasLookup<asIScriptEngine>);
  CHECK(SDKSurfaceTests::HasLookup<asCScriptEngine>);
  CHECK_FALSE(SDKSurfaceTests::HasFactory<asIScriptEngine>);
  CHECK_FALSE(SDKSurfaceTests::HasFactory<asCScriptEngine>);
  CHECK_FALSE(SDKSurfaceTests::HasModulePointer<asITypeInfo>);
  CHECK_FALSE(SDKSurfaceTests::HasModulePointer<asCTypeInfo>);
  CHECK_FALSE(SDKSurfaceTests::HasModulePointer<asIScriptFunction>);
  CHECK_FALSE(SDKSurfaceTests::HasModulePointer<asCScriptFunction>);
  CHECK_FALSE(SDKSurfaceTests::HasModuleName<asIScriptFunction>);
  CHECK_FALSE(SDKSurfaceTests::HasModuleName<asCScriptFunction>);
 }

TEST_CASE("AngelscriptCore.Compile.SDK.LookupGetModuleReturnsNullWhenMissing", "[Compile][SDK]")
{
  FNativeEngineOwner Engine;
  CHECK((Engine.Ptr->GetModule("Missing.as")) == nullptr);
  CHECK((Engine.Ptr->GetModule(nullptr)) == nullptr);
  CHECK((static_cast<int>(Engine.Ptr->GetModuleCount())) == (0));
  CHECK((Engine.Ptr->GetModuleByIndex(0)) == nullptr);
 }

TEST_CASE("AngelscriptCore.Compile.SDK.PublicModuleCompilationAndImportsAreAbsent", "[Compile][SDK]")
{
  CHECK_FALSE(SDKSurfaceTests::HasCompile<asIScriptModule>);
  CHECK_FALSE(SDKSurfaceTests::HasImports<asIScriptModule>);
 }

TEST_CASE("AngelscriptCore.Compile.SDK.RemovedAccessorOptionCannotBeEnabledNumerically", "[Compile][SDK]")
{
  FNativeEngineOwner Engine;
  for (asPWORD Mode : {asPWORD(0), asPWORD(1), asPWORD(2), asPWORD(3)})
   CHECK((Engine.Ptr->SetEngineProperty(static_cast<asEEngineProp>(14), Mode)) == (asINVALID_ARG));
  CHECK((Engine.Ptr->GetEngineProperty(static_cast<asEEngineProp>(14))) == (asPWORD(0)));
 }

TEST_CASE("AngelscriptCore.Compile.SDK.SuppliedFilesAndOrdinaryGetterExecuteSeven", "[Compile][SDK]")
{
  FSourceExecutionInput Input(TArray<TPair<FString,FString>>{{TEXT("First.as"), TEXT("int get_Value(){return 7;}")}, {TEXT("Second.as"), TEXT("int Run(){return get_Value();}")}});
  asCBuilder Builder(Input.Sources, Input.Options);
  {
  	INFO(TCHAR_TO_UTF8(*FString(DescribeBuilderFailure(Builder))));
  	CHECK(Builder.RunThrough());
  }
  asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
  auto Emitted = EmitFromSession(Builder);
  CHECK((Emitted.EmissionStatus) == (asEByteCodeEmissionStatus::Succeeded));
  FNativeEngineOwner Engine;
  CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder)) == (asERegistrationResult::Succeeded));
  asCExecutableSnapshot* Snapshot = nullptr;
  CHECK((asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
  ON_SCOPE_EXIT { Snapshot->Release(); };
  auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); };
  CHECK((Context->Prepare(Run)) == (0));
  CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
  CHECK((int32(Context->GetReturnDWord())) == (7));
  FSourceExecutionInput Bad(TEXT("int get_Value(){return 7;} int Run(){return Value;}"));
  asCBuilder BadBuilder(Bad.Sources, Bad.Options);
  CHECK_FALSE(BadBuilder.RunThrough());
 }

TEST_CASE("AngelscriptCore.Compile.SDK.FrozenProviderAndGenericCallSurviveFailedCandidate", "[Compile][SDK]")
{
  SDKSurfaceTests::FHost Host; CHECK(Host.Initialize());
  FSourceExecutionInput Input(TEXT("int Run(){return Host::Add(20,22);}"), Host.Fixture.Context, Host.Fixture.Set.Get());
  asCBuilder Builder(Input.Sources, Input.Options);
  {
  	INFO(TCHAR_TO_UTF8(*FString(DescribeBuilderFailure(Builder))));
  	CHECK(Builder.RunThrough());
  }
  asCDefinitions* Compiled = Builder.GetDefinitions();
  asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
  auto Emitted = EmitFromSession(Builder); CHECK((Emitted.EmissionStatus) == (asEByteCodeEmissionStatus::Succeeded));
  FNativeEngineOwner Engine; CHECK(Host.Install(*Engine.Ptr));
  CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder)) == (asERegistrationResult::Succeeded));
  asCExecutableSnapshot* Snapshot = nullptr;
  CHECK((asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
  ON_SCOPE_EXIT { Snapshot->Release(); };
  FNativeEngineOwner MissingProvider;
  CHECK((RegisterCompiledDefinitions(*MissingProvider.Ptr, *Compiled)) == (asERegistrationResult::ForeignEngine));
  asCExecutableSnapshot* Rejected = nullptr;
  CHECK(asLinkByteCodeImage(*MissingProvider.Ptr, *Emitted.Image, Rejected) != asEByteCodeLinkStatus::Succeeded);
  CHECK((Rejected) == nullptr);
  // An unresolved replacement in this same engine cannot displace the installed executable.
  Emitted.Image->Functions[0].FunctionKey = asSStableKey{};
  CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Rejected) != asEByteCodeLinkStatus::Succeeded);
  CHECK((Rejected) == nullptr);
  auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); };
  CHECK((Context->Prepare(Run)) == (0));
  CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
  CHECK((int32(Context->GetReturnDWord())) == (42));
 }

TEST_CASE("AngelscriptCore.Compile.SDK.HostContextSuspendResumeAbortAndRuntimeFaultKeepCleanup", "[Compile][SDK]")
{
  SDKSurfaceTests::FHost Host; CHECK(Host.Initialize());
  FSourceExecutionInput Input(TEXT("class Box { Box(){} ~Box(){Host::Mark();} } int Run(){Box Hold(); Host::Pause(); return Host::Add(20,22);} int Fail(){Box Hold(); int Zero=0; return 1/Zero;} int Recovery(){return 97;}"), Host.Fixture.Context, Host.Fixture.Set.Get());
  asCBuilder Builder(Input.Sources, Input.Options);
  {
  	INFO(TCHAR_TO_UTF8(*FString(DescribeBuilderFailure(Builder))));
  	CHECK(Builder.RunThrough());
  }
  asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
  asCScriptFunction* Fail = FindSourceFunction(Builder, "Fail");
  asCScriptFunction* Recovery = FindSourceFunction(Builder, "Recovery");
  auto Emitted = EmitFromSession(Builder); CHECK((Emitted.EmissionStatus) == (asEByteCodeEmissionStatus::Succeeded));
  FNativeEngineOwner Engine; CHECK(Host.Install(*Engine.Ptr));
  CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder)) == (asERegistrationResult::Succeeded));
  asCExecutableSnapshot* Snapshot = nullptr;
  CHECK((asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
  ON_SCOPE_EXIT { Snapshot->Release(); };
  auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); };
  SDKSurfaceTests::Destructions = 0;
  CHECK((Context->Prepare(Run)) == (0));
  CHECK((Context->Execute()) == (asEXECUTION_SUSPENDED));
  CHECK((SDKSurfaceTests::Destructions) == (0));
  CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
  CHECK((int32(Context->GetReturnDWord())) == (42));
  CHECK((SDKSurfaceTests::Destructions) == (1));
  CHECK((Context->Prepare(Run)) == (0));
  CHECK((Context->Execute()) == (asEXECUTION_SUSPENDED));
  CHECK((Context->Abort()) == (0));
  CHECK((SDKSurfaceTests::Destructions) == (2));
  CHECK((Context->Prepare(Fail)) == (0));
  CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
  CHECK((SDKSurfaceTests::Destructions) == (3));
  CHECK((Context->Prepare(Recovery)) == (0));
  CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
  CHECK((int32(Context->GetReturnDWord())) == (97));
 }
