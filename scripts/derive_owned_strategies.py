#!/usr/bin/env python3
"""Derive owned_strategies.json from the corpus tree and the engine's verifier.

Every number in owned_strategies.json is derived, none typed. After a corpus
change, re-derive the file with one command, run from the corpus root:

  python3 scripts/derive_owned_strategies.py --engine ENGINE --facts FACTS [--check]

ENGINE is a pineforge-engine checkout: the tool imports its
scripts/verify_corpus.py and grades each owned strategy directory with
analyze_strategy(). --corpus DIR names the corpus root when it is not the
current directory.

Curated, carried verbatim from the current file: schema_version,
validation_authority, public_admission_policy, public_boundary,
coverage.qualification, and each entry's corpus_id, batch, category,
features, owned_expansion, ownership and unique_marginal_features. Entries
keep their order. A key that is neither curated nor derived is refused.

Derived:
  entries[].artifacts         the sha256 of the strategy's six committed files:
                              engine_trades.csv, generated.cpp, inputs.json,
                              README.md, strategy.pine and tv_trades.csv
  entries[].native_validation analyze_strategy(validation/<corpus_id>): its
                              coverage, eng_raw_count, eng_gate_count,
                              tv_gate_count, matched_count, profile, label
                              (the tier) and tv_raw_count
  corpus.total_strategy_count the strategy directories under validation/, by
                              the verifier's own discovery rule
  corpus.owned_addition_count the number of entries
  corpus.pre_expansion_baseline_count
                              the total minus the owned entries
  corpus.tier_distribution    the nonzero tiers of the facts headline
  coverage.owned_category_counts
                              entries per category
  coverage.owned_unique_marginal_feature_count
                              the distinct unique_marginal_features over all
                              entries
  validation_run              the facts below, and canonical_1m_sha256: the
                              sha256 of data/ohlcv_ETH-USDT-USDT_1m.csv (a Git
                              LFS pointer is refused)

FACTS is a JSON object with exactly these keys, read off the engine's full
corpus parity run:
  engine_commit             the engine commit that ran (40 hex digits)
  codegen_commit            the codegen commit that emitted the generated.cpp
                            files (40 hex digits)
  command                   the command that ran
  completed_utc_date        the UTC date the run completed, YYYY-MM-DD
  corpus_base_commit        the corpus commit the run used (40 hex digits)
  ok                        strategies the run reported ok (integer)
  failed                    strategies the run reported failed (integer)
  report_self_tests_passed  report self-tests that passed (integer)
  headline                  the verifier's summary line, verbatim:
                            "Verified N strategies — excellent=N, strong=N,
                            moderate=N, weak=N, minimal=N, anomaly=N,
                            engine_only=N, missing=N". Its N must equal the
                            strategy directories under validation/.

The file is written with sorted keys, a two-space indent and a final newline.
--check writes nothing: exit 0 when the file is current, 1 listing the keys
that differ when it is not.
Exit 0: written or current; 1: refused or not current; 2: could not run.
"""

import argparse
from collections import Counter
from datetime import date
import hashlib
import importlib
import json
from pathlib import Path
import re
import sys


sys.dont_write_bytecode = True

MANIFEST = "owned_strategies.json"
FEED = "data/ohlcv_ETH-USDT-USDT_1m.csv"
LFS_POINTER = b"version https://git-lfs.github.com/spec/"

# artifacts key -> the committed file it digests, in validation/<corpus_id>/.
ARTIFACT_FILES = {
    "engine_trade_tape_sha256": "engine_trades.csv",
    "generated_cpp_sha256": "generated.cpp",
    "inputs_sha256": "inputs.json",
    "readme_sha256": "README.md",
    "source_sha256": "strategy.pine",
    "tradingview_trade_export_sha256": "tv_trades.csv",
}

# native_validation key -> the VerificationResult attribute it records.
NATIVE_VALIDATION = {
    "coverage": "coverage",
    "engine_raw_count": "eng_raw_count",
    "gated_engine_count": "eng_gate_count",
    "gated_tv_count": "tv_gate_count",
    "matched_count": "matched_count",
    "profile": "profile",
    "tier": "label",
    "tv_raw_count": "tv_raw_count",
}

# The tiers the verifier's headline counts, in its order.
TIERS = ("excellent", "strong", "moderate", "weak", "minimal",
         "anomaly", "engine_only", "missing")

TOP_CURATED = ("public_admission_policy", "public_boundary", "schema_version",
               "validation_authority")
