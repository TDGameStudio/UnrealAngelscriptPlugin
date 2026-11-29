#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "as_builder.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_visitor.h"
#include "frontend/AST/as_type_context.h"
#include "Misc/ScopeExit.h"

namespace
{
	struct FHost
	{
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();
		asCScriptFunction* Add = nullptr;
		asCObjectType* Item = nullptr;
		asCScriptFunction* Read = nullptr;
		asCScriptFunction* Mutate = nullptr;
		AS_NAMESPACE_QUALIFIER asSStableKey IntType;
		bool Initialize()
		{
if (Set->SetIdentityContext(Context) != asEDefinitionResult::Succeeded) return false;
			Context->InternPrimitiveTypeUse(asEPrimitiveType::Int32, IntType);
			asSFunctionIdentityDescriptor AddIdentity;
			AddIdentity.StableScope = TEXT("frozen-host");
			AddIdentity.NamespacePath = {TEXT("Host")};
			AddIdentity.Name = TEXT("Add");
			AddIdentity.Kind = asEFunctionIdentityKind::Global;
			AddIdentity.ReturnType = IntType;
			AddIdentity.Parameters.Add({IntType});
			asSStableKey AddKey;
			asSDefinitionParameter Parameter;
			Parameter.Name = "Value";
			Parameter.Type = Set->Primitive(ttInt);
			if (Context->GetIdentityRegistry().InternFunction(AddIdentity, AddKey) != asETypeIdentityStatus::Succeeded
				|| Set->CreateFunction(AddKey, "Add", "Host", asFUNC_SCRIPT, Add) != asEDefinitionResult::Succeeded
				|| Set->DefineFunction(*Add, Set->Primitive(ttInt), {Parameter}) != asEDefinitionResult::Succeeded
				|| Set->SetFunctionDeclarationFacts(*Add, asEFunctionIdentityKind::Global) != asEDefinitionResult::Succeeded)
				return false;
			asSNominalTypeDescriptor ItemIdentity;
			ItemIdentity.StableScope = TEXT("frozen-host");
			ItemIdentity.Name = TEXT("Item");
			ItemIdentity.Kind = asETypeDeclKind::Class;
			asSStableKey ItemKey;
			if (Context->GetIdentityRegistry().InternNominalType(ItemIdentity, ItemKey) != asETypeIdentityStatus::Succeeded
				|| Set->CreateObjectType(ItemKey, "Item", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Item) != asEDefinitionResult::Succeeded)
				return false;
			asSFunctionIdentityDescriptor ReadIdentity;
			ReadIdentity.StableScope = TEXT("frozen-host");
			ReadIdentity.Name = TEXT("Read");
			ReadIdentity.Kind = asEFunctionIdentityKind::Method;
			ReadIdentity.Owner = ItemKey;
			ReadIdentity.ReturnType = IntType;
			ReadIdentity.Modifiers = asEFunctionIdentityModifiers::ConstMethod;
			asSStableKey ReadKey;
			if (Context->GetIdentityRegistry().InternFunction(ReadIdentity, ReadKey) != asETypeIdentityStatus::Succeeded
				|| Set->CreateFunction(ReadKey, "Read", "", asFUNC_SCRIPT, Read) != asEDefinitionResult::Succeeded
				|| Set->DefineFunction(*Read, Set->Primitive(ttInt), {}, Item) != asEDefinitionResult::Succeeded
				|| Set->SetFunctionDeclarationFacts(*Read, asEFunctionIdentityKind::Method, Item) != asEDefinitionResult::Succeeded)
				return false;
			Read->SetReadOnly(true);
			asSFunctionIdentityDescriptor MutateIdentity = ReadIdentity;
			MutateIdentity.Name = TEXT("Mutate");
			MutateIdentity.ReturnType = IntType;
			MutateIdentity.Modifiers = asEFunctionIdentityModifiers::None;
			asSStableKey MutateKey;
			return Context->GetIdentityRegistry().InternFunction(MutateIdentity, MutateKey) == asETypeIdentityStatus::Succeeded
				&& Set->CreateFunction(MutateKey, "Mutate", "", asFUNC_SCRIPT, Mutate) == asEDefinitionResult::Succeeded
				&& Set->DefineFunction(*Mutate, Set->Primitive(ttInt), {}, Item) == asEDefinitionResult::Succeeded
				&& Set->SetFunctionDeclarationFacts(*Mutate, asEFunctionIdentityKind::Method, Item) == asEDefinitionResult::Succeeded
				&& Set->FinalizeLayouts() == asEDefinitionResult::Succeeded
				&& Set->Freeze() == asEDefinitionResult::Succeeded
				&& Set->ValidateFrozenDefinitions();
		}
	};
	struct FBuilderInput
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		explicit FBuilderInput(const FString& Source, TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> TypeContext,
			asCDefinitions* Host)
		{
			Sources = AngelscriptNativeEngineTest::MakeSourceList(TEXT("Main.as"), Source);
			Options.StableScope = TEXT("frozen-host.source");
			Options.TypeContext = TypeContext;
			if (Host) Options.Dependencies.Add(Host);
		}
		FString DescribeFailure(const asCBuilder& Builder) const
		{
			FString Out = FString::Printf(TEXT("stage=%d"), int32(Builder.GetStage()));
			for (uint8 Stage = 0; Stage < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Stage)
			{
				if (const auto* Result = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage)))
					Out += FString::Printf(TEXT(" | %d succ=%d err=%s"), int32(Stage), Result->Succeeded ? 1 : 0, *Result->Error);
			}
			return Out;
		}
	};
	static const AS_NAMESPACE_QUALIFIER asCCallExpr* FindCall(const AS_NAMESPACE_QUALIFIER asCASTNode* Root)
	{
		const AS_NAMESPACE_QUALIFIER asCCallExpr* Call = nullptr;
		AS_NAMESPACE_QUALIFIER asCASTVisitor::Walk(Root, [&Call](const AS_NAMESPACE_QUALIFIER asCASTNode& Node)
		{
			if (!Call) Call = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(&Node);
		});
		return Call;
	}
}

