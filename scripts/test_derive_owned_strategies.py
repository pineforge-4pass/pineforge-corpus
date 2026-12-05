"""Tests for scripts/derive_owned_strategies.py (pytest; stdlib and pytest only).

Run from the corpus root:

    PINEFORGE_ENGINE_DIR=/path/to/pineforge-engine \
        python3 -m pytest scripts/test_derive_owned_strategies.py

Four tests build a small corpus and a stand-in engine verifier in a temporary
directory. The golden test re-derives this repository's committed
owned_strategies.json from this tree. It needs PINEFORGE_ENGINE_DIR (an engine
checkout whose scripts/verify_corpus.py grades the owned strategies) and the
real 1m feed in data/ (git lfs pull), and it fails, never skips, without them.
"""

import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parent.parent
TOOL = REPO / "scripts" / "derive_owned_strategies.py"
FEED = "data/ohlcv_ETH-USDT-USDT_1m.csv"

# The tiers the verifier's headline counts, in its order.
TIER_ORDER = ("excellent", "strong", "moderate", "weak", "minimal",
              "anomaly", "engine_only", "missing")

# artifacts key -> the committed file it digests, in validation/<corpus_id>/.
ARTIFACT_FILES = {
    "engine_trade_tape_sha256": "engine_trades.csv",
    "generated_cpp_sha256": "generated.cpp",
    "inputs_sha256": "inputs.json",
    "readme_sha256": "README.md",
    "source_sha256": "strategy.pine",
    "tradingview_trade_export_sha256": "tv_trades.csv",
}

OWNED = ("alpha-owned-01", "bravo-owned-02")
STRATEGIES = OWNED + ("charlie-base-01",)

FEED_BYTES = (
    b"timestamp,open,high,low,close,volume\n"
    b"1743465600000,1820.5,1821.0,1819.75,1820.25,12.5\n"
    b"1743465660000,1820.25,1822.0,1820.0,1821.5,8.25\n"
)

LFS_POINTER = (
    b"version https://git-lfs.github.com/spec/v1\n"
    + b"oid sha256:" + b"ab" * 32 + b"\n"
    + b"size 176093499\n"
)

OWNERSHIP = {"holder": "PineForge", "license": "Apache-2.0", "origin": "clean-room-original"}

# The starting file holds the curated fields only. The entries are not in
# corpus_id order on purpose: the tool keeps their order.
CURATED = {
    "coverage": {
        "qualification": "Measured only for the declared feature tags in these 2 owned strategies.",
    },
    "entries": [
        {
            "batch": 2,
            "category": "momentum",
            "corpus_id": "bravo-owned-02",
            "features": ["order.limit_entry", "sizing.cash", "cost.commission_percent"],
            "owned_expansion": 1,
            "ownership": OWNERSHIP,
            "unique_marginal_features": ["order.limit_entry", "sizing.cash"],
        },
        {
            "batch": 1,
            "category": "momentum",
            "corpus_id": "alpha-owned-01",
            "features": ["sizing.cash", "order.market_entry"],
            "owned_expansion": 2,
            "ownership": OWNERSHIP,
            "unique_marginal_features": ["sizing.cash", "order.market_entry"],
        },
    ],
    "public_admission_policy": "Owned clean-room sources with an Excellent verifier result.",
    "public_boundary": {
        "baseline_artifacts_preserved": True,
        "third_party_strategy_sources_included": 0,
    },
    "schema_version": "pineforge-owned-corpus-manifest-v1",
    "validation_authority": "native PineForge Corpus verifier",
}

# What the stand-in analyze_strategy returns for each owned strategy. Every
# recorded count differs, and the neighbouring fields the manifest must not
# read (tv_count, eng_count, gating_matched_count, coverage_tv_count) hold
# decoy values.
STUB_RESULTS = {
    "alpha-owned-01": {
        "label": "strong", "tier": "strong", "profile": "production", "coverage": 0.925,
        "tv_raw_count": 40, "eng_raw_count": 41, "tv_gate_count": 38, "eng_gate_count": 39,
        "matched_count": 37,
        "tv_count": 90, "eng_count": 91, "gating_matched_count": 92, "coverage_tv_count": 93,
    },
    "bravo-owned-02": {
        "label": "excellent", "tier": "excellent", "profile": "strict", "coverage": 1.0,
        "tv_raw_count": 25, "eng_raw_count": 26, "tv_gate_count": 27, "eng_gate_count": 28,
        "matched_count": 24,
        "tv_count": 80, "eng_count": 81, "gating_matched_count": 82, "coverage_tv_count": 83,
    },
}

