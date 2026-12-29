# TelemetryGuard

TelemetryGuard is a C++17 telemetry health-monitoring project inspired by aerospace vehicle operations. It evaluates synthetic channel data, classifies telemetry quality, summarizes vehicle health, and exposes reusable diagnostics for timing, integrity, and signal-behavior faults.

All scenarios are synthetic and contain no operational data.

## What it demonstrates

- Defensive validation of telemetry values, timestamps, and channel configuration
- Built-in `--help` reference for inputs, outputs, gates, and exit codes
- Warning and critical limit evaluation with freshness-aware status classification
- Stable per-channel diagnostic reason codes for root-cause automation
- Version-stamped machine reports for release and incident traceability
- GO, MONITOR, and HOLD vehicle dispositions with script-friendly exit codes
- Baseline comparisons that identify channel status regressions and recoveries
- Structured transition-event streams for alerting and incident pipelines
- Health score, availability, degradation, and priority-channel reporting
- Configurable health-score SLO gates for CI and deployment automation
- Configurable telemetry-availability SLO gates for deployment decisions
- Minimum channel-count gates that detect incomplete telemetry snapshots
- Required-channel identity gates that catch missing mission-critical signals
- Version-controlled policy files for reusable deployment acceptance criteria
- Standalone policy validation with normalized JSON for CI and GitOps preflight checks
- Full input-contract preflight for CSV, baseline, policy, and required channels
- Configurable input channel ceilings for bounded memory use in automation
- Streaming CSV row-size limits that bound memory use for files and standard input
- Bounded policy and required-channel configuration ingestion
- Control-character rejection that prevents terminal and automation-log injection
- Spreadsheet-safe CSV reports for analyst review and downstream pipelines
- Atomic report-file publishing that prevents consumers from reading partial artifacts
- Output path conflict detection that protects telemetry and policy inputs
- Native GitHub Actions warnings and errors for degraded telemetry channels
- Self-contained HTML health reports for review and attachment
- SARIF 2.1.0 findings for standardized analysis and code-scanning pipelines
- Version-consistent report provenance tied to the packaged CLI release
- Per-channel limit margins and portfolio-level minimum warning headroom
- Small header-only diagnostic components with focused regression tests
- Portable CMake builds and CI across GCC, Clang, and Apple Clang
- AddressSanitizer and UndefinedBehaviorSanitizer validation in CI
- Reproducible multi-stage container image with an unprivileged runtime
- CI-built release archives with verified SHA-256 checksums

## Diagnostic coverage

TelemetryGuard includes focused analyzers for:

| Area | Diagnostics |
| --- | --- |
| Value limits | limit margin, saturation, slew rate, rate of change, step change |
| Signal behavior | bias shift, variance shift, noise floor, oscillation, flatline, frozen signal, deadband, quantization, spikes, outlier runs |
| Timing and delivery | freshness, jitter, packet gaps, dropout, timestamp drift, timestamp monotonicity |
| Data integrity | checksum integrity, sequence integrity, counter regression, stuck bits |
| Redundancy and range | sensor agreement, sensor drift, range utilization |

Each analyzer has a matching executable regression test registered with CTest.

## Build

Requirements:

- CMake 3.16 or newer
- A C++17 compiler

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Install the versioned CLI with the standard CMake install flow, or build `.tar.gz`
and `.zip` release archives with CPack:

```bash
cmake --install build --prefix ./dist
./dist/bin/telemetry_guard --version
cd build && cpack
```

The install places the executable under `bin/` and project documentation under
the platform's standard documentation directory.

Run `telemetry_guard --help` (or `-h`) for a complete command reference. It
lists every supported input, report format, deployment gate, and the stable
exit-code contract used by CI pipelines.

Every push and pull request also builds the production CPack distributions,
verifies that both archives contain a runnable versioned CLI, and publishes the
`.tar.gz`, `.zip`, `SHA256SUMS`, and SPDX 2.3 JSON software bill of materials as
a GitHub Actions artifact for 30 days. Checksums and the container-derived SBOM
metadata and package inventory are verified before the artifact can be uploaded,
giving release consumers a machine-readable record for supply-chain review.
CI also creates a signed SLSA build-provenance attestation for every archive,
checksum file, and SBOM. After downloading an artifact, verify its repository
and workflow identity with `gh attestation verify <file> --repo tabithaz/TelemetryGuard`.