TEST_CASE("AngelscriptCore.Compile.FrozenHostSemantics.FrozenHostGlobalCallSelectsAuthenticatedKey", "[Compile][FrozenHostSemantics]")
{
	FHost Host;
	CHECK(Host.Initialize());
	FBuilderInput Input(TEXT("int F() { return Host::Add(42); }"), Host.Context, Host.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough();
	{
		INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
		CHECK(Built);
	}
	const AS_NAMESPACE_QUALIFIER asCFunctionDecl* Function = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
		Builder.GetCompilationSession()->Lookup(TEXT("F"))[0]);
	REQUIRE((Function) != nullptr);
	const AS_NAMESPACE_QUALIFIER asCCallExpr* Call = FindCall(Function->GetBody());
	REQUIRE((Call) != nullptr);
	const auto* Callee = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Call->GetCallee());
	REQUIRE((Callee) != nullptr);
	CHECK(Callee->GetExternalIdentity() == Host.Add->GetStableKey());
	CHECK(Callee->GetExternalFunction() == Host.Add);
}

TEST_CASE("AngelscriptCore.Compile.FrozenHostSemantics.ConstHostReceiverRejectsMutableMethod", "[Compile][FrozenHostSemantics]")
{
	FHost Host;
	CHECK(Host.Initialize());
	FBuilderInput Allowed(TEXT("int F(const Item Value) { return Value.Read(); }"), Host.Context, Host.Set.Get());
	asCBuilder AllowedBuilder(Allowed.Sources, Allowed.Options);
	const bool AllowedBuilt = AllowedBuilder.RunThrough();
	{
		INFO(TCHAR_TO_UTF8(*FString(Allowed.DescribeFailure(AllowedBuilder))));
		CHECK(AllowedBuilt);
	}
	FBuilderInput Denied(TEXT("int F(const Item Value) { return Value.Mutate(); }"), Host.Context, Host.Set.Get());
	asCBuilder DeniedBuilder(Denied.Sources, Denied.Options);
	CHECK_FALSE(DeniedBuilder.RunThrough());
}

TEST_CASE("AngelscriptCore.Compile.FrozenHostSemantics.UnfrozenOrForeignImageCannotEnterLookup", "[Compile][FrozenHostSemantics]")
{
	FHost Host;
	CHECK(Host.Initialize());
	auto Draft = MakeUnique<asCDefinitions>();
	CHECK(Draft->SetIdentityContext(Host.Context) == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asCSourceManager Sources;
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Sources);
	AS_NAMESPACE_QUALIFIER asCCompilationSession Session(Sources, Diagnostics, TEXT("frozen-host"), Host.Context);
	CHECK_FALSE(Session.AddExternalDefinitions(Draft.Get()));
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Foreign = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	AS_NAMESPACE_QUALIFIER asCCompilationSession ForeignSession(Sources, Diagnostics, TEXT("frozen-host-foreign"), Foreign);
	CHECK_FALSE(ForeignSession.AddExternalDefinitions(Host.Set.Get()));
	Host.Add->name = "Tampered";
	CHECK_FALSE(Session.AddExternalDefinitions(Host.Set.Get()));
}

TEST_CASE("AngelscriptCore.Compile.FrozenHostSemantics.OmittedHostDefaultWithoutTypedValueIsUnsupported", "[Compile][FrozenHostSemantics]")
{
	FHost Host;
	CHECK(Host.Initialize());
	asCString* Default = asNEW(asCString)("7");
	Host.Add->defaultArgs.PushLast(Default);
	FBuilderInput Input(TEXT("int F() { return Host::Add(); }"), Host.Context, Host.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough();
	FString Errors;
	for (uint8 Stage = 0; Stage < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Stage)
		if (const auto* Result = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage)))
			Errors += Result->Error + TEXT(" ") + Result->Text;
	{
		INFO(TCHAR_TO_UTF8(*FString(Errors)));
		CHECK_FALSE(Built);
	}
}

TEST_CASE("AngelscriptCore.Compile.FrozenHostSemantics.ReleasedCallerImageDoesNotInvalidateSelectedHostFunction", "[Compile][FrozenHostSemantics]")
{
	TUniquePtr<asCDefinitions> HostSet;
	AS_NAMESPACE_QUALIFIER asSStableKey Key;
	{
		FHost Host;
		CHECK(Host.Initialize());
		Key = Host.Add->GetStableKey();
		FBuilderInput Input(TEXT("int F() { return Host::Add(42); }"), Host.Context, Host.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool Built = Builder.RunThrough();
		{
			INFO(TCHAR_TO_UTF8(*FString(Input.DescribeFailure(Builder))));
			CHECK(Built);
		}
		HostSet = MoveTemp(Host.Set);
	}
	CHECK(bool(HostSet));
	REQUIRE((HostSet->FindFunction(Key)) != nullptr);
}
