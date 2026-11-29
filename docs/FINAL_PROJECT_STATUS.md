# GnomeAssembler final project status

**Release status:** Version 1.0.0 implementation complete  
**Latest release commit:** `6f11337 feat: complete BLAST identification and release hardening`  
**Repository branch:** `main`

## Project purpose

GnomeAssembler is a Windows-focused C++17 application for de novo assembly of small, single-virus genomes from Phred+33 FASTQ input. It provides both a Qt 6 Widgets GUI and a reproducible command-line workflow. The core pipeline is independent of Qt so both interfaces use the same cleaning, graph, assembly, verification, reporting, and optional local identification logic.

## Completed work

### Milestone 1: FASTQ cleaning and foundation

- Typed cleaning configuration and command-line parsing.
- Streaming FASTQ reader with record validation, DNA validation, Phred+33 handling, and useful parse errors.
- Optional exact 5' and 3' adapter removal.
- 3' quality trimming and minimum surviving-read-length filtering.
- Cleaned FASTQ, cleaned FASTA, and deterministic cleaning-summary output.
- Qt GUI controls for input, output, adapters, and cleaning thresholds.
- Unit tests for parsing, quality boundaries, adapters, filtering, and summary behavior.

### Milestone 2: k-mers and de Bruijn graph construction

- Fixed-length DNA k-mer extraction, counting, abundance filtering, and statistics.
- Directed de Bruijn graph construction from retained k-mers.
- Node degrees, multiplicities, connected components, tips, branches, and Eulerian classification.
- Deterministic graph dump output.
- GUI k-mer controls and background graph execution.
- Hand-worked k-mer and graph unit tests.

### Milestone 3: traversal and contig assembly

- Iterative, deterministic Hierholzer traversal.
- Eulerian path and cycle support.
- Linear and circular contig spelling.
- Circular contigs omit the duplicated closing `(k-1)` suffix and are explicitly labeled circular.
- K-mer multiplicity is handled as parallel graph edges.
- Clear disconnected/non-Eulerian graph diagnostics.
- `assemble` CLI command and contig FASTA output.
- GUI **Assemble Contigs** action using the shared core pipeline.
- Unit tests for linear assembly, circular assembly, parallel edges, and invalid graphs.

### Milestone 4: verification and reports

- Edge-use verification against retained graph-edge multiplicity.
- Read coverage verification against contigs and reverse complements.
- Circular-boundary and multi-wrap circular-read coverage support.
- Assembly completeness status, warnings, contig count, total length, longest contig, N50, and read-coverage percentage.
- Deterministic text and JSON assembly reports.
- GUI log displays the same report; **Open Output Folder** action is available.
- Unit tests for complete, incomplete, reverse-complement, and circular-boundary cases.

### Milestone 5: optional local BLAST+ identification

- Optional CLI and GUI settings for a local `blastn` executable and a local formatted nucleotide database prefix.
- Validation for executable path and BLAST database artifacts before invocation.
- Windows process invocation with a fixed argument vector; no shell-string construction and no automatic downloads.
- Tabular BLAST output parsing with identity and query-coverage thresholds.
- Deterministic best-hit selection: bit score, then e-value, identity, coverage, subject ID, and query ID.
- Raw tabular results plus text/JSON identification reports.
- Identification failure is explicit and does not delete or invalidate completed assembly outputs.
- Unit tests for saved tabular result parsing, thresholding, ranking, malformed output, and unavailable-path errors.

### Milestone 6: hardening and submission readiness

- Project version set to `1.0.0`.
- Build, GUI, CLI, BLAST+, data-provenance, limitation, and reproducibility guidance in [USER_GUIDE.md](USER_GUIDE.md).
- Simulated circular-virus FASTQ fixture and complete pipeline integration test.
- Debug and Release builds compiled and tested during final verification.
- README and implementation plan updated to show all milestones as complete.

## Output artifacts

For a successful `assemble --output results\\sample` run, the pipeline can create:

- `sample.graph-dump.txt` — deterministic graph structure and diagnostics.
- `sample.contigs.fasta` — assembled linear/circular contigs.
- `sample.assembly-report.txt` — human-readable completeness and metric report.
- `sample.assembly-report.json` — machine-readable assembly report.
- `sample.blast-results.tsv` — raw local BLAST+ tabular output, when BLAST is configured.
- `sample.blast-report.txt` — human-readable identification status, when BLAST is requested.
- `sample.blast-report.json` — machine-readable identification status, when BLAST is requested.

The cleaning-only command also produces cleaned FASTQ, cleaned FASTA, and a cleaning summary.

## Final verification completed

- Debug build completed successfully.
- Release build completed successfully.
- Cleaning, graph, assembly, verification, BLAST parser, and integration tests passed in both configurations.
- The simulated circular-virus CLI run produced one circular contig, consumed all retained graph edges, and reported 100% cleaned-read coverage.
- A BLAST-unavailable CLI run retained assembly results and produced an explicit `not identified` report.

## Known limitations

- The intended target is small, single-virus datasets; it is not a metagenome, diploid/polyploid, large-genome, or repeat-resolution assembler.
- The current assembly stage requires a single connected Eulerian graph for a complete contig. Complex or disconnected graphs are diagnosed rather than partially assembled into multiple heuristic contigs.
- A complete internal report means retained reads and graph edges are represented. It is not an independent biological validation.
- BLAST identification depends on a user-installed Windows `blastn` executable and a user-provided, preformatted local database. No external database is bundled or downloaded.
- Synthetic tracked fixtures validate behavior only; they are not real sequencing datasets or biological performance benchmarks.
- The GUI is covered by construction-level smoke checks. Final visual usability validation should be performed manually on the target Windows/Qt deployment environment.

## Remaining optional follow-up work

The planned six milestones are complete. The following are enhancements rather than unfinished milestone requirements:

1. Run an end-to-end benchmark using a documented real viral dataset, such as phiX174, with recorded provenance and expected outcome.
2. Add graph simplification techniques such as tip clipping, bubble handling, and stronger repeat/ambiguity reporting.
3. Support multi-contig extraction for non-Eulerian or disconnected components while preserving conservative completeness claims.
4. Add automated tests using a controlled mock `blastn` executable to exercise process invocation in addition to the existing saved-tabular parser tests.
5. Produce packaged Windows distributions with Qt deployment tooling and optionally a CI workflow for Debug/Release builds.
6. Add richer GUI progress reporting, cancellation, and a dedicated report view.

## Reproducibility record

For every biological run, retain:

- Input FASTQ source, provenance, and checksum.
- Program version and Git commit.
- Full command line or GUI settings.
- Cleaning thresholds, k-mer length, and abundance threshold.
- BLAST executable version, database source/date, database prefix, and identification thresholds when used.
- Generated graph, contigs, reports, and raw BLAST tabular output.

See [USER_GUIDE.md](USER_GUIDE.md) for build and workflow instructions.
