#include "as_bytecode_emitter.h"
#include "as_bytecode_emitter_internal.h"
#include "as_bytecode_image.h"
#include "as_bytecode_image_builder.h"
#include "as_bytecode_optimizer.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/Sema/as_body_fragment.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/AST/as_decl.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/AST/as_stmt.h"

BEGIN_AS_NAMESPACE

namespace
{
    bool ResolveSourceLocalType(const asSByteCodeEmitFrame& Frame, const asCQualType& Input, asCDataType& Out)
    {
        if (!Input.IsValid()) return false;
        if (const auto* Builtin = dyn_cast<asCBuiltinType>(Input.GetType()))
        {
            eTokenType Token = ttUnrecognizedToken;
            switch (Builtin->GetPrimitive())
            {
            case asEPrimitiveType::Bool: Token = ttBool; break;
            case asEPrimitiveType::Int8: Token = ttInt8; break;
            case asEPrimitiveType::Int16: Token = ttInt16; break;
            case asEPrimitiveType::Int32: Token = ttInt; break;
            case asEPrimitiveType::Int64: Token = ttInt64; break;
            case asEPrimitiveType::UInt8: Token = ttUInt8; break;
            case asEPrimitiveType::UInt16: Token = ttUInt16; break;
            case asEPrimitiveType::UInt32: Token = ttUInt; break;
            case asEPrimitiveType::UInt64: Token = ttUInt64; break;
            case asEPrimitiveType::Float32: Token = ttFloat32; break;
            case asEPrimitiveType::Float64: Token = ttFloat64; break;
            default: return false;
            }
            Out = asCDataType::CreatePrimitive(Token, false);
        }
        else
        {
            asCTypeInfo* Type = nullptr;
            if (const auto* Nominal = dyn_cast<asCNominalType>(Input.GetType())) Type = Frame.TypeInfos.FindRef(Nominal->GetDeclarationIdentity());
            else if (const auto* Generic = dyn_cast<asCGenericType>(Input.GetType())) Type = Frame.TypeInfos.FindRef(Generic->GetStableIdentity());
            if (!Type) return false;
            Out = asCDataType::CreateType(Type, false);
        }
        if (Input.IsHandle() && Out.MakeHandle(true, true) < 0) return false;
        if (Input.IsConst()) { if (Input.IsHandle()) Out.MakeHandleToConst(true); else Out.MakeReadOnly(true); }
        if (Input.IsReference()) Out.MakeReference(true);
        Out.SetMetadataNullable(Input.IsNullable());
        return true;
    }
	constexpr asUINT DefaultFrameDWords = 64;
	constexpr asUINT DiagnosticNotReady = 5101;
	constexpr asUINT DiagnosticInvalidInput = 5102;
	constexpr asUINT DiagnosticUnsupported = 5103;
	constexpr asUINT DiagnosticResource = 5104;
	const TCHAR* FragmentKey = TEXT("bytecode-emitter");

	bool SessionHasRecovery(const asCCompilationSession& Session)
	{
		if (Session.HasRecoveryNodes())
		{
			return true;
		}
		if (const asCTranslationUnitDecl* Unit = Session.GetTranslationUnit())
		{
			for (asCDecl* Decl : Unit->GetDecls())
			{
				if (isa<asCRecoveryDecl>(Decl))
				{
					return true;
				}
			}
		}
		return false;
	}

	asUINT ParameterDwords(const asCScriptFunction& Function)
	{
		asUINT Size = 0;
		if (Function.objectType)
		{
			Size += AS_PTR_SIZE;
		}
		if (Function.DoesReturnOnStack())
		{
			Size += AS_PTR_SIZE;
		}
		for (asUINT Index = 0; Index < Function.parameterTypes.GetLength(); ++Index)
		{
			Size += Function.parameterTypes[Index].GetSizeOnStackDWords();
		}
		return Size;
	}

	void FillFailureLocation(asSByteCodeEmissionFailure& Failure, const asCCompilationSession& Session, const asCASTNode* Node)
	{
		if (!Node)
		{
			return;
		}
		Failure.NodeKind = Node->GetRawKind();
		asCSourceManager Manager(Session.GetASTContext().GetSources());
		asSSourceLineColumn LineColumn;
		if (Manager.TryGetLineColumn(Node->GetSourceRange().Begin, LineColumn))
		{
			Failure.Line = static_cast<int32>(LineColumn.Line);
			Failure.Column = static_cast<int32>(LineColumn.Column);
		}
		asSStableSourceAnchor Anchor;
		if (Manager.TryCreateStableAnchor(Node->GetSourceRange(), Anchor))
		{
			Failure.StableSourceKey = Anchor.LogicalSourceKey;
		}
	}

