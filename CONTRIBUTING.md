# Contributing

## Local checks

Run the same validation commands as CI from the repository root with
Python 3 and `g++` on your path.

```sh
python -c "import json; json.load(open('library.json'))"
python scripts/generate_version.py check
python scripts/check_idf_example_contract.py
python scripts/run_host_tests.py
git diff --check
```

For firmware changes, build both targets following the [Arduino instructions](README.md)
and [native ESP-IDF guide](docs/IDF_PORT.md). On Windows use
`.\scripts\pio.cmd run -e cli_esp32s3 -e cli_esp32s2`. Other hosts use
`pio run -e cli_esp32s3 -e cli_esp32s2`. Keep the command lists in both
examples and the contract checker in sync.

## Guidelines

### Code Style
- Follow existing code style (see `.clang-format`)
- Use `constexpr` instead of macros for constants
- Prefer explicit over implicit
- No heap allocations in steady-state library code

### Commits
- Use [Conventional Commits](https://www.conventionalcommits.org/) format:
  - `feat:` new feature
  - `fix:` bug fix
  - `docs:` documentation only
  - `refactor:` code change that neither fixes a bug nor adds a feature
  - `test:` adding or updating tests
  - `chore:` maintenance tasks

### Pull Requests
- Keep PRs focused (one feature/fix per PR)
- Update documentation if needed
- Add changelog entry under `[Unreleased]`
- Ensure CI passes

### What We Accept
- Bug fixes
- Documentation improvements
- Performance improvements (with benchmarks)
- New examples (if they demonstrate a common use case)

### What We Probably Won't Accept
- Breaking API changes without discussion
- Heavy dependencies
- Platform-specific code in the library core
- Features that add heap allocations in steady state

## Questions?

Use [GitHub Issues](https://github.com/janhavelka/SystemChrono/issues) for
questions and bugs. Follow the [security policy](SECURITY.md) for private reports.
