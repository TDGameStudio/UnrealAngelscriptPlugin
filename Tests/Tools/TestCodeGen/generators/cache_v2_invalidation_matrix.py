"""Offline generator for CacheV2InvalidationMatrix (G4, GeneratedUE).

Emits `@parent` version trees exercising CacheV2 semantic-diff & function-level reuse:
- Whitespace/comment-only edits (100% cache hit, zero invalidation)
- Single-function body edit (function-level selective recompile; sibling functions reused)
- Signature/constant/struct layout edit (dependent invalidation)
"""

from __future__ import annotations

from .common import ThemeOutput, VersionNode, VersionTreeFile


def _build_cache_v2_trees() -> list[VersionTreeFile]:
    base_src = """\
USTRUCT()
struct FGenCachePayload
{
\tUPROPERTY()
\tint32 Seed = 10;
}

int32 CacheFnA(const FGenCachePayload& P) { return P.Seed + 1; }
int32 CacheFnB(const FGenCachePayload& P) { return P.Seed + 2; }
int32 CacheFnC(const FGenCachePayload& P) { return CacheFnA(P) + CacheFnB(P); }"""

    nodes = (
        VersionNode("base", "Baseline 3-function CacheV2 module.", base_src, parent=None, extra_topics=("CacheV2_Baseline",)),
        VersionNode("v1-comment-hit", "Comment/whitespace edit: full CacheV2 semantic hit.", base_src + "\n// comment-only edit", parent="base", extra_topics=("CacheV2_FullHit",)),
        VersionNode("v1-fn-b-body-edit", "Body edit in CacheFnB only: CacheFnA reused.", base_src.replace("return P.Seed + 2;", "return P.Seed * 3;"), parent="base", extra_topics=("CacheV2_FunctionReuse",)),
        VersionNode("v1-struct-layout-break", "USTRUCT layout edit invalidates all consumers.", base_src.replace("int32 Seed = 10;", "int32 Seed = 10;\n\n\tUPROPERTY()\n\tint32 Extra = 5;"), parent="base", extra_topics=("CacheV2_FullInvalidate",)),
        VersionNode("v2-fn-a-after-b", "Chained body edit on CacheFnA after CacheFnB edit.", base_src.replace("return P.Seed + 2;", "return P.Seed * 3;").replace("return P.Seed + 1;", "return P.Seed + 10;"), parent="v1-fn-b-body-edit", extra_topics=("CacheV2_FunctionReuse", "Chained")),
    )
    return [
        VersionTreeFile(
            filename="SemanticDiffReuse.as",
            summary="CacheV2 @parent semantic-diff, function-level reuse, and layout invalidation tree.",
            nodes=nodes,
            kind_topic="GeneratedCacheV2",
            extra_topics=("CacheV2",),
        )
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="CacheV2InvalidationMatrix",
        summary="CacheV2 semantic-diff hit, selective function reuse, and structural invalidation @parent trees.",
        version_trees=_build_cache_v2_trees(),
        domain_topic="GeneratedUE",
    )
