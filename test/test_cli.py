from pathlib import Path
import subprocess

import pytest


ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "build" / "Release" / "SpineAnimationTool.exe"
SKELS = ROOT / "test" / "skels"
TXTS = ROOT / "test" / "txts"
LILAC = SKELS / "p0000_lilac.skel"
LILY = SKELS / "p0001_Lily.skel"


def run_tool(*arguments: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(TOOL), *arguments],
        cwd=ROOT,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )


@pytest.fixture(scope="session", autouse=True)
def require_built_tool() -> None:
    if not TOOL.exists():
        pytest.fail(
            "SpineAnimationTool.exe is missing; build it with "
            "cmake --build build --config Release --target SpineAnimationTool"
        )


def test_help_lists_search_command() -> None:
    help_result = run_tool("--help")
    assert help_result.returncode == 0
    assert "search --input" in help_result.stdout
    assert "time-diff --input" in help_result.stdout


def test_list_uses_named_arguments_and_writes_quoted_records(tmp_path: Path) -> None:
    output_path = tmp_path / "names.txt"
    result = run_tool("list", "--input", str(LILAC), "--output", str(output_path))

    assert result.returncode == 0
    assert result.stdout.splitlines()[0] == "action/crouch_end"
    assert output_path.read_text(encoding="utf-8").splitlines()[0] == '"action/crouch_end"'


def test_search_supports_exact_wildcard_and_union_patterns() -> None:
    exact = run_tool("search", "--input", str(LILAC), "--pattern", "locomotion/idle")
    assert exact.returncode == 0
    assert exact.stdout.splitlines() == ["locomotion/idle"]

    wildcard = run_tool("search", "--input", str(LILAC), "--pattern", "locomotion/idle*")
    assert wildcard.returncode == 0
    assert wildcard.stdout.splitlines() == ["locomotion/idle", "locomotion/idle_turn"]

    single_character = run_tool(
        "search", "--input", str(LILAC), "--pattern", "locomotion/idle_?urn"
    )
    assert single_character.returncode == 0
    assert single_character.stdout.splitlines() == ["locomotion/idle_turn"]

    union = run_tool(
        "search",
        "--input",
        str(LILAC),
        "--pattern",
        "locomotion/idle",
        "--pattern",
        "locomotion/idle*",
    )
    assert union.returncode == 0
    assert union.stdout.splitlines() == ["locomotion/idle", "locomotion/idle_turn"]


def test_search_is_case_sensitive_and_fails_without_matches() -> None:
    case_sensitive = run_tool("search", "--input", str(LILY), "--pattern", "action/*")
    assert case_sensitive.returncode == 1
    assert case_sensitive.stdout == ""
    assert "no animations matched" in case_sensitive.stderr

    no_match = run_tool("search", "--input", str(LILAC), "--pattern", "does-not-exist*")
    assert no_match.returncode == 1
    assert "no animations matched" in no_match.stderr


def test_search_duration_output() -> None:
    result = run_tool(
        "search",
        "--input",
        str(LILAC),
        "--pattern",
        "locomotion/idle",
        "--duration",
    )

    assert result.returncode == 0
    assert result.stdout.startswith('"locomotion/idle", ')
    assert len(result.stdout.split(",")) == 3


@pytest.mark.parametrize(
    ("command", "option", "fixture_name"),
    [
        ("create", "names", "names_create.txt"),
        ("delete", "names", "names_delete.txt"),
        ("freeze", "names", "names_delete.txt"),
        ("rename", "pairs", "pairs_rename.txt"),
        ("swap", "pairs", "pairs_swap.txt"),
        ("copy", "pairs", "pairs_copy.txt"),
        ("replace", "pairs", "pairs_replace.txt"),
        ("scale", "scales", "scales.txt"),
        ("map", "pairs", "pairs_map.txt"),
    ],
)
def test_mutating_commands_use_uniform_named_arguments(
    tmp_path: Path, command: str, option: str, fixture_name: str
) -> None:
    output_path = tmp_path / f"{command}.skel"
    result = run_tool(
        command,
        "--input",
        str(LILAC),
        "--output",
        str(output_path),
        f"--{option}",
        str(TXTS / fixture_name),
    )

    assert result.returncode == 0, result.stderr
    assert output_path.exists()


