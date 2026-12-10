# Migration source review

Internal source review dated 2026-12-10 at `79a255f`.

The typed client constructs a read request and checks the returned text. The Linux
provider uses an environment-selected data directory, validates ASCII folder and
path components, opens descendants relative to directory descriptors, and requires a
regular file within its text size limit.

Local checks covered Linux UTF-8, Latin-1 and NUL data, empty and missing files,
rejected paths, Lua, eight Chromium request and reply cases, and client builds for
both Android ARM ABIs.

## Open findings

### MIGRATE-1 Migration scope follows the environment and selected folder

Low severity. `client.c`, `native.c`.

The host environment supplies the data root and the caller supplies a folder under
it. Descendant path components receive lexical and descriptor-based checks. The
service has access to the regular files its host account can read within the
selected folder.

Expose the migration service only in an application context trusted to select its
legacy-data folder.

## Scope limits

The review covers the read transport and Linux provider. Consumers define how to
interpret the imported text.

[Native service source](https://git.waozi.xyz/ziran/migrate/src/commit/79a255f8337d7b3c2b79b7d61f93a6dbbc240640/native.c)
[Typed client source](https://git.waozi.xyz/ziran/migrate/src/commit/79a255f8337d7b3c2b79b7d61f93a6dbbc240640/client.c)

The manifest follow-up at `0beb4ae5098a` verified the description edit.
All other manifest fields and reviewed source fingerprints matched.