## Container

Build the production image and stream a telemetry snapshot through it without
copying data into the container:

```bash
docker build -t telemetry-guard .
docker run --rm -i telemetry-guard \
  --csv - --json --fail-on never < examples/readings.csv
```

The multi-stage build keeps compilers and CMake out of the final image. The
runtime uses an unprivileged numeric user, accepts every existing CLI option,
and reports the installed version when started without arguments.

## Portfolio demo: compare two synthetic snapshots

The supplied demo fixtures are entirely fictional. The baseline has four
healthy channels; the current snapshot includes an out-of-range temperature
and stale battery measurement.

```bash
./build/telemetry_guard --csv examples/demo-current.csv \
  --baseline examples/demo-baseline.csv --html --output demo-report.html --fail-on never
./build/telemetry_guard --csv examples/demo-current.csv \
  --baseline examples/demo-baseline.csv --events --fail-on never
```

Open `demo-report.html` to review the health disposition and channel-level
diagnostic reasons. The events command emits machine-readable regressions.
For a real gate, omit `--fail-on never` or set `--fail-on hold`: the process
returns a nonzero status if HOLD criteria are met.

## Run the synthetic vehicle health check

```bash
./build/telemetry_guard
```

Run your own synthetic snapshot with `./build/telemetry_guard --csv examples/readings.csv`.
The CSV header must match the example exactly. Each row has a channel name, reading,
warning bounds, critical bounds, unit, age, warning age, and maximum age. Use `NA`
for a missing reading. Fields may use standard CSV double-quote escaping, so channel
names and units can contain commas and literal quotes. A malformed or unterminated quoted
field returns exit code 3 with a line number; GO, MONITOR, and HOLD still return
0, 1, and 2 respectively.
Channel names must be unique and cannot be blank or padded with whitespace;
channel names, units, and required-channel policies also cannot contain ASCII
control characters. Channel names, required channel names, and units must be valid UTF-8 for machine-readable reports, and units must not be blank. Invalid input is rejected before any report or metrics are emitted.
Policy and required-channel configuration lines are limited to 65,536 bytes,
and each file accepts at most 10,000 active entries. Oversized configuration is
rejected before telemetry evaluation or report output.

Validate an entire input contract without running health gates or producing a
report. `--validate-input` checks CSV structure and limits, baseline
compatibility, policy syntax, and required-channel presence, then emits a
schema-versioned JSON summary for CI preflight jobs:

```bash
./build/telemetry_guard --validate-input --csv examples/readings.csv \
  --policy examples/mission-critical.policy
```

Compare a current telemetry snapshot with a previous snapshot using `--baseline`.
Both files must contain the same channel identities. Human, JSON, NDJSON, and
Prometheus outputs report regressions, recoveries, and unchanged channels.
Units, warning and critical limits, and freshness thresholds must also match;
configuration drift is rejected before output so status changes are not
calculated across incompatible telemetry definitions:

```bash
./build/telemetry_guard --csv current.csv --baseline previous.csv --json --fail-on never
```

Use `--events` with a baseline to emit only actionable status changes as
newline-delimited JSON. Unchanged channels are suppressed, each transition
records its direction and previous/current state, and a final summary reports
the regression and recovery totals:

```bash
./build/telemetry_guard --csv current.csv --baseline previous.csv --events --fail-on never
```

Add `--margin-drop-percent` to surface predictive events before a channel's
status changes. TelemetryGuard compares normalized warning-limit headroom and
emits a `margin_regression` event when the drop reaches the configured
percentage-point threshold. Status transitions take precedence, so each
channel emits at most one event per comparison:

```bash
./build/telemetry_guard --csv current.csv --baseline previous.csv --events \
  --margin-drop-percent 25 --fail-on never
```

Use `--csv -` to read the same format from standard input. This supports direct
pipeline integration without an intermediate file and works with every output mode:

