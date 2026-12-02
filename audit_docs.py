import re
import sys
import json
import time
import difflib
import urllib.request
from pathlib import Path
from typing import Optional, Tuple, List, Dict, Any

# ==============================================================================
# SECTION 1: CONFIGURATION & SYSTEM PROMPT
# ==============================================================================

OLLAMA_URL = "http://localhost:11434/api/chat"
MODEL = "qwen2.5-coder:14b"  # 100% GPU at 16384 context
CHUNK_LINE_LIMIT = 280       # Packs complete functions up to ~280 lines per call
MAX_CHUNK_RETRIES = 2        # Auto-retries failed/non-compliant chunks up to 2 times
PROGRESS_FILE = Path("DOCS_AUDIT_PROGRESS.md")

SYSTEM_PROMPT = """You are a meticulous C++ documentation auditor.
Return ONLY the complete, updated C++ code section provided by the user inside a single ```cpp ... ``` code block.

STRICT RULES:
1. ZERO CODE CHANGES: Copy every single line of C++ code, function signature, type, variable name, #include, macro, enum, struct, string literal, and logic CHARACTER-FOR-CHARACTER identically. Only add or update comments.
2. TRUTH-TO-CODE: Base all descriptions strictly on what the code actually executes line-by-line. Never copy outdated comments or guess intent.
3. NO SKIPPING: Add or update Doxygen comments above EVERY function, constructor, destructor, and method from top to bottom (including private, static, inline, and helpers).
4. DOXYGEN BLOCK STYLE ONLY (MANDATORY):
   - ALWAYS use C-style block comments (`/** ... */`) for all Doxygen headers.
   - NEVER use `// @brief`, `///`, or `//!` style Doxygen comments. Convert any existing `// @brief` or `///` comments into a proper `/** ... */` block:
/**
 * @brief Concise summary of what the function actually executes.
 * @param argName Description of what this parameter represents.
 * @return Description of the return value.
 * @note Side effects, state mutations, preconditions, or edge cases.
 */
(Omit @param if no parameters; omit @return if void, constructor, or destructor. Always include @brief and @note.)
5. INLINE COMMENTS ARE MANDATORY INSIDE FUNCTION BODIES:
   - Do NOT stop after writing the /** ... */ header! You MUST also place concise `//` comments *inside* function bodies before logical blocks, loops (`for`/`while`), conditionals (`if`/`switch`), bitwise ops (`<<`, `>>`, `&`, `|`, `^`, `~`), or state mutations.
   - Example of expected inline density:
     // Extract least-significant set bit index and clear it from the board mask
     int sq = popLSB(bb);
     // Combine sliding rook and bishop rays for queen attack mask
     Bitboard attacks = getRookAttacks(sq, occ) | getBishopAttacks(sq, occ);
6. HEADER SYNC: If reference header Doxygen signatures are provided, keep the /** ... */ Doxygen blocks above shared functions 100% identical character-for-character."""


# ==============================================================================
# SECTION 2: TIME FORMATTING & OLLAMA API CLIENT
# ==============================================================================