# native_validation as the manifest must record STUB_RESULTS.
EXPECTED_NATIVE_VALIDATION = {
    "alpha-owned-01": {
        "coverage": 0.925, "engine_raw_count": 41, "gated_engine_count": 39,
        "gated_tv_count": 38, "matched_count": 37, "profile": "production",
        "tier": "strong", "tv_raw_count": 40,
    },
    "bravo-owned-02": {
        "coverage": 1.0, "engine_raw_count": 26, "gated_engine_count": 28,
        "gated_tv_count": 27, "matched_count": 24, "profile": "strict",
        "tier": "excellent", "tv_raw_count": 25,
    },
}

HEADLINE = ("Verified 3 strategies — excellent=1, strong=1, moderate=0, weak=0, "
            "minimal=0, anomaly=1, engine_only=0, missing=0")

FACTS = {
    "engine_commit": "e0" * 20,
    "codegen_commit": "c0" * 20,
    "command": "BUILD_DIR=build-corpus-parity JOBS=4 bash scripts/check_corpus_parity.sh",
    "completed_utc_date": "2026-12-01",
    "corpus_base_commit": "b0" * 20,
    "ok": 3,
    "failed": 0,
    "report_self_tests_passed": 3,
    "headline": HEADLINE,
}

STUB_VERIFIER = '''\
"""Stand-in for the engine's scripts/verify_corpus.py with fixed results."""
import json
from pathlib import Path
from types import SimpleNamespace

from parity_paths import resolve_paths  # noqa: F401  # the real verifier imports it too

HERE = Path(__file__).resolve().parent
RESULTS = json.loads((HERE / "stub_results.json").read_text(encoding="utf-8"))


def analyze_strategy(strategy_dir):
    assert isinstance(strategy_dir, Path) and strategy_dir.is_absolute(), strategy_dir
    assert strategy_dir.parent.name == "validation" and strategy_dir.is_dir(), strategy_dir
    with (HERE / "calls.txt").open("a", encoding="utf-8") as calls:
        calls.write(strategy_dir.name + "\\n")
    return SimpleNamespace(**RESULTS[strategy_dir.name])
'''

STUB_PARITY_PATHS = '''\
"""Stand-in for the engine's scripts/parity_paths.py."""


def resolve_paths(**kwargs):
    raise AssertionError("the derive tool must not resolve verifier paths")
'''


def render(document):
    """The committed file's format: sorted keys, two-space indent, final newline."""
    return (json.dumps(document, indent=2, sort_keys=True) + "\n").encode("utf-8")


def build_corpus(root, feed=FEED_BYTES):
    corpus = root / "corpus"
    validation = corpus / "validation"
    for corpus_id in STRATEGIES:
        directory = validation / corpus_id
        directory.mkdir(parents=True)
        for name in ARTIFACT_FILES.values():
            (directory / name).write_bytes(f"{corpus_id} {name}\n".encode("utf-8"))
    # Neither of these is a strategy directory by the verifier's discovery rule.
    (validation / "NOTES.txt").write_bytes(b"not a strategy directory\n")
    (validation / "symbol-specified").mkdir()
    (corpus / "data").mkdir()
    (corpus / FEED).write_bytes(feed)
    (corpus / "owned_strategies.json").write_bytes(render(CURATED))
    return corpus


def build_engine(root):
    scripts = root / "engine" / "scripts"
    scripts.mkdir(parents=True)
    (scripts / "verify_corpus.py").write_text(STUB_VERIFIER, encoding="utf-8")
    (scripts / "parity_paths.py").write_text(STUB_PARITY_PATHS, encoding="utf-8")
    (scripts / "stub_results.json").write_text(json.dumps(STUB_RESULTS), encoding="utf-8")
    return root / "engine"


def write_facts(root, **changes):
    path = root / "facts.json"
    path.write_text(json.dumps(dict(FACTS, **changes), indent=2), encoding="utf-8")
    return path


def snapshot(corpus):
    """Every path under the corpus with its bytes (None for a directory)."""
    return {
        path.relative_to(corpus).as_posix(): path.read_bytes() if path.is_file() else None
        for path in sorted(corpus.rglob("*"))
    }


def run_tool(*args, cwd, timeout=600):
    assert TOOL.is_file(), f"{TOOL} does not exist"
    env = dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONDONTWRITEBYTECODE="1")
    return subprocess.run(
        [sys.executable, str(TOOL), *(str(arg) for arg in args)],
        cwd=cwd, env=env, capture_output=True, encoding="utf-8", errors="replace",
        timeout=timeout, check=False,
    )