```bash
cat examples/readings.csv | ./build/telemetry_guard --csv - --json
```

TelemetryGuard accepts at most 10,000 channels in each current or baseline CSV
by default, bounding memory use for files and standard input. Use
`--max-input-channels` to apply a tighter deployment-specific ceiling. Inputs
over the limit fail atomically with exit code 3 before any report is emitted:

```bash
./build/telemetry_guard --csv readings.csv --max-input-channels 500 --json
```

Each CSV row is also limited to 65,536 bytes by default, preventing a malformed
file or stdin producer from bypassing the channel ceiling with one oversized
record. Use `--max-row-bytes` to enforce a tighter ingestion boundary; the same
limit applies to current and baseline inputs:

```bash
./build/telemetry_guard --csv readings.csv --max-row-bytes 4096 --json
```

Emit a standard JUnit XML report for CI systems that can publish test results:

```bash
./build/telemetry_guard --csv examples/readings.csv --junit --fail-on never \
  > telemetry-health.xml
```

Each channel becomes a test case, every non-nominal status becomes a failure,
and suite properties record the health score, health band, availability, and
final disposition. The existing `--fail-on` policy still controls the process
exit code independently of the report.

Use `--github-annotations` in GitHub Actions to surface degraded channels
directly in the workflow log. Warning and aging states create warning
annotations, HOLD-triggering states create errors, and a final notice records
the disposition, health score, and blocking-issue count. Workflow-command
characters in channel names and units are escaped safely:

```bash
./build/telemetry_guard --csv examples/readings.csv --github-annotations
```

Generate a polished, self-contained HTML health report that can be opened in a
browser or attached to an incident record without JavaScript or external assets:

```bash
./build/telemetry_guard --csv examples/readings.csv --html --fail-on never \
  > telemetry-health.html
```

The report includes the disposition, health score, availability, blocking-issue
count, priority channel, and a color-coded channel table. The existing
`--fail-on` policy still controls the process exit code.

Emit SARIF 2.1.0 for code-scanning and standardized static-analysis tooling:

```bash
./build/telemetry_guard --csv examples/readings.csv --sarif --fail-on never \
  > telemetry-health.sarif
```

Each degraded channel becomes a finding with a stable TelemetryGuard rule ID,
warning or error severity, status, value, unit, and age. Nominal channels are
omitted, while the run records the overall disposition and policy exit code.

Add `--json` to emit machine-readable channel results and the complete health
summary instead of the formatted report:

```bash
./build/telemetry_guard --csv examples/readings.csv --json
```

Missing or non-finite values are represented as JSON `null`. The command keeps
the same GO, MONITOR, HOLD, and input-error exit codes, which makes the JSON mode
usable in CI checks and monitoring pipelines without parsing presentation text.
JSON, NDJSON, transition-event, JUnit, Prometheus, and SARIF outputs include the
compiled CLI version so stored reports remain traceable to their producer. They
also publish report schema version `1`, allowing downstream parsers and
dashboards to reject or migrate incompatible report shapes explicitly.
Every channel also includes a stable `reason` such as
`value_above_critical_maximum`, `age_above_maximum`, or `missing_value`, so
automation can distinguish the cause of two channels with the same status.

Use `--ndjson` for streaming pipelines and log shippers. It writes one JSON
record per channel followed by a final summary record, so consumers can process
results incrementally without buffering the full report:

```bash
cat examples/readings.csv | ./build/telemetry_guard --csv - --ndjson --fail-on never
```

Write any report mode directly to an artifact with `--output`. The report is
kept off standard output, input failures do not replace the destination, and
the process still returns the configured GO, MONITOR, or HOLD policy exit code:

```bash
./build/telemetry_guard --csv examples/readings.csv --html \
  --output telemetry-health.html --fail-on never
```

Use `--report-csv` to export one row per channel plus a final health-summary
row for spreadsheet review or data pipelines. Text fields that begin with
spreadsheet formula characters are neutralized, missing numeric values remain
empty, and the configured exit policy still controls the process result:

```bash
./build/telemetry_guard --csv examples/readings.csv --report-csv \
  --output telemetry-health.csv --fail-on never
```

