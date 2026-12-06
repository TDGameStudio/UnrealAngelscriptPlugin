/**
 * @version v1
 * @summary Hand-authored Fix-It pairs linking initial diagnostic versions to @parent FixItGolden target versions.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 *
 * large-transform-param
 * large-transform-param-after
 * large-string-param
 * large-string-param-after
 * missing-return-semicolon
 * missing-return-semicolon-after
 * implicit-fallthrough-fix
 * implicit-fallthrough-fix-after
 */
/**
 * @begin large-transform-param
 * @summary Initial version passing FTransform by value triggers AS8005 with a const-reference Fix-It.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 * @topic AS8005
 */
// default-no-diagnostics
float ExtractOriginZ(FTransform WorldTransform) // static-warning[AS8005] {{is passed by value; consider 'const FTransform&'}}
{
    return WorldTransform.GetLocation().Z;
}
/** @end */
/**
 * @begin large-transform-param-after
 * @parent large-transform-param
 * @summary Golden post-Fix-It version passing FTransform by const reference compiles with no diagnostics.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 * @topic FixItGolden
 */
// expected-no-diagnostics
float ExtractOriginZ(const FTransform& WorldTransform)
{
    return WorldTransform.GetLocation().Z;
}
/** @end */
/**
 * @begin large-string-param
 * @summary Initial version passing FString by value triggers AS8005 with a const-reference Fix-It.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 * @topic AS8005
 */
// default-no-diagnostics
bool IsNonEmptyLabel(FString DisplayLabel) // static-warning[AS8005] {{is passed by value; consider 'const FString&'}}
{
    return !DisplayLabel.IsEmpty();
}
/** @end */
/**
 * @begin large-string-param-after
 * @parent large-string-param
 * @summary Golden post-Fix-It version passing FString by const reference compiles with no diagnostics.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 * @topic FixItGolden
 */
// expected-no-diagnostics
bool IsNonEmptyLabel(const FString& DisplayLabel)
{
    return !DisplayLabel.IsEmpty();
}
/** @end */
/**
 * @begin missing-return-semicolon
 * @summary Initial broken version missing a semicolon after return triggers AS3235.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 * @topic AS3235
 */
int32 ComputeBaseArmor(int32 Tier)
{
    return Tier * 15 // expected-error[AS3235] {{expected ';' after return}}
}
/** @end */
/**
 * @begin missing-return-semicolon-after
 * @parent missing-return-semicolon
 * @summary Golden post-Fix-It version with the semicolon restored compiles with no diagnostics.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 * @topic FixItGolden
 */
// expected-no-diagnostics
int32 ComputeBaseArmor(int32 Tier)
{
    return Tier * 15;
}
/** @end */
/**
 * @begin implicit-fallthrough-fix
 * @summary Initial version with implicit switch case fallthrough triggers AS4203.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 * @topic AS4203
 */
int32 ResolveAlertLevel(int32 Code)
{
    int32 Level = 0;
    switch (Code)
    {
        case 1:
            Level = 2; // expected-warning[AS4203] {{implicit case fallthrough}}
        case 2:
            Level = 4;
            break;
        default:
            Level = 1;
            break;
    }
    return Level;
}
/** @end */
/**
 * @begin implicit-fallthrough-fix-after
 * @parent implicit-fallthrough-fix
 * @summary Golden post-Fix-It version with explicit break compiles with no diagnostics.
 * @topic Diagnostics
 * @topic DiagnosticsFixIts
 * @topic FixItGolden
 */
// expected-no-diagnostics
int32 ResolveAlertLevel(int32 Code)
{
    int32 Level = 0;
    switch (Code)
    {
        case 1:
            Level = 2;
            break;
        case 2:
            Level = 4;
            break;
        default:
            Level = 1;
            break;
    }
    return Level;
}
/** @end */