TOP_DERIVED = ("corpus", "validation_run")
COVERAGE_CURATED = ("qualification",)
COVERAGE_DERIVED = ("owned_category_counts", "owned_unique_marginal_feature_count")
ENTRY_CURATED = ("batch", "category", "corpus_id", "features", "owned_expansion",
                 "ownership", "unique_marginal_features")
ENTRY_DERIVED = ("artifacts", "native_validation")

COMMIT_FACTS = ("engine_commit", "codegen_commit", "corpus_base_commit")
COUNT_FACTS = ("failed", "ok", "report_self_tests_passed")
FACT_KEYS = COMMIT_FACTS + COUNT_FACTS + ("command", "completed_utc_date", "headline")

HEADLINE = re.compile(r"Verified ([0-9]+) strategies — "
                      r"([a-z_]+=[0-9]+(?:, [a-z_]+=[0-9]+)*)")
TIER_COUNT = re.compile(r"([a-z_]+)=([0-9]+)")


class Refused(Exception):
    """An input the manifest cannot be derived from; the message names it."""


class _Parser(argparse.ArgumentParser):
    """Raise on bad arguments, so that main() reports them with exit 2."""

    def error(self, message):
        raise ValueError(message)


def _sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def _read_json(path, what):
    """Return the file's bytes and its parsed JSON."""
    try:
        raw = path.read_bytes()
    except FileNotFoundError:
        raise Refused(f"{path}: the {what} is missing") from None
    except OSError as error:
        raise Refused(f"{path}: the {what} is unreadable: {error}") from None
    try:
        return raw, json.loads(raw.decode("utf-8"))
    except ValueError as error:
        raise Refused(f"{path}: the {what} is not JSON: {error}") from None


def _check_keys(record, required, derived, where):
    missing = [key for key in required if key not in record]
    if missing:
        raise Refused(f"{where}: key {missing[0]!a} is missing")
    unknown = sorted(set(record) - set(required) - set(derived))
    if unknown:
        raise Refused(f"{where}: key {unknown[0]!a} is neither curated nor derived")


def _is_utc_date(value):
    if not isinstance(value, str) or not re.fullmatch(r"[0-9]{4}-[0-9]{2}-[0-9]{2}", value):
        return False
    try:
        date.fromisoformat(value)
    except ValueError:
        return False
    return True


def load_facts(path):
    _, facts = _read_json(path, "facts file")
    if not isinstance(facts, dict):
        raise Refused(f"{path}: the facts file must hold a JSON object")
    unknown = sorted(set(facts) - set(FACT_KEYS))
    if unknown:
        raise Refused(f"{path}: unknown facts key {unknown[0]!a}")
    for key in FACT_KEYS:
        if key not in facts:
            raise Refused(f"{path}: facts key {key!a} is missing")
    for key in COMMIT_FACTS:
        value = facts[key]
        if not (isinstance(value, str) and re.fullmatch(r"[0-9a-f]{40}", value)):
            raise Refused(f"{path}: facts key {key!a} must be a full 40-digit commit, "
                          f"not {value!a}")
    for key in COUNT_FACTS:
        value = facts[key]
        if type(value) is not int or value < 0:
            raise Refused(f"{path}: facts key {key!a} must be a count, not {value!a}")
    if not (isinstance(facts["command"], str) and facts["command"].strip()):
        raise Refused(f"{path}: facts key 'command' must name the command that ran, "
                      f"not {facts['command']!a}")
    if not _is_utc_date(facts["completed_utc_date"]):
        raise Refused(f"{path}: facts key 'completed_utc_date' must be YYYY-MM-DD, "
                      f"not {facts['completed_utc_date']!a}")
    if not isinstance(facts["headline"], str):
        raise Refused(f"{path}: facts key 'headline' must be the verifier's summary line, "
                      f"not {facts['headline']!a}")
    return facts


def parse_headline(headline, facts_path):
    """Return the headline's strategy total and its tier counts."""
    match = HEADLINE.fullmatch(headline.strip())
    if match is None:
        raise Refused(f"{facts_path}: facts key 'headline' is not the verifier's "
                      f"'Verified N strategies' line: {headline!a}")
    tiers = {}
    for name, count in TIER_COUNT.findall(match.group(2)):
        if name not in TIERS:
            raise Refused(f"{facts_path}: unknown tier name {name!a} in the headline")
        if name in tiers:
            raise Refused(f"{facts_path}: tier {name!a} appears twice in the headline")
        tiers[name] = int(count)
    return int(match.group(1)), tiers


