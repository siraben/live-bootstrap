<!--
SPDX-FileCopyrightText: 2021 Samuel Tyler <samuel@samuelt.me>

SPDX-License-Identifier: CC-BY-SA-4.0
-->

# Development Guidelines

## Testing

Before opening a PR, test your change locally in the live environment and
verify that a full build completes. You can develop outside that environment.

## Structure

```
seed
├── seed.kaem
├── script-generator.c
├── ...
└── stage0-posix

steps
├── manifest
├── any-global-files
├── jump
│   └── linux.sh
├── improve
│   └── x.sh
├── somepackage-version
│   ├── pass1.kaem
│   ├── pass2.sh
│   ├── files
│   ├── simple-patches
│   ├── mk
│   └── patches
```

`seed` contains what is needed to run `script-generator`. `steps/manifest`
defines the bootstrap process, and each package lives in a `package-version`
directory under `steps/`.

Number build scripts in order: `pass1.sh`, `pass2.sh`, and so on. Use `.kaem`
for passes that run under kaem, such as `pass1.kaem`. Keep numbering across
both extensions: a package can't have both `pass1.kaem` and `pass1.sh`.

A package directory can contain:

- `files`: auxiliary build files distributed by live-bootstrap.
- `mk`: makefiles.
- `patches`: source patches.
- `simple-patches`: source patches in the before/after format of `simple-patch.c`.
- `*.checksums`: checksums for installed binaries and libraries. These files
  are required for early packages built with kaem and optional for others.
  If there is no `*.checksums` file, see `SHA256SUMS.pkgs`.
- Build scripts.

## Conventions

- **Patches:**
  - Use paths relative to the directory where the tarball is extracted, such
    as `coreutils-9.4/file.c` rather than `a/file.c`.
  - Begin each patch with a patch header.
- **parts.rst:** Document every package in `parts.rst`.
- **General:** Wrap prose at 80 characters where possible. Code has no line
  length limit, since enforcing one can hurt readability or be impractical in
  early bootstrap stages.
- **Licensing:**
  - Generally, the project is licensed under the GNU GPL v3.0 (or any later
    version).
  - Documentation is licensed under CC-BY-SA-4.0.
  - Patches are licensed under the license of the project which they are
    patching.
  - All files (excluding files within submodules) must comply with REUSE v3.0.

## `sources` file

The format of the sources file for a HTTP source file is:

```
<url> <checksum> [filename]
```

For a Git repository snapshot:

```
<git url> <URL to HTTP snapshot> <checksum> [filename]
```

The format of a git url must always be `git://<path to repository>~<reference>`.
`reference` is, for instance, a commit, tag or branch. Always use
Git protocol path, except for GitHub, in which `git://` is automagically
changed to `https://`.

If no HTTP snapshot exists, use `_` for the snapshot URL and supply a filename.
The checksum is for the snapshot generated with `git archive`. See `mirror.sh`
for details.

Prefer `.tar.gz`. Use full commit IDs for GitHub snapshots.

## Running a mirror

1. Mirror the files with `mirror.sh` or another tool.
2. Use a server that supports plain HTTP. HTTPS is optional.
3. Automatically update the Git repository and refresh the mirror as needed.