Choose how health states affect automation with `--fail-on monitor|hold|never`.
The default, `monitor`, preserves the strict exit codes in the table below.
`hold` allows MONITOR reports to exit successfully while HOLD still fails, and
`never` returns success for every valid health report. Input errors always return
exit code 3 regardless of this policy.

```bash
./build/telemetry_guard --csv examples/readings.csv --json --fail-on hold
```

Enforce a minimum acceptable health score with `--min-health-score 0-100`.
If the calculated score falls below the threshold, the reported disposition is
promoted to HOLD and the normal `--fail-on` policy determines the exit code.
Structured outputs include the configured threshold and whether the gate passed;
Prometheus output exports both values as gauges:

```bash
./build/telemetry_guard --csv examples/readings.csv --json --min-health-score 90
```

Enforce a minimum percentage of available channels with `--min-availability`.
Stale, missing, invalid-timestamp, and configuration-error channels count as
unavailable. A failed SLO promotes the disposition to HOLD, while `--fail-on`
controls the exit code. JSON, NDJSON, transition-event, JUnit, GitHub annotation,
Prometheus, and human reports expose the configured target and gate result.

```bash
./build/telemetry_guard --csv examples/readings.csv --json \
  --min-availability 99.9 --fail-on hold
```

Detect silently truncated snapshots with `--min-channels`. If fewer channels
arrive than the configured floor, TelemetryGuard promotes the disposition to
HOLD even when every received value is nominal. Human, JSON, NDJSON,
transition-event, JUnit, GitHub annotation, and Prometheus reports expose the
expected count and whether the completeness gate passed.

```bash
./build/telemetry_guard --csv examples/readings.csv --json \
    --min-channels 8 --fail-on hold
```

Require specific critical signals with repeatable `--require-channel` options.
This catches a missing named channel even when the snapshot still satisfies its
minimum count. A missing requirement promotes the disposition to HOLD and is
reported in JSON, NDJSON, JUnit, GitHub annotations, Prometheus, and human output.

```bash
./build/telemetry_guard --csv examples/readings.csv --json \
  --require-channel "Altitude" --require-channel "Battery Voltage"
```

For larger deployments, store the required signal inventory in source control and
load it with `--require-channels-file`. The manifest uses one exact channel name
per line; blank lines and lines beginning with `#` are ignored. File entries can
be combined with `--require-channel`, and duplicates are rejected so the policy
remains unambiguous.

```text
# flight-critical channels
Altitude
Battery Voltage
Guidance Quality
```

Combine deployment gates in a version-controlled policy with `--policy`.
Command-line values override scalar policy settings, while required channels
from both sources are merged and checked for duplicates. Unknown keys,
duplicate scalar keys, and invalid values fail closed with the policy line number.

```bash
./build/telemetry_guard --csv examples/readings.csv \
  --baseline examples/readings.csv --json \
  --policy examples/mission-critical.policy
```

```text
min_health_score=90
min_availability=99.9
min_channels=8
max_regressions=0
fail_on=hold
required_channel=Altitude
required_channel=Battery Voltage
```

`max_regressions` requires a baseline, just like the corresponding command-line
option. The remaining supported keys are usable for single-snapshot checks.

Validate a policy before deployment without loading telemetry by running
`--check-policy`. A valid file returns normalized JSON and exit code 0. Invalid,
unknown, duplicate, or unreadable configuration returns exit code 3 with the
policy line number when available, making the command suitable for CI preflight.

```bash
./build/telemetry_guard --check-policy examples/mission-critical.policy
```

```bash
./build/telemetry_guard --csv examples/readings.csv --json \
  --require-channels-file config/required-channels.txt --fail-on hold
```

When comparing a baseline, enforce a channel-regression budget with
`--max-regressions`. Exceeding the budget promotes the disposition to HOLD,
while `--fail-on` still controls the process exit policy. JSON, NDJSON, event,
JUnit, GitHub annotation, and Prometheus outputs expose the gate result:

```bash
./build/telemetry_guard --csv current.csv --baseline previous.csv --json \
  --max-regressions 0
```

Use `--prometheus` instead of `--json` to emit Prometheus exposition text for
direct ingestion by monitoring infrastructure:

```bash
./build/telemetry_guard --csv examples/readings.csv --prometheus
```

The metrics include health score, availability, degradation, per-status channel
counts, blocking issues, minimum warning-limit headroom, and a one-hot
GO/MONITOR/HOLD disposition. This mode
keeps the same disposition exit codes and can feed Prometheus alerts or Grafana
dashboards without parsing the human-readable report.

The built-in scenario reports channel statuses followed by a mission-style summary:

```text
Nominal readings: 2
Warnings: 1
Critical alerts: 1
Aging readings: 1
Stale readings: 1
Missing readings: 1
Invalid timestamps: 1
Vehicle disposition: HOLD
```

The executable returns an exit code matching the final disposition:

| Disposition | Exit code | Meaning |
| --- | ---: | --- |
| `GO` | 0 | All monitored telemetry is nominal |
| `MONITOR` | 1 | At least one warning or aging condition is present |
| `HOLD` | 2 | A blocking condition is present |

Blocking conditions include critical values, stale or missing data, invalid timestamps, and invalid channel configuration.

## Run the test suite

```bash
ctest --test-dir build --output-on-failure
```

The suite covers the end-to-end synthetic health check plus every reusable diagnostic component. The GitHub Actions workflow builds and tests release configurations on Linux and macOS, treats compiler warnings as errors, and runs the Linux suite with address and undefined-behavior sanitizers.

## Project structure

```text
.
├── src/
│   ├── main.cpp                 # synthetic health-check application
│   └── *.hpp                    # reusable telemetry diagnostics
├── tests/
│   ├── *_test.cpp               # focused diagnostic regression tests
│   └── synthetic_health_check.cmake
├── .github/workflows/build.yml  # compiler matrix and sanitizer CI
└── CMakeLists.txt
```

## Design notes

The command-line application assigns the most severe applicable state to each channel. Configuration errors and unavailable data are checked before normal limit evaluation so an invalid reading cannot be mistaken for nominal telemetry. For finite readings with valid limits, it also runs the reusable limit-margin diagnostic and reports distance to the nearest warning and critical boundary plus normalized warning headroom. The summary then aggregates those states into availability, degradation, health score, minimum headroom, priority channel, and final disposition.

The reusable analyzers are intentionally small and dependency-free. This keeps them easy to test in isolation and makes their behavior explicit enough for systems-oriented code review.

## Historical series monitoring

Analyze interleaved historical readings using five existing diagnostics in one
CLI invocation (sequence loss, timing gaps, flatline duration, spikes and rapid
change). The bundled example contains synthetic nominal and degraded channels.

```sh
./build/telemetry_guard --series examples/demo-series.csv --fail-on never
./build/telemetry_guard --series examples/demo-series.csv --expected-interval 1 --max-rate 10
```

Input columns: `channel,timestamp_seconds,sequence,value`. Each channel needs
at least three finite samples with strictly increasing timestamps and sequence
numbers; different channels can be interleaved. Nonnegative timestamps and
sequence numbers, and absolute values, are bounded to 10^12. Input is limited to
100,000 rows, 10,000 channels and 65,536 bytes per line. Use `--series -` for stdin.

The JSON output contains per-channel diagnostic results and an overall
NOMINAL/DEGRADED status. Defaults are a one-second expected interval, maximum
rate of 10 units/sec, zero flatline tolerance, three-second maximum flatline,
and 1% loss threshold. Timing gaps use intervals greater than twice the expected
interval and a 10% gap-rate threshold; spike detection uses the existing
median-based detector. Set `--flatline-tolerance`, `--flatline-seconds` and
`--max-loss-percent` to adapt the thresholds to your signal. The default
`--fail-on degraded` gives exit 1 for degraded data, 0 for nominal data;
`--fail-on never` only changes that quality-gate exit behavior. Invalid input
returns 3 with no partial report. Series mode is independent of the snapshot
GO/MONITOR/HOLD gate; it is an offline diagnostic, not a safety certification.

## Next milestones

- Expand the series pipeline to additional independent diagnostics and per-channel policies
- Emit structured event logs for downstream analysis