	void FailEmission(
		asSByteCodeEmissionResult& Result,
		const asCCompilationSession* Session,
		asEByteCodeEmissionStatus Status,
		const asCScriptFunction* Function,
		const asCASTNode* Node,
		FStringView Message)
	{
		Result.EmissionStatus = Status;
		Result.Failure.StableFragmentKey = FragmentKey;
		if (Function)
		{
			Result.Failure.FunctionKey = Function->GetStableKey();
		}
		if (Session)
		{
			FillFailureLocation(Result.Failure, *Session, Node);
			asCDiagnosticFragment Fragment = Session->GetDiagnosticsEngine().CreateFragment(FragmentKey);
			asSDiagnosticRecord Record;
			switch (Status)
			{
			case asEByteCodeEmissionStatus::NotReady: Record.DiagnosticID = DiagnosticNotReady; break;
			case asEByteCodeEmissionStatus::InvalidInput: Record.DiagnosticID = DiagnosticInvalidInput; break;
			case asEByteCodeEmissionStatus::UnsupportedLowering: Record.DiagnosticID = DiagnosticUnsupported; break;
			case asEByteCodeEmissionStatus::ResourceLimit: Record.DiagnosticID = DiagnosticResource; break;
			default: Record.DiagnosticID = DiagnosticInvalidInput; break;
			}
			Record.Severity = asEDiagnosticSeverity::Error;
			if (Node && Node->GetSourceRange().IsOrdered())
			{
				Record.PrimaryRange = Node->GetSourceRange();
			}
			Record.Arguments.Add(asSDiagnosticArgument::FromText(Message));
			Record.StableFragmentKey = FragmentKey;
			Result.Failure.Diagnostics.Add(Record);
			Fragment.Report(Record);
			Session->GetDiagnosticsEngine().Submit(MoveTemp(Fragment));
		}
	}
}