"""
Formats elapsed seconds into a human-readable 'Xm Y.Ys' or 'Y.Ys' string.
"""
def format_duration(seconds: float) -> str:
    if seconds < 60:
        return f"{seconds:.1f}s"
    mins = int(seconds // 60)
    secs = seconds % 60
    return f"{mins}m {secs:.1f}s"


"""
Sends a single chat completion request to the local Ollama server and returns the assistant message text.
"""
def call_ollama(user_prompt: str, temperature: float = 0.05) -> str:
    payload = {
        "model": MODEL,
        "stream": False,
        "keep_alive": "15m",
        "options": {"num_ctx": 16384, "num_predict": 8192, "temperature": temperature},
        "messages": [
            {"role": "system", "content": SYSTEM_PROMPT},
            {"role": "user", "content": user_prompt},
        ],
    }
    req = urllib.request.Request(
        OLLAMA_URL,
        data=json.dumps(payload).encode("utf-8"),
        headers={"Content-Type": "application/json"},
    )
    with urllib.request.urlopen(req, timeout=900) as resp:
        data = json.loads(resp.read().decode("utf-8"))
    return data["message"]["content"]

# ==============================================================================
# SECTION 3: C++ PARSING, CHUNKING & INTEGRITY VALIDATION
# ==============================================================================

"""
Extracts the raw C++ source code from the model's fenced ```cpp ... ``` markdown response.
"""
def extract_cpp(response_text: str) -> str:
    match = re.search(r"```(?:cpp|c\+\+|h|inc)?\s*\n(.*?)```", response_text, re.DOTALL)
    if not match:
        raise ValueError("Model did not return a fenced ```cpp code block.")
    return match.group(1)


"""
Strips // and /* */ comments while preserving string/char literals to verify zero executable C++ changes.
"""
def strip_comments_safely(code: str) -> List[str]:
    pattern = re.compile(
        r'("(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\')|(/\*.*?\*/|//[^\r\n]*)',
        re.DOTALL,
    )
    cleaned = pattern.sub(lambda m: m.group(1) if m.group(1) else "", code)
    return [line.strip() for line in cleaned.splitlines() if line.strip()]


"""
Extracts ONLY /** ... */ blocks from the reference .h file whose function names appear in the target chunk.
"""
def extract_matching_header_docs(h_code: str, chunk_code: str) -> str:
    pattern = re.compile(r"(/\*\*.*?\*/\s*([^\n;{]+;))", re.DOTALL)
    relevant_blocks: List[str] = []

    for full_block, decl in pattern.findall(h_code):
        func_match = re.search(r"([~\w]+)\s*\(", decl)
        if func_match:
            func_name = func_match.group(1)
            if re.search(rf"\b{re.escape(func_name)}\s*\(", chunk_code):
                relevant_blocks.append(full_block.strip())

    return "\n\n".join(relevant_blocks)


"""
Splits large C++ files (>300 lines) strictly at complete function boundaries up to ~280 lines per chunk.
"""
def split_into_safe_chunks(code: str, target_lines: int = CHUNK_LINE_LIMIT) -> List[str]:
    lines = code.splitlines(keepends=True)
    if len(lines) <= 300:
        return [code]

    func_start_re = re.compile(
        r"^(?:template\s*<[^>]+>\s*)?(?:inline\s+|static\s+|virtual\s+|constexpr\s+)*[\w:<>&*\s]+\b[\w~]+(?:::[\w~]+)+\s*\("
    )

    chunks: List[str] = []
    current_chunk: List[str] = []

    for line in lines:
        if len(current_chunk) >= target_lines and func_start_re.match(line):
            attached_comments: List[str] = []
            while current_chunk and (
                current_chunk[-1].lstrip().startswith(("//", "/*", "*", "*/"))
                or current_chunk[-1].strip() == ""
            ):
                attached_comments.insert(0, current_chunk.pop())

            if current_chunk:
                chunks.append("".join(current_chunk))
            current_chunk = attached_comments

        current_chunk.append(line)

    if current_chunk:
        if chunks and len(current_chunk) < 50:
            chunks[-1] += "".join(current_chunk)
        else:
            chunks.append("".join(current_chunk))

    return chunks


"""
Validates a generated chunk against truncation, code mutation, // @brief usage, and inline comment density.
"""
def validate_chunk(target_file: Path, chunk_label: str, orig_chunk: str, updated_chunk: str) -> None:
    if len(updated_chunk.splitlines()) < len(orig_chunk.splitlines()) * 0.85:
        raise RuntimeError(f"Output shrank unexpectedly on {target_file}{chunk_label}.")

    orig_lines = strip_comments_safely(orig_chunk)
    new_lines = strip_comments_safely(updated_chunk)
    if orig_lines != new_lines:
        diff = "\n".join(difflib.unified_diff(orig_lines, new_lines, fromfile="orig", tofile="new", lineterm="", n=1))
        raise RuntimeError(f"Executable C++ code altered in {target_file}{chunk_label}:\n{diff[:400]}")

    if re.search(r"^\s*///?\s*@(?:brief|param|return|note)\b", updated_chunk, re.MULTILINE):
        raise RuntimeError(f"Used '// @...' instead of '/** ... */' block Doxygen in {target_file}{chunk_label}.")

    if target_file.suffix == ".cpp":
        has_logic = bool(re.search(r"\b(?:if|for|while|switch)\b|<<|>>|\|=|&=", orig_chunk))
        old_inline = sum(1 for l in orig_chunk.splitlines() if l.strip().startswith("//"))
        new_inline = sum(1 for l in updated_chunk.splitlines() if l.strip().startswith("//"))
        required_inline = old_inline + 1 if has_logic else old_inline
        if new_inline < required_inline:
            raise RuntimeError(
                f"Insufficient inline '//' comments in {target_file}{chunk_label} (had {old_inline}, got {new_inline})."
            )

# ==============================================================================
# SECTION 4: IN-MEMORY FILE AUDIT & RETRY LOOP
# ==============================================================================

"""
Audits an entire file in memory across all chunks with automatic retries; returns (updated_text, doxy_count, inline_count).
"""
def audit_file_in_memory(
    target_file: Path,
    ref_header_code: str = "",
    ref_header_name: str = "",
    chunk_timings: Optional[List[float]] = None,
) -> Tuple[str, int, int]:
    if not target_file.exists():
        raise FileNotFoundError(f"File not found: {target_file}")

    code = target_file.read_text(encoding="utf-8")
    chunks = split_into_safe_chunks(code)

    updated_chunks: List[str] = []
    for idx, chunk in enumerate(chunks, start=1):
        chunk_label = f" (chunk {idx}/{len(chunks)})" if len(chunks) > 1 else ""
        base_prompt = (
            f"Audit and document this C++ section from `{target_file.as_posix()}`{chunk_label}. "
            f"Return ONLY the complete updated section with zero code changes.\n\n```cpp\n{chunk}\n```"
        )
        if ref_header_code:
            matched_h = extract_matching_header_docs(ref_header_code, chunk)
            if matched_h:
                base_prompt += (
                    f"\n\nReference header Doxygen blocks (`{ref_header_name}`) — keep the /** ... */ "
                    f"blocks above matching functions 100% identical character-for-character:\n```cpp\n{matched_h}\n```"
                )

        last_err: Optional[Exception] = None
        for attempt in range(1, MAX_CHUNK_RETRIES + 2):
            retry_note = f" [retry {attempt - 1}/{MAX_CHUNK_RETRIES}]" if attempt > 1 else ""
            print(
                f"  -> Auditing {target_file.as_posix()}{chunk_label} ({len(chunk.splitlines())} lines){retry_note}...",
                flush=True,
            )
            prompt = base_prompt
            if attempt > 1:
                prompt += (
                    "\n\nCRITICAL REMINDER: Previous attempt failed validation. "
                    "1) Copy EVERY C++ code line verbatim. "
                    "2) Use ONLY /** ... */ block Doxygen comments (never // @brief or ///). "
                    "3) Add concise // comments inside function bodies before loops, if/switch branches, and bitwise ops!"
                )

            t0 = time.perf_counter()
            try:
                reply = call_ollama(prompt, temperature=0.05 if attempt == 1 else 0.0)
                elapsed = time.perf_counter() - t0
                if chunk_timings is not None:
                    chunk_timings.append(elapsed)

                updated_chunk = extract_cpp(reply)
                validate_chunk(target_file, chunk_label, chunk, updated_chunk)

                print(f"     [Done in {format_duration(elapsed)}]")
                updated_chunks.append(updated_chunk.rstrip() + "\n")
                last_err = None
                break
            except Exception as e:
                elapsed = time.perf_counter() - t0
                if chunk_timings is not None:
                    chunk_timings.append(elapsed)
                last_err = e
                print(f"     [Attempt {attempt} failed after {format_duration(elapsed)}: {e}]")
                time.sleep(2)

        if last_err is not None:
            raise last_err

    updated_code = "\n".join(updated_chunks).rstrip() + "\n"

    orig_lines = strip_comments_safely(code)
    new_lines = strip_comments_safely(updated_code)
    if orig_lines != new_lines:
        diff = "\n".join(difflib.unified_diff(orig_lines, new_lines, fromfile="original", tofile="generated", lineterm="", n=2))
        raise RuntimeError(f"Full-file C++ code mismatch on {target_file}:\n{diff[:600]}")

    old_doxy = code.count("/**")
    new_doxy = updated_code.count("/**")
    old_inline = sum(1 for l in code.splitlines() if l.strip().startswith("//"))
    new_inline = sum(1 for l in updated_code.splitlines() if l.strip().startswith("//"))

    return updated_code, max(new_doxy, new_doxy - old_doxy), max(0, new_inline - old_inline)


# ==============================================================================
# SECTION 5: PROGRESS CHECKLIST RUNNER & BATCH SUMMARY
# ==============================================================================

"""
Finds the first unchecked [ ] entry in DOCS_AUDIT_PROGRESS.md, audits it atomically, and updates progress.
"""
def process_next_entry(stats: List[Dict[str, Any]], failures: List[Dict[str, str]]) -> bool:
    lines = PROGRESS_FILE.read_text(encoding="utf-8").splitlines()
    target_idx = None
    raw_entry = None

    for i, line in enumerate(lines):
        m = re.match(r"^\s*[\*\-]\s*\[[\s!]\]\s+(.+?)(?:\s+—\s+SKIPPED.*)?$", line)
        if m:
            target_idx = i
            raw_entry = m.group(1).strip()
            break

    if raw_entry is None:
        return False

    parts = [p.strip() for p in raw_entry.split("|")]
    bullet = "*" if lines[target_idx].lstrip().startswith("*") else "-"
    print(f"\n=== Auditing: {raw_entry} ===")

    entry_start = time.perf_counter()
    chunk_timings: List[float] = []

    try:
        if len(parts) == 2:
            h_path, cpp_path = Path(parts[0]), Path(parts[1])
            h_updated, d1, i1 = audit_file_in_memory(h_path, chunk_timings=chunk_timings)
            cpp_updated, d2, i2 = audit_file_in_memory(
                cpp_path,
                ref_header_code=h_updated,
                ref_header_name=h_path.as_posix(),
                chunk_timings=chunk_timings,
            )
            h_path.write_text(h_updated, encoding="utf-8")
            cpp_path.write_text(cpp_updated, encoding="utf-8")
            total_doxy = d2
            total_inline = i1 + i2
        else:
            single_path = Path(parts[0])
            s_updated, total_doxy, total_inline = audit_file_in_memory(single_path, chunk_timings=chunk_timings)
            single_path.write_text(s_updated, encoding="utf-8")

        entry_elapsed = time.perf_counter() - entry_start
        lines[target_idx] = (
            f"{bullet} [x] {raw_entry} — Audited {total_doxy} docstrings; "
            f"added {total_inline} inline comments. ({format_duration(entry_elapsed)})"
        )
        PROGRESS_FILE.write_text("\n".join(lines) + "\n", encoding="utf-8")

        stats.append({
            "entry": raw_entry,
            "elapsed": entry_elapsed,
            "chunks": len(chunk_timings),
            "chunk_times": chunk_timings,
        })
        print(f"=== Checked off: {raw_entry} [Total: {format_duration(entry_elapsed)}] ===")

    except Exception as e:
        entry_elapsed = time.perf_counter() - entry_start
        short_err = str(e).splitlines()[0][:140]
        lines[target_idx] = f"{bullet} [!] {raw_entry} — SKIPPED after retries ({short_err})"
        PROGRESS_FILE.write_text("\n".join(lines) + "\n", encoding="utf-8")
        failures.append({"entry": raw_entry, "error": short_err})
        print(f"=== [SKIPPED] {raw_entry} after {format_duration(entry_elapsed)}: {short_err} ===")

    return True


"""
Prints a formatted timing and completion summary table at the end of a batch run.
"""
def print_summary(stats: List[Dict[str, Any]], failures: List[Dict[str, str]], batch_elapsed: float) -> None:
    print("\n" + "=" * 72)
    print("OVERNIGHT BATCH SUMMARY")
    print("=" * 72)

    if stats:
        all_chunks = [t for s in stats for t in s["chunk_times"]]
        avg_entry = sum(s["elapsed"] for s in stats) / len(stats)
        avg_chunk = sum(all_chunks) / len(all_chunks) if all_chunks else 0.0
        slowest = max(stats, key=lambda s: s["elapsed"])
        fastest = min(stats, key=lambda s: s["elapsed"])

        for s in stats:
            print(f"  [OK] {s['entry']:<44} | {s['chunks']} chunk(s) | {format_duration(s['elapsed']):>8}")
        print("-" * 72)
        print(f"  Completed entries : {len(stats)}")
        print(f"  Total LLM calls   : {len(all_chunks)} chunk(s)")
        print(f"  Avg per chunk     : {format_duration(avg_chunk)}")
        print(f"  Avg per entry     : {format_duration(avg_entry)}")
        print(f"  Fastest entry     : {fastest['entry']} ({format_duration(fastest['elapsed'])})")
        print(f"  Slowest entry     : {slowest['entry']} ({format_duration(slowest['elapsed'])})")
    else:
        print("  No entries completed.")

    if failures:
        print("-" * 72)
        print(f"  Skipped / Failed ({len(failures)}):")
        for f in failures:
            print(f"  [!]  {f['entry']}: {f['error']}")

    print("-" * 72)
    print(f"  Total elapsed time: {format_duration(batch_elapsed)}")
    print("=" * 72)


"""
Entry point: parses CLI batch count ('1', '5', or 'all') and runs the fail-proof audit loop.
"""
def main():
    arg = sys.argv[1].lower() if len(sys.argv) > 1 else "1"
    max_runs = None if arg == "all" else int(arg)

    stats: List[Dict[str, Any]] = []
    failures: List[Dict[str, str]] = []
    batch_start = time.perf_counter()
    completed = 0

    try:
        while max_runs is None or completed < max_runs:
            if not process_next_entry(stats, failures):
                print(f"\nAll entries in {PROGRESS_FILE} have been processed!")
                break
            completed += 1
    except KeyboardInterrupt:
        print("\n[INTERRUPTED] Stopped by user (Ctrl+C). All completed entries are safely saved.")

    print_summary(stats, failures, time.perf_counter() - batch_start)


if __name__ == "__main__":
    main()
