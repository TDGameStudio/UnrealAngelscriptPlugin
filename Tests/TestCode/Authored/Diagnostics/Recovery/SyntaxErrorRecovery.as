/**
 * @version v1
 * @summary Hand-authored syntax error recovery corpus verifying bounded diagnostics without runaway cascades.
 * @topic Diagnostics
 * @topic DiagnosticsRecovery
 *
 * missing-local-semicolon-recovery
 * missing-return-semicolon-recovery
 * unclosed-paren-expression-recovery
 * unclosed-compound-brace-recovery
 * for-header-missing-close-paren
 */
/**
 * @begin missing-local-semicolon-recovery
 * @summary Missing semicolon after a local declaration emits AS3221 and recovers cleanly for subsequent statements.
 * @topic Diagnostics
 * @topic DiagnosticsRecovery
 * @topic AS3221
 */
int32 RecoverAfterMissingLocalSemicolon()
{
    int32 FirstValue = 12 // expected-error[AS3221] {{expected ';' after local declaration}}
    int32 SecondValue = 30;
    return FirstValue + SecondValue;
}
/** @end */
/**
 * @begin missing-return-semicolon-recovery
 * @summary Missing semicolon after a return statement emits AS3235 without poisoning the following function declaration.
 * @topic Diagnostics
 * @topic DiagnosticsRecovery
 * @topic AS3235
 */
int32 BrokenReturnHelper()
{
    return 42 // expected-error[AS3235] {{expected ';' after return}}
}

int32 HealthySiblingFunction(int32 Input)
{
    return Input + 1;
}
/** @end */
/**
 * @begin unclosed-paren-expression-recovery
 * @summary Missing closing parenthesis in a grouped expression emits AS3139 and recovers at statement boundary.
 * @topic Diagnostics
 * @topic DiagnosticsRecovery
 * @topic AS3139
 */
int32 RecoverFromUnclosedParen(int32 Left, int32 Right)
{
    int32 Sum = (Left + Right; // expected-error[AS3139] {{expected ')' after expression}}
    return Sum * 2;
}
/** @end */
/**
 * @begin unclosed-compound-brace-recovery
 * @summary Missing closing brace at the end of a compound block emits AS3241 without infinite recovery loops.
 * @topic Diagnostics
 * @topic DiagnosticsRecovery
 * @topic AS3241
 */
void UnclosedBlockBody(bool bEnabled)
{
    if (bEnabled)
    {
        int32 FlagCount = 1;
    // expected-error[AS3241] {{unterminated compound statement}}
}
/** @end */
/**
 * @begin for-header-missing-close-paren
 * @summary Missing closing parenthesis in a for-loop header emits AS3209 and recovers to parse the loop body.
 * @topic Diagnostics
 * @topic DiagnosticsRecovery
 * @topic AS3209
 */
int32 SumLoopWithBrokenHeader(int32 Limit)
{
    int32 Total = 0;
    for (int32 Index = 0; Index < Limit; ++Index // expected-error[AS3209] {{expected ')' after for header}}
    {
        Total += Index;
    }
    return Total;
}
/** @end */