def load_manifest(path):
    """Return the current file's bytes and content, refusing what cannot be carried."""
    raw, current = _read_json(path, "owned-strategy manifest")
    if not isinstance(current, dict):
        raise Refused(f"{path}: the manifest must hold a JSON object")
    _check_keys(current, TOP_CURATED + ("coverage", "entries"), TOP_DERIVED, str(path))
    if not isinstance(current["coverage"], dict):
        raise Refused(f"{path}: coverage must be an object")
    _check_keys(current["coverage"], COVERAGE_CURATED, COVERAGE_DERIVED, f"{path}: coverage")
    entries = current["entries"]
    if not isinstance(entries, list) or not entries:
        raise Refused(f"{path}: entries must be a non-empty list")
    seen = set()
    for index, entry in enumerate(entries):
        where = f"{path}: entries[{index}]"
        if not isinstance(entry, dict):
            raise Refused(f"{where} must be an object")
        _check_keys(entry, ENTRY_CURATED, ENTRY_DERIVED, where)
        corpus_id = entry["corpus_id"]
        if (not isinstance(corpus_id, str) or corpus_id in ("", ".", "..")
                or "/" in corpus_id or "\\" in corpus_id):
            raise Refused(f"{where}: corpus_id {corpus_id!a} is not a strategy directory name")
        if corpus_id in seen:
            raise Refused(f"{where}: corpus_id {corpus_id!a} appears twice")
        seen.add(corpus_id)
        if not isinstance(entry["category"], str):
            raise Refused(f"{where} ({corpus_id}): category must be a string")
        features = entry["unique_marginal_features"]
        if not isinstance(features, list) or not all(isinstance(f, str) for f in features):
            raise Refused(f"{where} ({corpus_id}): unique_marginal_features must be "
                          "a list of strings")
    return raw, current


def feed_sha256(corpus):
    """The sha256 of the committed 1m feed; a Git LFS pointer is refused."""
    path = corpus / FEED
    if not path.is_file():
        raise Refused(f"{path}: the 1m feed is missing")
    with path.open("rb") as stream:
        if stream.read(len(LFS_POINTER)) == LFS_POINTER:
            raise Refused(f"{path}: is a Git LFS pointer, not the feed; run git lfs pull")
    return _sha256(path)


def strategy_total(validation):
    """Count strategy directories as verify_corpus.py --category validation does."""
    if not validation.is_dir():
        raise Refused(f"{validation}: the validation directory is missing")
    total = 0
    for path in sorted(validation.iterdir()):
        if not path.is_dir():
            continue
        # The verifier skips a symbol-specified container without a strategy.pine.
        if path.name == "symbol-specified" and not (path / "strategy.pine").is_file():
            continue
        total += 1
    return total


def strategy_directory(validation, corpus_id):
    """The owned strategy's directory, refused unless it holds all six files."""
    directory = validation / corpus_id
    if not directory.is_dir():
        raise Refused(f"{corpus_id}: strategy directory {directory} is missing")
    for name in ARTIFACT_FILES.values():
        if not (directory / name).is_file():
            raise Refused(f"{corpus_id}: {directory / name} is missing")
    return directory


def load_verifier(engine):
    """Import verify_corpus from ENGINE/scripts, as the engine's report generator does."""
    scripts = (engine / "scripts").resolve()
    source = scripts / "verify_corpus.py"
    if not source.is_file():
        raise Refused(f"{source}: missing; --engine must name a pineforge-engine checkout")
    sys.path.insert(0, str(scripts))
    verifier = importlib.import_module("verify_corpus")
    loaded = Path(getattr(verifier, "__file__", None) or ".").resolve()
    if loaded != source.resolve():
        raise Refused(f"{source}: verify_corpus was imported from {loaded} instead")
    if not callable(getattr(verifier, "analyze_strategy", None)):
        raise Refused(f"{source}: defines no analyze_strategy")
    return verifier


def native_validation(verifier, directory, corpus_id):
    """Record what the verifier says about one owned strategy; no tier gate."""
    try:
        result = verifier.analyze_strategy(directory)
    except Exception as error:
        raise RuntimeError(f"{corpus_id}: analyze_strategy({directory}) raised "
                           f"{type(error).__name__}: {error}") from error
    record = {}
    for key, attribute in NATIVE_VALIDATION.items():
        if not hasattr(result, attribute):
            raise Refused(f"{corpus_id}: the verifier's result for {directory} "
                          f"has no {attribute}")
        record[key] = getattr(result, attribute)
    if record["tier"] not in TIERS:
        raise Refused(f"{corpus_id}: the verifier graded {directory} with unknown tier "
                      f"{record['tier']!a}")
    return record