asSByteCodeEmissionResult asEmitByteCodeImage(
	const asCCompilationSession* Session,
	const asCDefinitions* FrozenDefinitions,
	const asSByteCodeEmissionOptions& Options,
	TUniquePtr<asCByteCodeImage>& OutImage)
{
	asSByteCodeEmissionResult Result;
	if (!Session)
	{
		FailEmission(Result, nullptr, asEByteCodeEmissionStatus::InvalidInput, nullptr, nullptr, TEXT("null-session"));
		return Result;
	}
	if (SessionHasRecovery(*Session))
	{
		FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, nullptr, Session->GetTranslationUnit(), TEXT("recovery-ast"));
		return Result;
	}
	if (!Session->IsASTVerified())
	{
		FailEmission(Result, Session, asEByteCodeEmissionStatus::NotReady, nullptr, Session->GetTranslationUnit(), TEXT("unverified-session"));
		return Result;
	}
	if (!FrozenDefinitions)
	{
		FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, nullptr, Session->GetTranslationUnit(), TEXT("null-definitions"));
		return Result;
	}
	if (!FrozenDefinitions->IsFrozen())
	{
		FailEmission(Result, Session, asEByteCodeEmissionStatus::NotReady, nullptr, Session->GetTranslationUnit(), TEXT("unfrozen-definitions"));
		return Result;
	}
	if (FrozenDefinitions != Session->GetFrozenDefinitions())
	{
		FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, nullptr, Session->GetTranslationUnit(), TEXT("foreign-definitions"));
		return Result;
	}
	if (Options.PointerByteSize != sizeof(void*)
		|| Options.PointerByteSize != FrozenDefinitions->GetOptions().PointerByteSize
		|| Options.bFloatIsFloat64 != FrozenDefinitions->GetOptions().FloatIsFloat64)
	{
		FailEmission(Result, Session, asEByteCodeEmissionStatus::UnsupportedLowering, nullptr, Session->GetTranslationUnit(), TEXT("unsupported-target"));
		return Result;
	}
	if (Options.MaxFrameDWords == 0 || Options.MaxFunctions == 0)
	{
		asCScriptFunction* First = nullptr;
		for (const asCBodyFragment& Fragment : Session->GetBodyFragments())
		{
			First = FrozenDefinitions->FindFunction(Fragment.GetWorkItem().StableFunctionKey);
			if (First)
			{
				break;
			}
		}
		FailEmission(Result, Session, asEByteCodeEmissionStatus::ResourceLimit, First, Session->GetTranslationUnit(), TEXT("resource-budget"));
		return Result;
	}

	asUINT BodyCount = 0;
	for (const asCBodyFragment& Fragment : Session->GetBodyFragments())
	{
		if (Fragment.GetBody() && FrozenDefinitions->FindFunction(Fragment.GetWorkItem().StableFunctionKey))
		{
			++BodyCount;
		}
	}
	for (const asCGlobalProperty* Global : FrozenDefinitions->GetGlobals())
		if (FrozenDefinitions->GetGlobalInitializer(*Global)) ++BodyCount;
	if (BodyCount > Options.MaxFunctions)
	{
		FailEmission(Result, Session, asEByteCodeEmissionStatus::ResourceLimit, nullptr, Session->GetTranslationUnit(), TEXT("function-budget"));
		return Result;
	}

	asCByteCodeImageBuilder ImageBuilder;
	TMap<asSStableKey, asCScriptFunction*> FunctionsByKey;
	TMap<asSStableKey, asCObjectType*> TypesByKey;
	TMap<asSStableKey, asCTypeInfo*> TypeInfosByKey;
	for (asCScriptFunction* Candidate : FrozenDefinitions->GetFunctions())
	{
		if (Candidate && (Candidate->funcType == asFUNC_SCRIPT || Candidate->funcType == asFUNC_SYSTEM))
		{
			FunctionsByKey.Add(Candidate->GetStableKey(), Candidate);
		}
	}
	TArray<const asCDefinitions*> TypeSets;
	TypeSets.Add(FrozenDefinitions);
	for (asCDefinitions* SessionDep : Session->GetExternalDefinitionDependencies())
	{
		if (SessionDep && !TypeSets.Contains(SessionDep))
		{
			TypeSets.Add(SessionDep);
		}
	}
	for (int32 SetIndex = 0; SetIndex < TypeSets.Num(); ++SetIndex)
	{
		const asCDefinitions* TypeSet = TypeSets[SetIndex];
		if (!TypeSet)
		{
			continue;
		}
		for (asCTypeInfo* Type : TypeSet->GetTypes())
		{
			if (Type) TypeInfosByKey.Add(Type->GetStableKey(), Type);
			if (asCObjectType* Object = CastToObjectType(Type))
			{
				TypesByKey.Add(Object->GetStableKey(), Object);
			}
		}
		for (asCDefinitions* Dependency : TypeSet->GetDependencies())
		{
			if (Dependency && !TypeSets.Contains(Dependency))
			{
				TypeSets.Add(Dependency);
			}
		}
	}
	TMap<asSStableKey, asCGlobalProperty*> GlobalsByKey;
	for (asCGlobalProperty* Global : FrozenDefinitions->GetGlobalProperties())
	{
		if (Global)
		{
			GlobalsByKey.Add(Global->GetStableKey(), Global);
		}
	}

	bool bEmittedAny = false;
    TMap<asCScriptFunction*, TArray<asSSourceLocalVariable>> PendingSourceLocals;
	for (const asCBodyFragment& Fragment : Session->GetBodyFragments())
	{
		asCScriptFunction* Current = FunctionsByKey.FindRef(Fragment.GetWorkItem().StableFunctionKey);
		if (!Current)
		{
			continue;
		}
		const asCCompoundStmt* CurrentBody = Fragment.GetBody();
		if (!CurrentBody)
		{
			continue;
		}
		asUINT Slot = 0;
		const asEByteCodeImageStatus RequirementStatus = ImageBuilder.AddFunctionRequirement(*Current, Slot);
		if (RequirementStatus != asEByteCodeImageStatus::Succeeded)
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, Current, CurrentBody, FString::Printf(TEXT("function-requirement:%s:status=%d"), UTF8_TO_TCHAR(Current->GetName()), int32(RequirementStatus)));
			return Result;
		}
		const asUINT ParamSize = ParameterDwords(*Current);
		const asUINT FrameBudget = FMath::Max(Options.MaxFrameDWords, DefaultFrameDWords);
		if (ImageBuilder.BeginFunction(Current->GetStableKey(), Current->GetStableKey(), FrameBudget, ParamSize) != asEByteCodeImageStatus::Succeeded)
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::ResourceLimit, Current, CurrentBody, TEXT("begin-function"));
			return Result;
		}
		if (Options.bIncludeJITInstructions)
		{
			if (ImageBuilder.Emit(asBC_JitEntry, {}) != asEByteCodeImageStatus::Succeeded)
			{
				FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, Current, CurrentBody, TEXT("jit-entry"));
				return Result;
			}
		}
		asSByteCodeEmitFrame Frame;
		Frame.Builder = &ImageBuilder;
		Frame.Session = Session;
		Frame.Function = Current;
		Frame.MaxFrameDWords = Options.MaxFrameDWords;
		Frame.ParameterDwords = ParamSize;
		Frame.Functions = FunctionsByKey;
		Frame.Types = TypesByKey;
		Frame.TypeInfos = TypeInfosByKey;
		Frame.Globals = GlobalsByKey;
		const asCFunctionDecl* Declaration = Fragment.GetWorkItem().Function;
		Frame.bConstructor = Declaration && Declaration->GetFunctionKind() == asEFunctionKind::Constructor;
		if (!asEmitOwnedHandleParameters(Frame, Declaration))
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::UnsupportedLowering, Current, CurrentBody, TEXT("handle-parameters"));
			return Result;
		}
		if (Declaration != nullptr)
		{
			for (asCVarDecl* Param : Declaration->GetParameters())
			{
				if (const int32* Offset = Frame.Locals.Find(Param))
				{
					Frame.SourceLocals.Add({ Param, *Offset, 0, asUINT(-1) });
				}
			}
		}
		if (Frame.bConstructor)
		{
            if(!asEmitBeginValueConstruction(Frame))
            { FailEmission(Result,Session,asEByteCodeEmissionStatus::UnsupportedLowering,Current,Declaration,TEXT("value-construction-cursor")); return Result; }
            if(Frame.Function->objectType&&!asEmitInitializeValueTag(Frame,*Frame.Function->objectType,0))
            {
                FailEmission(Result,Session,asEByteCodeEmissionStatus::UnsupportedLowering,Current,Declaration,TEXT("value-type-tag"));
                return Result;
            }
			const asCRecordDecl* Record = Declaration->GetDeclContext()
				? dyn_cast<asCRecordDecl>(Declaration->GetDeclContext()->GetOwnerDecl()) : nullptr;

			if (Frame.Function->objectType && Frame.Function->objectType->derivedFrom
				&& (Frame.Function->objectType->derivedFrom->flags & asOBJ_SCRIPT_OBJECT)
				&& !asEmitCallDefaultConstructor(Frame, Frame.Function->objectType->derivedFrom, 0))
			{
				FailEmission(Result, Session, asEByteCodeEmissionStatus::UnsupportedLowering, Current, Declaration, TEXT("base-constructor"));
				return Result;
			}
			if (!asEmitMemberInitializers(Frame, Record))
			{
				FailEmission(Result, Session, asEByteCodeEmissionStatus::UnsupportedLowering, Current, Declaration, TEXT("member-initializers"));
				return Result;
			}
		}
		for (asCStmt* Stmt : CurrentBody->GetStatements())
		{
			if (!asEmitStmt(Frame, Stmt))
			{
				FailEmission(Result, Session, asEByteCodeEmissionStatus::UnsupportedLowering, Current, Stmt, Frame.FailureDetail.IsEmpty() ? FString::Printf(TEXT("unsupported-lowering:stmt=%d"), int32(Stmt->GetRawKind())) : Frame.FailureDetail);
				return Result;
			}
		}
		if (!asEmitDestroyLive(Frame) || !asEmitFinishConstructor(Frame))
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::UnsupportedLowering, Current, CurrentBody, TEXT("live-destroy"));
			return Result;
		}
		if (Frame.NextLocal > Options.MaxFrameDWords)
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::ResourceLimit, Current, CurrentBody, TEXT("frame-budget"));
			return Result;
		}
		asSByteCodeFrameDescriptor Measured;
		Measured.LocalDwords = Frame.NextLocal;
		Measured.ParameterDwords = ParamSize;
		Measured.ResultDwords = static_cast<asUINT>(FMath::Max(0, Current->returnType.GetSizeOnStackDWords()));
		Measured.ResultOffset = static_cast<int32>(Measured.ResultDwords);
		Measured.InitializedObjectSlots = Frame.ConstructedSlots;
		if (ImageBuilder.SetFrameDescriptor(Measured) != asEByteCodeImageStatus::Succeeded)
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, Current, CurrentBody, TEXT("frame-descriptor"));
			return Result;
		}
		asSByteCodeOperand Ret;
		Ret.Kind = asEByteCodeOperandKind::ImmediateS16;
		Ret.Immediate = static_cast<int64>(ParamSize);
		if (ImageBuilder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, Current, CurrentBody, TEXT("end-function"));
			return Result;
		}
        Frame.EndLocalScope(0);
        if (ImageBuilder.EndFunction() != asEByteCodeImageStatus::Succeeded)
        {
            FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, Current, CurrentBody, TEXT("end-function"));
            return Result;
        }
        TArray<asSSourceLocalVariable>& Locals = PendingSourceLocals.Add(Current);
        for (const auto& SourceLocal : Frame.SourceLocals)
        {
            asSSourceLocalVariable Local;
            Local.Name = TCHAR_TO_UTF8(*SourceLocal.Declaration->GetName());
            if (!ResolveSourceLocalType(Frame, SourceLocal.Declaration->GetResolvedQualType(), Local.Type))
            {
                FailEmission(Result, Session, asEByteCodeEmissionStatus::UnsupportedLowering, Current, SourceLocal.Declaration, TEXT("local-debug-type"));
                return Result;
            }
            Local.StackOffset = SourceLocal.Offset;
            Local.DeclarationInstruction = SourceLocal.Begin;
            Local.ScopeEndInstruction = SourceLocal.End;
            Local.OnHeap = Local.Type.IsObject() && !Local.Type.IsReference() && !Local.Type.IsObjectHandle()
                && Frame.PointerValueLocals.Contains(SourceLocal.Offset);
            Locals.Add(MoveTemp(Local));
        }
		bEmittedAny = true;
	}
	TMap<asSStableKey, const asCVarDecl*> GlobalDeclarations;
	TFunction<void(const asCDeclContext&)> CollectGlobals = [&](const asCDeclContext& Scope)
	{
		for (const asCDecl* Decl : Scope.GetDecls())
		{
			if (const auto* Variable = dyn_cast<asCVarDecl>(Decl)) GlobalDeclarations.Add(Variable->GetStableIdentity(), Variable);
			else if (const auto* Namespace = dyn_cast<asCNamespaceDecl>(Decl)) CollectGlobals(*Namespace);
		}
	};
	CollectGlobals(*Session->GetTranslationUnit());
	for (const asCGlobalProperty* Global : FrozenDefinitions->GetGlobals())
	{
		asCScriptFunction* Initializer = FrozenDefinitions->GetGlobalInitializer(*Global);
		if (!Initializer) continue;
		const asCVarDecl* Declaration = GlobalDeclarations.FindRef(Global->GetStableKey());
		asUINT Slot = 0;
		if (!Declaration || !Declaration->GetInitializer()
			|| ImageBuilder.AddFunctionRequirement(*Initializer, Slot) != asEByteCodeImageStatus::Succeeded
			|| ImageBuilder.BeginFunction(Initializer->GetStableKey(), Initializer->GetStableKey(), FMath::Max(Options.MaxFrameDWords, DefaultFrameDWords), 0) != asEByteCodeImageStatus::Succeeded)
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, Initializer, Declaration, TEXT("global-initializer-function"));
			return Result;
		}
		asSByteCodeEmitFrame Frame;
		Frame.Builder = &ImageBuilder; Frame.Session = Session; Frame.Function = Initializer;
		Frame.MaxFrameDWords = Options.MaxFrameDWords; Frame.Functions = FunctionsByKey;
		Frame.Types = TypesByKey; Frame.TypeInfos = TypeInfosByKey; Frame.Globals = GlobalsByKey;
		if (!asEmitGlobalInitializer(Frame, *Global, Declaration->GetInitializer()) || !asEmitDestroyLive(Frame))
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::UnsupportedLowering, Initializer, Declaration, TEXT("global-initializer-expression"));
			return Result;
		}
		asSByteCodeFrameDescriptor Measured;
		Measured.LocalDwords = Frame.NextLocal; Measured.InitializedObjectSlots = Frame.ConstructedSlots;
		asSByteCodeOperand Ret; Ret.Kind = asEByteCodeOperandKind::ImmediateS16; Ret.Immediate = 0;
		if (Frame.NextLocal > Options.MaxFrameDWords || ImageBuilder.SetFrameDescriptor(Measured) != asEByteCodeImageStatus::Succeeded
			|| ImageBuilder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded
			|| ImageBuilder.EndFunction() != asEByteCodeImageStatus::Succeeded)
		{
			FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, Initializer, Declaration, TEXT("global-initializer-frame"));
			return Result;
		}
		bEmittedAny = true;
	}
	if (!bEmittedAny)
	{
		Result.EmissionStatus = asEByteCodeEmissionStatus::Succeeded;
		return Result;
	}
	TUniquePtr<asCByteCodeImage> Image;
	if (ImageBuilder.Finish(Image) != asEByteCodeImageStatus::Succeeded)
	{
		FailEmission(Result, Session, asEByteCodeEmissionStatus::InvalidInput, nullptr, Session->GetTranslationUnit(), TEXT("finish-image"));
		return Result;
	}
    for (auto& Pair : PendingSourceLocals) Pair.Key->SetSourceLocalVariables(MoveTemp(Pair.Value));
	OutImage = MoveTemp(Image);
	Result.EmissionStatus = asEByteCodeEmissionStatus::Succeeded;
	return Result;
}