def test_time_diff_can_write_duration_reports(tmp_path: Path) -> None:
    diff_path = tmp_path / "diff.txt"
    scales_path = tmp_path / "scales.txt"
    result = run_tool(
        "time-diff",
        "--input",
        str(LILAC),
        "--reference",
        str(LILY),
        "--diff-output",
        str(diff_path),
        "--scales-output",
        str(scales_path),
    )

    assert result.returncode == 0, result.stderr
    assert diff_path.exists()
    assert diff_path.read_text(encoding="utf-8").startswith('"locomotion/idle", ')
    assert scales_path.exists()


def test_time_diff_handles_zero_duration_scale_factors(tmp_path: Path) -> None:
    names_path = tmp_path / "zero_names.txt"
    names_path.write_text('"test/zero"\n', encoding="utf-8")

    zero_input = tmp_path / "zero_input.skel"
    zero_reference = tmp_path / "zero_reference.skel"
    for source, output in ((LILAC, zero_input), (LILY, zero_reference)):
        result = run_tool(
            "create",
            "--input",
            str(source),
            "--output",
            str(output),
            "--names",
            str(names_path),
        )
        assert result.returncode == 0, result.stderr

    pairs_path = tmp_path / "pairs_to_zero.txt"
    pairs_path.write_text('"locomotion/idle", "test/zero"\n', encoding="utf-8")
    positive_reference = tmp_path / "positive_reference.skel"
    result = run_tool(
        "rename",
        "--input",
        str(LILAC),
        "--output",
        str(positive_reference),
        "--pairs",
        str(pairs_path),
    )
    assert result.returncode == 0, result.stderr

    zero_diff = tmp_path / "zero_diff.txt"
    zero_scales = tmp_path / "zero_scales.txt"
    result = run_tool(
        "time-diff",
        "--input",
        str(zero_input),
        "--reference",
        str(zero_reference),
        "--diff-output",
        str(zero_diff),
        "--scales-output",
        str(zero_scales),
    )
    assert result.returncode == 0, result.stderr
    assert '"test/zero", 1' in zero_scales.read_text(encoding="utf-8")

    inf_diff = tmp_path / "inf_diff.txt"
    inf_scales = tmp_path / "inf_scales.txt"
    result = run_tool(
        "time-diff",
        "--input",
        str(zero_input),
        "--reference",
        str(positive_reference),
        "--diff-output",
        str(inf_diff),
        "--scales-output",
        str(inf_scales),
    )
    assert result.returncode == 0, result.stderr
    assert '"test/zero", inf' in inf_scales.read_text(encoding="utf-8")

    scaled_output = tmp_path / "inf_skipped.skel"
    result = run_tool(
        "scale",
        "--input",
        str(zero_input),
        "--output",
        str(scaled_output),
        "--scales",
        str(inf_scales),
    )
    assert result.returncode == 0
    assert "factor is infinite" in result.stderr
    assert scaled_output.exists()

    zero_factor_diff = tmp_path / "zero_factor_diff.txt"
    zero_factor_scales = tmp_path / "zero_factor_scales.txt"
    result = run_tool(
        "time-diff",
        "--input",
        str(positive_reference),
        "--reference",
        str(zero_reference),
        "--diff-output",
        str(zero_factor_diff),
        "--scales-output",
        str(zero_factor_scales),
    )
    assert result.returncode == 0, result.stderr
    assert '"test/zero", 0' in zero_factor_scales.read_text(encoding="utf-8")


def test_restore_uses_explicit_source_and_target(tmp_path: Path) -> None:
    output_path = tmp_path / "restored.skel"
    result = run_tool(
        "restore",
        "--source",
        str(LILAC),
        "--target",
        str(LILY),
        "--output",
        str(output_path),
        "--names",
        str(TXTS / "names_restore.txt"),
    )

    assert result.returncode == 0, result.stderr
    assert output_path.exists()
    listed = run_tool("search", "--input", str(output_path), "--pattern", "action/heal")
    assert listed.returncode == 0
    assert listed.stdout.splitlines() == ["action/heal"]


def test_list_requires_input_and_rejects_unknown_options() -> None:
    missing_input = run_tool("list")
    assert missing_input.returncode == 2
    assert "option '--input' is required" in missing_input.stderr

    unknown_option = run_tool("list", "--unknown")
    assert unknown_option.returncode == 2
    assert "unknown option '--unknown'" in unknown_option.stderr