def derive(corpus, engine, facts_path):
    """Return the current file's bytes and content, and the derived document."""
    facts = load_facts(facts_path)
    raw, current = load_manifest(corpus / MANIFEST)
    canonical_1m_sha256 = feed_sha256(corpus)
    validation = corpus / "validation"
    total = strategy_total(validation)
    verified, tiers = parse_headline(facts["headline"], facts_path)
    if verified != total:
        raise Refused(f"{facts_path}: the headline verified {verified} strategies, "
                      f"but {validation} holds {total}")
    entries = current["entries"]
    directories = [strategy_directory(validation, entry["corpus_id"]) for entry in entries]
    verifier = load_verifier(engine)
    derived_entries = []
    for entry, directory in zip(entries, directories):
        record = {key: entry[key] for key in ENTRY_CURATED}
        record["artifacts"] = {key: _sha256(directory / name)
                               for key, name in ARTIFACT_FILES.items()}
        record["native_validation"] = native_validation(verifier, directory, entry["corpus_id"])
        derived_entries.append(record)
    features = {feature for entry in entries for feature in entry["unique_marginal_features"]}
    document = {key: current[key] for key in TOP_CURATED}
    document["corpus"] = {
        "owned_addition_count": len(entries),
        "pre_expansion_baseline_count": total - len(entries),
        "tier_distribution": {name: count for name, count in tiers.items() if count},
        "total_strategy_count": total,
    }
    document["coverage"] = {
        "owned_category_counts": dict(Counter(entry["category"] for entry in entries)),
        "owned_unique_marginal_feature_count": len(features),
        "qualification": current["coverage"]["qualification"],
    }
    document["entries"] = derived_entries
    document["validation_run"] = {
        "canonical_1m_sha256": canonical_1m_sha256,
        "codegen_commit": facts["codegen_commit"],
        "command": facts["command"],
        "completed_utc_date": facts["completed_utc_date"],
        "corpus_base_commit": facts["corpus_base_commit"],
        "engine_commit": facts["engine_commit"],
        "execution_result": {key: facts[key] for key in COUNT_FACTS},
    }
    return raw, current, document


def render(document):
    """Sorted keys, a two-space indent and a final newline, as committed."""
    return json.dumps(document, indent=2, sort_keys=True) + "\n"


def differing_keys(old, new, path=""):
    """The key paths whose values differ; entries are named by corpus_id."""
    if isinstance(old, dict) and isinstance(new, dict):
        keys = []
        for key in sorted(set(old) | set(new)):
            where = f"{path}.{key}" if path else key
            if key in old and key in new:
                keys.extend(differing_keys(old[key], new[key], where))
            else:
                keys.append(where)
        return keys
    if (path == "entries" and isinstance(old, list) and isinstance(new, list)
            and len(old) == len(new)):
        keys = []
        for index, (before, after) in enumerate(zip(old, new)):
            name = after.get("corpus_id", index) if isinstance(after, dict) else index
            keys.extend(differing_keys(before, after, f"entries[{name}]"))
        return keys
    if type(old) is type(new) and old == new:
        return []
    return [path]


def main(argv=None):
    parser = _Parser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--engine", required=True, type=Path, metavar="DIR",
                        help="pineforge-engine checkout whose scripts/verify_corpus.py "
                             "grades the owned strategies.")
    parser.add_argument("--facts", required=True, type=Path, metavar="FILE",
                        help="JSON facts of the engine's corpus parity run (keys above).")
    parser.add_argument("--corpus", type=Path, default=Path("."), metavar="DIR",
                        help="Corpus root (default: the current directory).")
    parser.add_argument("--check", action="store_true",
                        help="Write nothing; exit 0 when the file is current, 1 listing "
                             "the keys that differ when it is not.")
    try:
        args = parser.parse_args(argv)
    except ValueError as error:
        print(f"ERROR arguments: {error}")
        return 2
    corpus = args.corpus.resolve()
    manifest = corpus / MANIFEST
    try:
        raw, current, document = derive(corpus, args.engine, args.facts)
        text = render(document)
        if args.check:
            if raw == text.encode("utf-8"):
                print(f"CURRENT {manifest}")
                return 0
            keys = differing_keys(current, document)
            if keys:
                print(f"STALE {manifest}: these keys differ from the derived values:")
                for key in keys:
                    print(f"  {key}")
            else:
                print(f"STALE {manifest}: the values match, but not the written format")
            return 1
        with manifest.open("w", encoding="utf-8", newline="\n") as stream:
            stream.write(text)
    except Refused as error:
        print(f"REFUSED {error}")
        return 1
    except Exception as error:
        message = " ".join(str(error).splitlines())
        print(f"ERROR {type(error).__name__}: {message}")
        return 2
    print(f"WROTE {manifest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