asSByteCodeEmissionResult asCByteCodeEmitter::Emit(
	const asCCompilationSession* Session,
	const asCDefinitions* FrozenDefinitions,
	const asSByteCodeEmissionOptions& Options)
{
	TUniquePtr<asCByteCodeImage> Unused;
	return asEmitByteCodeImage(Session, FrozenDefinitions, Options, Unused);
}

asSByteCodeEmissionResult asCByteCodeEmitter::Emit(asCBuilder& Builder)
{
	TUniquePtr<asCByteCodeImage> Image;
	asSByteCodeEmissionOptions EmissionOptions;
	EmissionOptions.bIncludeJITInstructions = Builder.ShouldIncludeJITInstructions();
	asSByteCodeEmissionResult Result = asEmitByteCodeImage(
		Builder.GetCompilationSession(),
		Builder.GetCompilationSession() ? Builder.GetCompilationSession()->GetFrozenDefinitions() : nullptr,
		EmissionOptions,
		Image);
	if (Result.EmissionStatus != asEByteCodeEmissionStatus::Succeeded) return Result;
	asCDefinitions* Set = Builder.GetDefinitions();
	if (!Set) return Result;
	if (const asCCompilationSession* Session = Builder.GetCompilationSession())
	{
		Session->AdoptBodyNativeTemplateDependencies(*Set);
	}
	if (!Image) return Result;
	if (Builder.ShouldOptimizeByteCode())
	{
		const asEByteCodeVerifyStatus OptVerifyStatus = asCByteCodeOptimizer::Optimize(
			*Image,
			asSByteCodeOptimizeOptions(),
			nullptr,
			Set);
		if (OptVerifyStatus != asEByteCodeVerifyStatus::Succeeded)
		{
			FailEmission(
				Result,
				Builder.GetCompilationSession(),
				asEByteCodeEmissionStatus::InvalidInput,
				nullptr,
				Builder.GetCompilationSession() ? Builder.GetCompilationSession()->GetTranslationUnit() : nullptr,
				TEXT("bytecode-optimize-verify-failed"));
			return Result;
		}
	}
	for (const asSByteCodeFunctionBody& Body : Image->GetFunctions())
	{
		asCScriptFunction* Function = Set->FindFunction(Body.FunctionKey);
		if (!Function) continue;
		TArray<asDWORD> Words;
		Words.Reserve(Body.Instructions.Num());
		for (const asSByteCodeInstruction& Instruction : Body.Instructions)
		{
			Words.Add(static_cast<asDWORD>(Instruction.Opcode));
		}
		Function->SetStableByteCode(MoveTemp(Words));
	}
	Set->AdoptEmittedByteCode(MoveTemp(Image));
	return Result;
}

asSByteCodeEmissionResult asCByteCodeEmitter::Emit(asCBuilder& Builder, asCScriptFunction& Function)
{
	(void)Function;
	asSByteCodeEmissionOptions EmissionOptions;
	EmissionOptions.bIncludeJITInstructions = Builder.ShouldIncludeJITInstructions();
	return Emit(Builder.GetCompilationSession(), Builder.GetDefinitions(), EmissionOptions);
}

END_AS_NAMESPACE