def output(proc):
    return f"exit {proc.returncode}\n--- stdout\n{proc.stdout}--- stderr\n{proc.stderr}"


def expected_document(corpus):
    entries = []
    for curated in CURATED["entries"]:
        corpus_id = curated["corpus_id"]
        directory = corpus / "validation" / corpus_id
        artifacts = {
            key: hashlib.sha256((directory / name).read_bytes()).hexdigest()
            for key, name in ARTIFACT_FILES.items()
        }
        entries.append(dict(curated, artifacts=artifacts,
                            native_validation=EXPECTED_NATIVE_VALIDATION[corpus_id]))
    return {
        "corpus": {
            "owned_addition_count": 2,
            "pre_expansion_baseline_count": 1,
            "tier_distribution": {"anomaly": 1, "excellent": 1, "strong": 1},
            "total_strategy_count": 3,
        },
        "coverage": {
            "owned_category_counts": {"momentum": 2},
            "owned_unique_marginal_feature_count": 3,
            "qualification": CURATED["coverage"]["qualification"],
        },
        "entries": entries,
        "public_admission_policy": CURATED["public_admission_policy"],
        "public_boundary": CURATED["public_boundary"],
        "schema_version": CURATED["schema_version"],
        "validation_authority": CURATED["validation_authority"],
        "validation_run": {
            "canonical_1m_sha256": hashlib.sha256(FEED_BYTES).hexdigest(),
            "codegen_commit": "c0" * 20,
            "command": FACTS["command"],
            "completed_utc_date": "2026-12-01",
            "corpus_base_commit": "b0" * 20,
            "engine_commit": "e0" * 20,
            "execution_result": {"failed": 0, "ok": 3, "report_self_tests_passed": 3},
        },
    }


class _Absent:
    def __repr__(self):
        return "<absent>"


ABSENT = _Absent()


def differences(old, new, path=""):
    """One 'key: old -> new' line per differing value; entries named by corpus_id."""
    if isinstance(old, dict) and isinstance(new, dict):
        for key in sorted(set(old) | set(new)):
            yield from differences(old.get(key, ABSENT), new.get(key, ABSENT),
                                   f"{path}.{key}" if path else key)
    elif (path == "entries" and isinstance(old, list) and isinstance(new, list)
          and len(old) == len(new)):
        for before, after in zip(old, new):
            name = before.get("corpus_id", "?") if isinstance(before, dict) else "?"
            yield from differences(before, after, f"entries[{name}]")
    elif type(old) is not type(new) or old != new:
        yield f"{path}: {old!r} -> {new!r}"


def test_derive_writes_the_manifest_from_the_tree_and_the_verifier(tmp_path):
    corpus = build_corpus(tmp_path)
    engine = build_engine(tmp_path)
    facts = write_facts(tmp_path)

    # No --corpus: the current directory is the corpus root.
    proc = run_tool("--engine", engine, "--facts", facts, cwd=corpus)
    assert proc.returncode == 0, output(proc)

    written = (corpus / "owned_strategies.json").read_bytes()
    assert written == render(expected_document(corpus))
    # The committed file's layout, pinned literally.
    assert written.startswith(b'{\n  "corpus": {\n    "owned_addition_count": 2,\n')
    assert b'\n      "native_validation": {\n        "coverage": 0.925,\n' in written
    assert written.endswith(b'      "report_self_tests_passed": 3\n    }\n  }\n}\n')

    # The verifier graded each owned strategy directory, and nothing else.
    calls = (engine / "scripts" / "calls.txt").read_text(encoding="utf-8").split()
    assert sorted(calls) == list(OWNED)


def test_a_git_lfs_pointer_feed_is_refused(tmp_path):
    corpus = build_corpus(tmp_path, feed=LFS_POINTER)
    engine = build_engine(tmp_path)
    facts = write_facts(tmp_path)
    before = snapshot(corpus)

    proc = run_tool("--engine", engine, "--facts", facts, "--corpus", corpus, cwd=tmp_path)
    out = output(proc)
    assert proc.returncode != 0, out
    assert "ohlcv_ETH-USDT-USDT_1m.csv" in out
    assert "LFS" in out
    assert "Traceback" not in out
    assert snapshot(corpus) == before


