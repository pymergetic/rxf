"""The old floor: quarantine.

Everything here implements the PRE-caps architecture (arena/, object/,
ids/, bootstrap/, schema/, the old __bind__.cpp) and predates the
current design docs (docs/specs/architecture/). It stays only until the
new reader/writer passes the tests, then goes.

Nothing in the new tree imports this package. It exists so the old
tests and the old build_ext can still run during the migration.
"""
