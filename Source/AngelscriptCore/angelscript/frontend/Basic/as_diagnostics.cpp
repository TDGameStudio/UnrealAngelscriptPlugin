/*
   Maintained Unreal AngelScript fork — structured frontend diagnostics.
*/

#include "frontend/Basic/as_diagnostics.h"

#include "Containers/StringConv.h"
#include "Misc/ScopeLock.h"

BEGIN_AS_NAMESPACE

namespace
	{
		const asSDiagnosticCatalogDescriptor Catalog[] = {
#define AS_DIAGNOSTIC(Name, ID, InStage, InCategory, InSeverity, InWarningGroup, InFormat) \
	{ ID, TEXT(#Name), asEDiagnosticStage::InStage, asEDiagnosticCategory::InCategory, \
		asEDiagnosticSeverity::InSeverity, asEDiagnosticWarningGroup::InWarningGroup, TEXT(InFormat) },
#include "frontend/Basic/as_diagnostic_catalog.def"
#undef AS_DIAGNOSTIC
		};

		bool IsRangeOwned(const asCSourceManager& Sources, const asCSourceRange& Range)
		{
			return Sources.IsValidRange(Range);
		}

		bool PrepareRecord(asCSourceManager& Sources, FStringView FragmentKey, asUINT& NextLocalSequence, asSDiagnosticRecord& Record)
		{
			if (Record.DiagnosticID == 0)
			{
				return false;
			}
			if (Record.bHasLocation)
			{
				if (!IsRangeOwned(Sources, Record.PrimaryRange))
				{
					return false;
				}
				for (const asCSourceRange& RelatedRange : Record.RelatedRanges)
				{
					if (!IsRangeOwned(Sources, RelatedRange))
					{
						return false;
					}
				}
				for (const asSDiagnosticFixIt& FixIt : Record.FixIts)
				{
					if (!IsRangeOwned(Sources, FixIt.Range))
					{
						return false;
					}
				}
				FStringView LogicalSourceKey;
				if (!Sources.TryGetLogicalSourceKey(Record.PrimaryRange.Begin.FileID, LogicalSourceKey))
				{
					return false;
				}
				Record.StableSourceKey = FString(LogicalSourceKey);
			}
			else if (Record.PrimaryRange.Begin.IsValid() || Record.PrimaryRange.End.IsValid())
			{
				if (!IsRangeOwned(Sources, Record.PrimaryRange))
				{
					return false;
				}
			}
			Record.StableFragmentKey = FString(FragmentKey);
			Record.LocalSequence = NextLocalSequence++;
			return true;
		}

		asEDiagnosticSeverity CatalogSeverity(asUINT ID, asEDiagnosticSeverity Fallback)
		{
			if (const asSDiagnosticCatalogDescriptor* Descriptor = asFindDiagnosticCatalog(ID))
			{
				return Descriptor->DefaultSeverity;
			}
			return Fallback;
		}

		asEDiagnosticWarningGroup CatalogWarningGroup(asUINT ID)
		{
			if (const asSDiagnosticCatalogDescriptor* Descriptor = asFindDiagnosticCatalog(ID))
			{
				return Descriptor->WarningGroup;
			}
			return asEDiagnosticWarningGroup::None;
		}

		asEDiagnosticPolicy ResolveDiagnosticPolicy(
			const asSDiagnosticOptions& Options,
			asUINT ID,
			asEDiagnosticWarningGroup Group)
		{
			if (const asEDiagnosticPolicy* PerId = Options.PerDiagnosticPolicy.Find(ID))
			{
				if (*PerId != asEDiagnosticPolicy::Default)
				{
					return *PerId;
				}
			}
			if (Group != asEDiagnosticWarningGroup::None)
			{
				if (const asEDiagnosticPolicy* PerGroup = Options.PerWarningGroupPolicy.Find(Group))
				{
					if (*PerGroup != asEDiagnosticPolicy::Default)
					{
						return *PerGroup;
					}
				}
			}
			return asEDiagnosticPolicy::Default;
		}

		bool IsWarningEnabled(const asSDiagnosticOptions& Options, asUINT ID, asEDiagnosticWarningGroup Group)
		{
			const asEDiagnosticPolicy Policy = ResolveDiagnosticPolicy(Options, ID, Group);
			if (Policy == asEDiagnosticPolicy::Ignored)
			{
				return false;
			}
			if (Policy == asEDiagnosticPolicy::Warning || Policy == asEDiagnosticPolicy::Error)
			{
				return true;
			}
			if (const bool* PerId = Options.PerDiagnosticEnabled.Find(ID))
			{
				return *PerId;
			}
			if (Group != asEDiagnosticWarningGroup::None)
			{
				if (const bool* PerGroup = Options.PerWarningGroupEnabled.Find(Group))
				{
					return *PerGroup;
				}
			}
			return Options.bEnableWarnings;
		}

		int32 CompareGroups(const asSDiagnosticGroup& Left, const asSDiagnosticGroup& Right)
		{
			const bool bLeftLocated = Left.Primary.bHasLocation;
			const bool bRightLocated = Right.Primary.bHasLocation;
			if (bLeftLocated != bRightLocated)
			{
				return bLeftLocated ? -1 : 1;
			}
			if (bLeftLocated)
			{
				const int32 SourceComparison = Left.Primary.StableSourceKey.Compare(
					Right.Primary.StableSourceKey,
					ESearchCase::CaseSensitive);
				if (SourceComparison != 0)
				{
					return SourceComparison;
				}
				if (Left.Primary.PrimaryRange.Begin.ByteOffset != Right.Primary.PrimaryRange.Begin.ByteOffset)
				{
					return Left.Primary.PrimaryRange.Begin.ByteOffset < Right.Primary.PrimaryRange.Begin.ByteOffset ? -1 : 1;
				}
				if (Left.Primary.PrimaryRange.End.ByteOffset != Right.Primary.PrimaryRange.End.ByteOffset)
				{
					return Left.Primary.PrimaryRange.End.ByteOffset < Right.Primary.PrimaryRange.End.ByteOffset ? -1 : 1;
				}
			}
			else
			{
				if (Left.Primary.DiagnosticID != Right.Primary.DiagnosticID)
				{
					return Left.Primary.DiagnosticID < Right.Primary.DiagnosticID ? -1 : 1;
				}
			}
			if (Left.Primary.Severity != Right.Primary.Severity)
			{
				return static_cast<uint8>(Left.Primary.Severity) < static_cast<uint8>(Right.Primary.Severity) ? -1 : 1;
			}
			if (Left.Primary.DiagnosticID != Right.Primary.DiagnosticID)
			{
				return Left.Primary.DiagnosticID < Right.Primary.DiagnosticID ? -1 : 1;
			}
			const int32 FragmentComparison = Left.Primary.StableFragmentKey.Compare(
				Right.Primary.StableFragmentKey,
				ESearchCase::CaseSensitive);
			if (FragmentComparison != 0)
			{
				return FragmentComparison;
			}
			if (Left.Primary.LocalSequence != Right.Primary.LocalSequence)
			{
				return Left.Primary.LocalSequence < Right.Primary.LocalSequence ? -1 : 1;
			}
			return 0;
		}
	}

	const asSDiagnosticCatalogDescriptor* asFindDiagnosticCatalog(asUINT ID)
	{
		for (const asSDiagnosticCatalogDescriptor& Entry : Catalog)
		{
			if (Entry.ID == ID)
			{
				return &Entry;
			}
		}
		return nullptr;
	}

	TConstArrayView<asSDiagnosticCatalogDescriptor> asGetDiagnosticCatalog()
	{
		return MakeArrayView(Catalog, UE_ARRAY_COUNT(Catalog));
	}

	const TCHAR* asFindDiagnosticAdvice(asUINT ID)
	{
		switch (ID)
		{
		/* Lexer 1001–1006 */
		case 1001:
			return TEXT("save the script file with valid UTF-8 encoding");
		case 1002:
			return TEXT("use ASCII letters, digits, and '_' for identifiers");
		case 1003:
			return TEXT("remove the embedded NUL (\\0) byte from the source file");
		case 1004:
			return TEXT("remove the unexpected character or check for smart quotes / stray punctuation");
		case 1005:
			return TEXT("close the string literal with a matching '\"' before the end of the line");
		case 1006:
			return TEXT("close the block comment with '*/'");

		/* Preprocessor 2001–2014 */
		case 2001:
			return TEXT("define this preprocessor flag in UAngelscriptSettings::PreprocessorFlags or check its spelling");
		case 2002:
			return TEXT("use a valid flag expression after '#if'/'#elif', e.g. '#if EDITOR' or '#if !RELEASE'");
		case 2003:
		case 2004:
		case 2005:
			return TEXT("ensure '#elif', '#else', and '#endif' are paired with an opening '#if'");
		case 2006:
		case 2007:
			return TEXT("place all '#elif' branches before the single '#else' branch");
		case 2008:
			return TEXT("add a matching '#endif' to close the conditional block");
		case 2009:
			return TEXT("AngelScript only supports '#if', '#elif', '#else', '#endif', and '#restrict'");
		case 2010:
		case 2011:
		case 2012:
		case 2013:
			return TEXT("use '#restrict usage <allow|disallow> <pattern>' with a valid policy and single pattern");
		case 2014:
			return TEXT("AngelScript does not use '#include'; types and functions are discovered across script modules");

		/* Parser / Declaration 3004–3246 */
		case 3004:
		case 3104:
			return TEXT("'asset' syntax was removed; reference assets via UPROPERTY() soft pointers or LoadObject");
		case 3005:
		case 3117:
			return TEXT("'import' syntax was removed; declarations are discovered automatically across script modules");
		case 3006:
		case 3124:
			return TEXT("check the function/delegate signature, parameter list, and return type");
		case 3007:
		case 3121:
			return TEXT("check the annotation syntax, e.g. 'UPROPERTY(EditAnywhere, BlueprintReadWrite)'");
		case 3008:
			return TEXT("replace this removed AngelScript syntax with the supported Unreal AngelScript equivalent");
		case 3101:
			return TEXT("remove annotations from the 'access' policy declaration");
		case 3102:
			return TEXT("separate arguments with ',' and close the argument list with ')'");
		case 3103:
			return TEXT("add parentheses to the annotation, e.g. 'UPROPERTY()' or 'UFUNCTION()'");
		case 3105:
			return TEXT("remove the trailing ',' before ')' in the argument list");
		case 3106:
			return TEXT("close the cast target type with '>', e.g. 'Cast<AMyActor>(Obj)'");
		case 3107:
		case 3108:
			return TEXT("provide the cast operand in parentheses, e.g. 'Cast<AMyActor>(Obj)'");
		case 3109:
			return TEXT("specify a target type inside angle brackets, e.g. 'Cast<AMyActor>(Obj)'");
		case 3110:
		case 3111:
			return TEXT("complete the ternary expression as 'condition ? trueExpr : falseExpr'");
		case 3112:
			return TEXT("provide a valid identifier name for the enum constant");
		case 3113:
			return TEXT("separate enum entries with ',' and close the enum body with '}'");
		case 3114:
			return TEXT("provide an integral constant expression after '=' in the enumerator");
		case 3115:
			return TEXT("remove the ': UnderlyingType' clause; Unreal AngelScript enums use uint8/int32 automatically");
		case 3116:
			return TEXT("simplify or split deeply nested expressions into intermediate local variables");
		case 3118:
		case 3119:
		case 3130:
			return TEXT("separate list initializer elements with ',' and close with '}'");
		case 3120:
			return TEXT("provide an identifier name for the local variable declaration");
		case 3122:
			return TEXT("specify a valid base class or interface name after ':'");
		case 3123:
			return TEXT("provide an expression on the right-hand side of the binary operator");
		case 3125:
			return TEXT("provide an expression after the assignment or compound-assignment operator");
		case 3126:
			return TEXT("write class defaults as 'default MemberName = Value;'");
		case 3127:
			return TEXT("use a compile-time constant expression here");
		case 3128:
		case 3129:
		case 3132:
			return TEXT("check the parenthesized argument list and ensure commas and ')' are balanced");
		case 3131:
			return TEXT("check the member name and argument list after '.'");
		case 3133:
			return TEXT("write type aliases as 'typedef ExistingType AliasName;'");
		case 3134:
			return TEXT("provide an identifier name for the class/struct member declaration");
		case 3135:
			return TEXT("provide an expression inside '[ ... ]' or check the operand before the operator");
		case 3136:
			return TEXT("provide an initializer expression after '='");
		case 3137:
			return TEXT("provide an operand expression after the unary operator");
		case 3138:
			return TEXT("remove the parameter name from the subscript '[index]' expression");
		case 3139:
			return TEXT("add a matching ')' to close the parenthesized expression");
		case 3140:
			return TEXT("provide an identifier after '::', e.g. 'Namespace::Symbol'");
		case 3141:
		case 3203:
		case 3204:
		case 3207:
		case 3221:
		case 3235:
		case 3236:
			return TEXT("add a trailing ';' to terminate this statement");
		case 3142:
			return TEXT("provide an index expression and close with ']'");
		case 3143:
			return TEXT("write access policies as 'access PolicyName = ...;'");
		case 3144:
			return TEXT("check the declaration syntax and ensure braces '{ ... }' and semicolons ';' are balanced");
		case 3145:
			return TEXT("write namespaces as 'namespace Name { ... }'");
		case 3146:
			return TEXT("write classes/structs as 'class Name : Base { ... }' or 'struct Name { ... }'");
		case 3201:
		case 3202:
		case 3239:
			return TEXT("wrap the block body in '{ ... }'");
		case 3205:
			return TEXT("add ':' after 'default' inside the switch statement");
		case 3206:
		case 3223:
			return TEXT("follow 'do { ... }' with 'while (condition);'");
		case 3208:
		case 3238:
			return TEXT("'case', 'default', and 'fallthrough' are only valid inside a 'switch' statement");
		case 3209:
		case 3210:
		case 3211:
		case 3212:
		case 3213:
		case 3219:
		case 3220:
			return TEXT("write the loop header as 'for (init; condition; step)'");
		case 3214:
		case 3215:
		case 3216:
		case 3217:
		case 3218:
			return TEXT("write the range loop as 'for (Type Item : Container)'");
		case 3222:
			return TEXT("write switch cases as 'case ConstantValue:'");
		case 3224:
		case 3229:
			return TEXT("enclose the condition in parentheses, e.g. 'if (cond)' or 'while (cond)'");
		case 3225:
			return TEXT("provide a valid return expression or 'return;' for void functions");
		case 3226:
			return TEXT("check statement syntax and ensure previous statements end with ';'");
		case 3227:
		case 3228:
			return TEXT("write switch statements as 'switch (Expr) { case V: ... break; default: ... }'");
		case 3230:
		case 3231:
		case 3232:
		case 3233:
		case 3234:
			return TEXT("provide a statement or '{ ... }' block as the control-flow body");
		case 3237:
			return TEXT("wrap local variable declarations inside a '{ ... }' block within the switch case");
		case 3240:
			return TEXT("add at least one 'case' or 'default' clause inside the 'switch' body");
		case 3241:
		case 3242:
			return TEXT("add a matching '}' to close the block");
		case 3243:
			return TEXT("apply UCLASS/USTRUCT/UENUM/UPROPERTY/UFUNCTION only to matching declarations");
		case 3244:
		case 3245:
			return TEXT("declare Unreal delegates/events with 'delegate void FMyDel(...);' or 'event void FMyEvent(...);'");
		case 3246:
			return TEXT("separate function parameters with ',' and close the list with ')'");

		/* Semantic 4003–4459, 6003 */
		case 4003:
			return TEXT("check identifier spelling, scope visibility, or ensure the symbol is declared/bound");
		case 4004:
			return TEXT("check the type spelling or ensure the owning module/binding is registered");
		case 4005:
			return TEXT("rename or remove the conflicting declaration in this scope");
		case 4006:
			return TEXT("add an explicit cast or match the expected target type");
		case 4008:
			return TEXT("pass the exact number of template/generic type arguments expected by this type");
		case 4201:
			return TEXT("remove the unused symbol or prefix it if intentionally unused");
		case 4203:
			return TEXT("end the switch case with 'break;', 'return;', or an explicit 'fallthrough;'");
		case 4204:
			return TEXT("replace the deprecated call with its recommended replacement API");
		case 4205:
			return TEXT("use the return value or explicitly assign/check it");
		case 4206:
			return TEXT("add the missing enum 'case' labels or a 'default:' branch to handle all values");
		case 4207:
			return TEXT("initialize the local variable at declaration (e.g. 'int Value = 0;')");
		case 4208:
			return TEXT("rename the inner variable to avoid shadowing the outer declaration");
		case 4401:
			return TEXT("ensure the divisor in the constant expression is non-zero");
		case 4402:
			return TEXT("use a non-negative shift count smaller than the integer bit width");
		case 4403:
			return TEXT("keep the enumerator value within the supported signed/unsigned integer range");
		case 4404:
			return TEXT("initialize enum entries with integral compile-time constant expressions");
		case 4405:
			return TEXT("define referenced enumerators earlier and remove circular dependencies");
		case 4406:
			return TEXT("break the circular base-class dependency between the types");
		case 4407:
			return TEXT("flatten the class inheritance hierarchy to stay within the depth limit");
		case 4408:
			return TEXT("remove the duplicate base class or interface from the inheritance list");
		case 4409:
			return TEXT("inherit only from a valid class or interface type");
		case 4410:
			return TEXT("AngelScript supports single class inheritance plus multiple interfaces");
		case 4411:
			return TEXT("interfaces can only inherit from other interfaces, not classes or structs");
		case 4412:
			return TEXT("remove the override or remove 'final' from the base method");
		case 4413:
			return TEXT("match the exact return type of the overridden base method");
		case 4414:
			return TEXT("check the method name, parameters, and 'const' qualifier against the base class, or remove 'override'");
		case 4415:
			return TEXT("remove the duplicate access policy declaration");
		case 4416:
		case 4417:
		case 4418:
			return TEXT("declare the access policy in the owning class before referencing it in 'access:'");
		case 4420:
		case 4421:
		case 4422:
		case 4423:
			return TEXT("ensure the expression type matches or implicitly converts to the target type");
		case 4424:
			return TEXT("verify the function name, argument count, and argument types against available overloads");
		case 4425:
			return TEXT("use a compile-time constant or supported default parameter expression");
		case 4426:
		case 4427:
		case 6003:
			return TEXT("adjust the member's access specifier (e.g. 'access = ...' or public) or use an accessor method");
		case 4428:
			return TEXT("pass arguments matching one of the overload signatures or add an explicit cast");
		case 4429:
			return TEXT("ensure the callee is a function, delegate, or callable object");
		case 4431:
			return TEXT("check that the operator supports both operand types or add an explicit cast");
		case 4432:
		case 4433:
			return TEXT("assign or increment a modifiable non-const variable or property");
		case 4434:
			return TEXT("use 'break' and 'continue' only inside loops (or 'break' inside 'switch')");
		case 4435:
			return TEXT("remove or change the duplicate 'case' value in this 'switch'");
		case 4436:
			return TEXT("keep only a single 'default:' clause per 'switch' statement");
		case 4437:
		case 4438:
			return TEXT("place 'fallthrough;' as the last statement of a non-final 'case' clause");
		case 4439:
			return TEXT("ensure the 'return' expression matches the function's return type");
		case 4440:
		case 4441:
			return TEXT("iterate over a container (e.g. TArray/TMap/TSet) with a compatible element variable type");
		case 4442:
			return TEXT("provide an explicit target type (e.g. local variable type or constructor) for this expression");
		case 4443:
			return TEXT("match the initializer list shape to the container's element/pair pattern");
		case 4444:
			return TEXT("add an explicit cast to disambiguate between the competing user-defined conversions");
		case 4445:
			return TEXT("call this defaults-only helper inside a 'default' statement on the class");
		case 4446:
			return TEXT("defer calling this unsafe function until BeginPlay or after construction completes");
		case 4455:
		case 4456:
		case 4457:
			return TEXT("specify an explicit type instead of 'auto' to break the circular initializer dependency");
		case 4458:
			return TEXT("match the function signature (return type, parameters, constness) expected by the delegate/interface");
		case 4459:
			return TEXT("copy the value instead of capturing a local stack reference in a delegate/callable payload");

		/* Backend / Bytecode 5101–5103 */
		case 5101:
		case 5102:
		case 5103:
			return TEXT("simplify the expression or report an internal compiler backend issue if the source is valid");

		/* Static Check 8001–8006 */
		case 8001:
			return TEXT("remove dead code after 'return'/'break'/'continue' or fix the control flow");
		case 8002:
			return TEXT("remove the stray ';' or add the intended statements inside '{ ... }'");
		case 8003:
			return TEXT("replace the constant boolean with a runtime condition or simplify the branch");
		case 8004:
			return TEXT("store 'Cast<T>(Obj)' in a local variable and check 'if (Ptr != nullptr)' before dereferencing");
		case 8005:
			return TEXT("pass large UE structs/containers by 'const T&' to avoid unnecessary copies");
		case 8006:
			return TEXT("cache the lookup in BeginPlay or throttle it instead of calling it every Tick");
		default:
			return nullptr;
		}
	}

	const TCHAR* asDiagnosticWarningGroupName(asEDiagnosticWarningGroup Group)
	{
		switch (Group)
		{
		case asEDiagnosticWarningGroup::Unused:
			return TEXT("unused");
		case asEDiagnosticWarningGroup::Deprecated:
			return TEXT("deprecated");
		case asEDiagnosticWarningGroup::Correctness:
			return TEXT("correctness");
		case asEDiagnosticWarningGroup::Performance:
			return TEXT("performance");
		case asEDiagnosticWarningGroup::Unreal:
			return TEXT("unreal");
		case asEDiagnosticWarningGroup::Style:
			return TEXT("style");
		case asEDiagnosticWarningGroup::None:
		default:
			return TEXT("");
		}
	}

	asUINT asDiagnosticIdFromSyntaxReason(FStringView Reason)
	{
#define AS_SYNTAX_DIAGNOSTIC(Name, ID, Key, Format) \
		if (Reason.Equals(TEXT(Key), ESearchCase::CaseSensitive)) { return ID; }
#include "frontend/Basic/as_diagnostic_syntax.def"
#undef AS_SYNTAX_DIAGNOSTIC
		return 0;
	}

	asUINT asDiagnosticIdFromSemanticReason(FStringView Reason)
	{
		if (Reason.StartsWith(TEXT("unresolved-reference")))
		{
			return static_cast<asUINT>(asEDiagnosticCatalogID::UnresolvedReference);
		}
		if (Reason.StartsWith(TEXT("unresolved-type"))
			|| Reason.StartsWith(TEXT("unresolved-return"))
			|| Reason.StartsWith(TEXT("unresolved-callable-return"))
			|| Reason.StartsWith(TEXT("unresolved-base")))
		{
			return static_cast<asUINT>(asEDiagnosticCatalogID::UnknownType);
		}
		if (Reason.StartsWith(TEXT("duplicate:")))
		{
			return static_cast<asUINT>(asEDiagnosticCatalogID::DuplicateDeclaration);
		}
		if (Reason.StartsWith(TEXT("generic-arity")))
		{
			return static_cast<asUINT>(asEDiagnosticCatalogID::GenericArity);
		}
		if (Reason.StartsWith(TEXT("invalid-qualifier")))
		{
			return static_cast<asUINT>(asEDiagnosticCatalogID::InvalidQualifier);
		}
		if (Reason.Equals(TEXT("implicit-case-fallthrough"), ESearchCase::CaseSensitive))
		{
			return static_cast<asUINT>(asEDiagnosticCatalogID::ImplicitCaseFallthrough);
		}
		if (Reason.Equals(TEXT("deprecated-function-call"), ESearchCase::CaseSensitive))
		{
			return static_cast<asUINT>(asEDiagnosticCatalogID::DeprecatedFunctionCall);
		}
		if (Reason.Equals(TEXT("nodiscard-call-result-unused"), ESearchCase::CaseSensitive))
		{
			return static_cast<asUINT>(asEDiagnosticCatalogID::NodiscardCallResultUnused);
		}
#define AS_SEMANTIC_DIAGNOSTIC(Name, ID, Key, Format) \
		if (Reason.Equals(TEXT(Key), ESearchCase::CaseSensitive) \
			|| Reason.StartsWith(TEXT(Key) TEXT(":"))) \
		{ \
			return ID; \
		}
#include "frontend/Basic/as_diagnostic_semantic.def"
#undef AS_SEMANTIC_DIAGNOSTIC
		return 0;
	}

asSDiagnosticArgument asSDiagnosticArgument::FromText(FStringView Value)
	{
		asSDiagnosticArgument Result;
		Result.Kind = asEDiagnosticArgumentKind::Text;
		Result.TextValue = FString(Value);
		return Result;
	}

	asSDiagnosticArgument asSDiagnosticArgument::FromSigned(int64 Value)
	{
		asSDiagnosticArgument Result;
		Result.Kind = asEDiagnosticArgumentKind::Signed;
		Result.SignedValue = Value;
		return Result;
	}

	asSDiagnosticArgument asSDiagnosticArgument::FromUnsigned(uint64 Value)
	{
		asSDiagnosticArgument Result;
		Result.Kind = asEDiagnosticArgumentKind::Unsigned;
		Result.UnsignedValue = Value;
		return Result;
	}

	asSDiagnosticArgument asSDiagnosticArgument::FromReal(double Value)
	{
		asSDiagnosticArgument Result;
		Result.Kind = asEDiagnosticArgumentKind::Real;
		Result.RealValue = Value;
		return Result;
	}

	asSDiagnosticArgument asSDiagnosticArgument::FromBoolean(bool Value)
	{
		asSDiagnosticArgument Result;
		Result.Kind = asEDiagnosticArgumentKind::Boolean;
		Result.BooleanValue = Value;
		return Result;
	}

	FString asSDiagnosticArgument::ToDisplayString() const
	{
		switch (Kind)
		{
		case asEDiagnosticArgumentKind::Text:
			return TextValue;
		case asEDiagnosticArgumentKind::Signed:
			return FString::Printf(TEXT("%lld"), static_cast<long long>(SignedValue));
		case asEDiagnosticArgumentKind::Unsigned:
			return FString::Printf(TEXT("%llu"), static_cast<unsigned long long>(UnsignedValue));
		case asEDiagnosticArgumentKind::Real:
			return FString::SanitizeFloat(RealValue);
		case asEDiagnosticArgumentKind::Boolean:
			return BooleanValue ? TEXT("true") : TEXT("false");
		default:
			return FString();
		}
	}

	asSDiagnosticFixIt asSDiagnosticFixIt::FromText(
		const asCSourceRange& InRange,
		FStringView ReplacementText)
	{
		asSDiagnosticFixIt Result;
		Result.Range = InRange;
		const FTCHARToUTF8 Converted(ReplacementText.GetData(), ReplacementText.Len());
		Result.ReplacementUtf8.Append(
			reinterpret_cast<const uint8*>(Converted.Get()),
			Converted.Length());
		return Result;
	}

	void asCCollectingDiagnosticConsumer::HandleDiagnostics(
		TConstArrayView<asSDiagnosticRecord> OrderedRecords)
	{
		Records.Reset();
		Records.Append(OrderedRecords.GetData(), OrderedRecords.Num());
	}

	asCDiagnostic::asCDiagnostic(
		TSharedPtr<FTarget, ESPMode::ThreadSafe> InTarget,
		asSDiagnosticRecord InPending)
		: Target(MoveTemp(InTarget))
		, Pending(MoveTemp(InPending))
		, bCommit(Target.IsValid() && Target->Fragment != nullptr)
	{
	}

	asCDiagnostic::asCDiagnostic(asCDiagnostic&& Other) noexcept
		: Target(MoveTemp(Other.Target))
		, Pending(MoveTemp(Other.Pending))
		, Notes(MoveTemp(Other.Notes))
		, Fixes(MoveTemp(Other.Fixes))
		, bCommit(Other.bCommit)
	{
		Other.bCommit = false;
	}

	asCDiagnostic::~asCDiagnostic()
	{
		if (!bCommit || !Target.IsValid() || Target->Fragment == nullptr)
		{
			return;
		}
		asSDiagnosticGroup Group;
		Group.Primary = MoveTemp(Pending);
		Group.Notes = MoveTemp(Notes);
		Group.Fixes = MoveTemp(Fixes);
		Target->Fragment->ReportGroup(MoveTemp(Group));
	}

	asCDiagnostic& asCDiagnostic::operator<<(FStringView Value)
	{
		if (bCommit)
		{
			Pending.Arguments.Add(asSDiagnosticArgument::FromText(Value));
		}
		return *this;
	}

	asCDiagnostic& asCDiagnostic::operator<<(int64 Value)
	{
		if (bCommit)
		{
			Pending.Arguments.Add(asSDiagnosticArgument::FromSigned(Value));
		}
		return *this;
	}

	asCDiagnostic& asCDiagnostic::operator<<(bool Value)
	{
		if (bCommit)
		{
			Pending.Arguments.Add(asSDiagnosticArgument::FromBoolean(Value));
		}
		return *this;
	}

	asCDiagnostic& asCDiagnostic::operator<<(const asSDiagnosticArgument& Value)
	{
		if (bCommit)
		{
			Pending.Arguments.Add(Value);
		}
		return *this;
	}

	asCDiagnostic& asCDiagnostic::operator<<(const asSDiagnosticFixIt& Value)
	{
		if (bCommit)
		{
			Pending.FixIts.Add(Value);
		}
		return *this;
	}

	asCDiagnostic& asCDiagnostic::operator<<(const asCSourceRange& RelatedRange)
	{
		if (bCommit)
		{
			Pending.RelatedRanges.Add(RelatedRange);
		}
		return *this;
	}

	asCDiagnostic& asCDiagnostic::operator<<(const asSDiagnosticRecord& Note)
	{
		if (bCommit)
		{
			Notes.Add(Note);
		}
		return *this;
	}

	asCDiagnostic& asCDiagnostic::operator<<(const asSDiagnosticFixAlternative& Fix)
	{
		if (bCommit)
		{
			Fixes.Add(Fix);
		}
		return *this;
	}

	asCDiagnosticFragment::asCDiagnosticFragment(
		asCSourceManager InSources,
		FStringView InStableFragmentKey)
		: Sources(MoveTemp(InSources))
		, StableFragmentKey(InStableFragmentKey)
		, Target(MakeShared<asCDiagnostic::FTarget, ESPMode::ThreadSafe>())
	{
		Target->Fragment = this;
	}

	asCDiagnosticFragment::asCDiagnosticFragment(asCDiagnosticFragment&& Other) noexcept
		: Sources(MoveTemp(Other.Sources))
		, StableFragmentKey(MoveTemp(Other.StableFragmentKey))
		, NextLocalSequence(Other.NextLocalSequence)
		, Groups(MoveTemp(Other.Groups))
		, Target(MoveTemp(Other.Target))
	{
		if (Target.IsValid())
		{
			Target->Fragment = this;
		}
		Other.NextLocalSequence = 0;
		Other.DetachTarget();
	}

	asCDiagnosticFragment& asCDiagnosticFragment::operator=(asCDiagnosticFragment&& Other) noexcept
	{
		if (this != &Other)
		{
			DetachTarget();
			Sources = MoveTemp(Other.Sources);
			StableFragmentKey = MoveTemp(Other.StableFragmentKey);
			NextLocalSequence = Other.NextLocalSequence;
			Groups = MoveTemp(Other.Groups);
			Target = MoveTemp(Other.Target);
			if (Target.IsValid())
			{
				Target->Fragment = this;
			}
			Other.NextLocalSequence = 0;
			Other.DetachTarget();
		}
		return *this;
	}

	asCDiagnosticFragment::~asCDiagnosticFragment()
	{
		DetachTarget();
	}

	void asCDiagnosticFragment::DetachTarget()
	{
		if (Target.IsValid())
		{
			Target->Fragment = nullptr;
		}
	}

	asCDiagnostic asCDiagnosticFragment::Diag(const asCSourceRange& Range, asUINT ID)
	{
		if (!Target.IsValid() || Target->Fragment == nullptr || StableFragmentKey.IsEmpty() || ID == 0)
		{
			return asCDiagnostic();
		}

		asSDiagnosticRecord Record;
		Record.DiagnosticID = ID;
		Record.Severity = CatalogSeverity(ID, asEDiagnosticSeverity::Error);
		Record.PrimaryRange = Range;
		Record.bHasLocation = true;
		return asCDiagnostic(Target, MoveTemp(Record));
	}

	asCDiagnostic asCDiagnosticFragment::DiagUnlocated(asUINT ID)
	{
		if (!Target.IsValid() || Target->Fragment == nullptr || StableFragmentKey.IsEmpty() || ID == 0)
		{
			return asCDiagnostic();
		}

		asSDiagnosticRecord Record;
		Record.DiagnosticID = ID;
		Record.Severity = CatalogSeverity(ID, asEDiagnosticSeverity::Error);
		Record.bHasLocation = false;
		return asCDiagnostic(Target, MoveTemp(Record));
	}

	bool asCDiagnosticFragment::Report(asSDiagnosticRecord Record)
	{
		asSDiagnosticGroup Group;
		Group.Primary = MoveTemp(Record);
		return ReportGroup(MoveTemp(Group));
	}

	bool asCDiagnosticFragment::ReportGroup(asSDiagnosticGroup Group)
	{
		if (StableFragmentKey.IsEmpty())
		{
			return false;
		}
		if (!PrepareRecord(Sources, StableFragmentKey, NextLocalSequence, Group.Primary))
		{
			return false;
		}
		for (asSDiagnosticRecord& Note : Group.Notes)
		{
			Note.Severity = asEDiagnosticSeverity::Note;
			if (!PrepareRecord(Sources, StableFragmentKey, NextLocalSequence, Note))
			{
				return false;
			}
		}
		for (asSDiagnosticFixAlternative& Fix : Group.Fixes)
		{
			for (const asSDiagnosticFixIt& Edit : Fix.Edits)
			{
				if (Group.Primary.bHasLocation && !IsRangeOwned(Sources, Edit.Range))
				{
					return false;
				}
			}
		}
		Groups.Add(MoveTemp(Group));
		return true;
	}

	asCDiagnosticsEngine::asCDiagnosticsEngine(
		const asCSourceManager& SourceManager,
		asSDiagnosticOptions InOptions)
		: Sources(SourceManager)
		, Options(MoveTemp(InOptions))
	{
	}

	asCDiagnosticFragment asCDiagnosticsEngine::CreateFragment(FStringView StableFragmentKey) const
	{
		return asCDiagnosticFragment(Sources, StableFragmentKey);
	}

	bool asCDiagnosticsEngine::Submit(asCDiagnosticFragment&& Fragment)
	{
		if (Fragment.GetSnapshotID() != Sources.GetSnapshotID())
		{
			return false;
		}

		FScopeLock Lock(&RecordsLock);
		for (asSDiagnosticGroup& Group : Fragment.Groups)
		{
			Groups.Add(MoveTemp(Group));
		}
		Fragment.Groups.Reset();
		Fragment.DetachTarget();
		return true;
	}

	void asIDiagnosticConsumer::HandleDiagnosticResult(const asCDiagnosticResult& Result)
	{
		TArray<asSDiagnosticRecord> OrderedRecords;
		for (const asSDiagnosticGroup& Group : Result.GetVisibleGroups())
		{
			OrderedRecords.Add(Group.Primary);
		}
		HandleDiagnostics(OrderedRecords);
	}

	void asCChainedDiagnosticConsumer::AddConsumer(asIDiagnosticConsumer* Consumer)
	{
		if (Consumer != nullptr && !Consumers.Contains(Consumer))
		{
			Consumers.Add(Consumer);
		}
	}

	void asCChainedDiagnosticConsumer::HandleDiagnosticResult(const asCDiagnosticResult& Result)
	{
		for (asIDiagnosticConsumer* Consumer : Consumers)
		{
			if (Consumer != nullptr)
			{
				Consumer->HandleDiagnosticResult(Result);
			}
		}
	}

	void asCDiagnosticsEngine::EmitTo(asIDiagnosticConsumer& Consumer) const
	{
		const TSharedRef<const asCDiagnosticResult, ESPMode::ThreadSafe> Result = CaptureResult();
		Consumer.HandleDiagnosticResult(*Result);
	}

	asUINT asCDiagnosticsEngine::GetPendingCount() const
	{
		FScopeLock Lock(&RecordsLock);
		return static_cast<asUINT>(Groups.Num());
	}

	bool asCDiagnosticsEngine::HasLanguageFailure() const
	{
		return CaptureResult()->HasLanguageFailure();
	}

	TSharedRef<const asCDiagnosticResult, ESPMode::ThreadSafe> asCDiagnosticsEngine::CaptureResult() const
	{
		TArray<asSDiagnosticGroup> Snapshot;
		{
			FScopeLock Lock(&RecordsLock);
			Snapshot = Groups;
		}
		Snapshot.Sort([](const asSDiagnosticGroup& Left, const asSDiagnosticGroup& Right)
		{
			return CompareGroups(Left, Right) < 0;
		});

		TSharedRef<asCDiagnosticResult, ESPMode::ThreadSafe> Result =
			MakeShared<asCDiagnosticResult, ESPMode::ThreadSafe>();
		Result->Sources = Sources;
		Result->Options = Options;

		int32 RetainedErrors = 0;
		for (asSDiagnosticGroup& Group : Snapshot)
		{
			const asEDiagnosticSeverity DefaultSeverity = CatalogSeverity(
				Group.Primary.DiagnosticID,
				Group.Primary.Severity);
			const asEDiagnosticWarningGroup WarningGroup = CatalogWarningGroup(Group.Primary.DiagnosticID);
			const asEDiagnosticPolicy Policy = ResolveDiagnosticPolicy(Options, Group.Primary.DiagnosticID, WarningGroup);
			const bool bIsWarning = DefaultSeverity == asEDiagnosticSeverity::Warning
				|| Group.Primary.Severity == asEDiagnosticSeverity::Warning;
			const bool bEnabledWarning = bIsWarning && IsWarningEnabled(Options, Group.Primary.DiagnosticID, WarningGroup);
			const bool bLanguageError = !bIsWarning && Group.Primary.Severity == asEDiagnosticSeverity::Error;

			if (bIsWarning && !bEnabledWarning)
			{
				continue;
			}
			if (bIsWarning && (Options.bWarningsAsErrors || Policy == asEDiagnosticPolicy::Error))
			{
				Result->bWarningPolicyFailure = true;
				Group.Primary.Severity = asEDiagnosticSeverity::Error;
			}
			if (bLanguageError)
			{
				Result->bLanguageFailure = true;
			}

			const bool bEffectiveError = Group.Primary.Severity == asEDiagnosticSeverity::Error;
			if (bEffectiveError && Options.ErrorReportLimit > 0 && RetainedErrors >= Options.ErrorReportLimit)
			{
				Result->bTruncated = true;
				continue;
			}
			if (bEffectiveError)
			{
				++RetainedErrors;
			}
			Result->Groups.Add(MoveTemp(Group));
		}

		if (!Options.bSuppressDisplay)
		{
			Result->VisibleGroups = Result->Groups;
		}
		return Result;
	}

END_AS_NAMESPACE