def test_a_headline_total_that_differs_from_the_tree_is_refused(tmp_path):
    corpus = build_corpus(tmp_path)
    engine = build_engine(tmp_path)
    facts = write_facts(tmp_path, headline=(
        "Verified 4 strategies — excellent=2, strong=1, moderate=0, weak=0, "
        "minimal=0, anomaly=1, engine_only=0, missing=0"))
    before = snapshot(corpus)

    proc = run_tool("--engine", engine, "--facts", facts, "--corpus", corpus, cwd=tmp_path)
    out = output(proc)
    assert proc.returncode != 0, out
    assert "headline" in out
    assert "Traceback" not in out
    assert snapshot(corpus) == before


def test_check_reports_a_stale_file_and_never_writes(tmp_path):
    corpus = build_corpus(tmp_path)
    engine = build_engine(tmp_path)
    facts = write_facts(tmp_path)
    args = ("--engine", engine, "--facts", facts, "--corpus", corpus)
    manifest = corpus / "owned_strategies.json"

    # The curated-only starting file is not current; --check leaves it alone.
    before = snapshot(corpus)
    proc = run_tool(*args, "--check", cwd=tmp_path)
    assert proc.returncode == 1, output(proc)
    assert snapshot(corpus) == before

    proc = run_tool(*args, cwd=tmp_path)
    assert proc.returncode == 0, output(proc)

    current = snapshot(corpus)
    proc = run_tool(*args, "--check", cwd=tmp_path)
    assert proc.returncode == 0, output(proc)
    assert snapshot(corpus) == current

    # Two ways to go stale: a typed number, and a strategy file that changed.
    document = json.loads(manifest.read_text(encoding="utf-8"))
    document["corpus"]["total_strategy_count"] = 99
    manifest.write_bytes(render(document))
    with (corpus / "validation" / "alpha-owned-01" / "strategy.pine").open("ab") as stream:
        stream.write(b"// edited\n")
    stale = snapshot(corpus)

    proc = run_tool(*args, "--check", cwd=tmp_path)
    assert proc.returncode == 1, output(proc)
    listed = {line.strip() for line in proc.stdout.splitlines() if line.startswith("  ")}
    assert listed == {
        "corpus.total_strategy_count",
        "entries[alpha-owned-01].artifacts.source_sha256",
    }, output(proc)
    assert snapshot(corpus) == stale


def test_golden_the_committed_manifest_rederives_byte_for_byte(tmp_path):
    engine = os.environ.get("PINEFORGE_ENGINE_DIR", "")
    if not engine:
        pytest.fail("PINEFORGE_ENGINE_DIR is not set: point it at a pineforge-engine checkout "
                    "whose scripts/verify_corpus.py grades the owned strategies. "
                    "This test is never skipped.")

    committed = (REPO / "owned_strategies.json").read_bytes()
    document = json.loads(committed)
    run = document["validation_run"]
    tiers = document["corpus"]["tier_distribution"]
    headline = (f"Verified {sum(tiers.values())} strategies — "
                + ", ".join(f"{name}={tiers.get(name, 0)}" for name in TIER_ORDER))
    facts = tmp_path / "facts.json"
    facts.write_text(json.dumps({
        "engine_commit": run["engine_commit"],
        "codegen_commit": run["codegen_commit"],
        "command": run["command"],
        "completed_utc_date": run["completed_utc_date"],
        "corpus_base_commit": run["corpus_base_commit"],
        "ok": run["execution_result"]["ok"],
        "failed": run["execution_result"]["failed"],
        "report_self_tests_passed": run["execution_result"]["report_self_tests_passed"],
        "headline": headline,
    }, indent=2), encoding="utf-8")

    # A corpus root that shares this tree's validation/ and data/, so the
    # committed file itself is never written.
    corpus = tmp_path / "corpus"
    corpus.mkdir()
    (corpus / "validation").symlink_to(REPO / "validation", target_is_directory=True)
    (corpus / "data").symlink_to(REPO / "data", target_is_directory=True)
    (corpus / "owned_strategies.json").write_bytes(committed)

    proc = run_tool("--engine", Path(engine).resolve(), "--facts", facts, "--corpus", corpus,
                    cwd=tmp_path, timeout=1800)
    assert proc.returncode == 0, output(proc)
    derived = (corpus / "owned_strategies.json").read_bytes()
    if derived != committed:
        moved = "\n".join(differences(document, json.loads(derived)))
        pytest.fail("owned_strategies.json does not re-derive byte for byte from this tree:\n"
                    + (moved or "same values, different bytes"))
