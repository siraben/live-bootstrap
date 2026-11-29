.. SPDX-FileCopyrightText: 2021 Andrius Štikonas <andrius@stikonas.eu>
.. SPDX-FileCopyrightText: 2021 Paul Dersey <pdersey@gmail.com>
.. SPDX-FileCopyrightText: 2021 Samuel Tyler <samuel@samuelt.me>

.. SPDX-License-Identifier: CC-BY-SA-4.0


live-bootstrap
==============

live-bootstrap aims to build a usable operating system from as few binary
seeds as possible through a reproducible, automated process.

How do I use this?
------------------

Quick start:

Choose a mirror from https://github.com/fosslinux/live-bootstrap/wiki/Mirrors
or create your own (see Mirrors below). Pass it to ``rootfs.py`` with
``--mirror``.

Run ``./rootfs.py --help`` for instructions. The script uses host tools to
prepare the bootstrap. Even the manual steps below require external
preparation.

Without using Python:

0. Choose a mirror as above. You'll use it later without ``rootfs.py``.
1. ``git clone https://github.com/fosslinux/live-bootstrap``
2. ``git submodule update --init --recursive``
3. Choose a chroot, QEMU, or bare metal. Automating this setup means trusting
   tools outside the bootstrap.

   a. **chroot:** Create a directory where the chroot will reside, run
      ``./download-distfiles.sh``, and copy:

      * The entire contents of ``seed/stage0-posix`` into that directory.
      * All other files in ``seed`` into that directory.
      * ``steps/`` and ``distfiles/`` into that directory.

        * At least all files listed in ``steps/pre-network-sources`` must be
          copied in. All other files will be obtained from the network.
      * Run ``/bootstrap-seeds/POSIX/x86/kaem-optional-seed`` in the chroot.
        (Eg, ``chroot rootfs /bootstrap-seeds/POSIX/x86/kaem-optional-seed``).
   b. **QEMU:** Create two blank disk images.

      * Generate ``builder-hex0-x86-stage1.img`` from hex0 source:

        ``sed 's/[;#].*$//g' builder-hex0/builder-hex0-x86-stage1-hex0 | xxd -r -p``
      * Write ``builder-hex0-x86-stage1.img`` to the first image, then
        ``kernel-bootstrap/builder-hex0-x86-stage2.hex0``. Pad to the next
        sector with zeros.
      * Get distfiles with ``./download-distfiles.sh``.
      * For each file listed in part a, write a line to the disk
        ``src <size-of-file> <path-to-file>``, followed by the file's contents.

        * *Only* copy distfiles listed in ``sources`` files for ``build:`` steps
          manifested before ``improve: get_network`` into this disk.
      * To use local distfiles instead of downloading them during the bootstrap:

        * On the second image, create an MSDOS partition table and one ext3
          partition.
        * Copy ``distfiles/`` into this disk.
      * Run QEMU, with 4+G RAM, optionally SMP (multicore), both drives (in the
        order introduced above), a NIC with model E1000
        (``-nic user,model=e1000``), and ``-machine kernel-irqchip=split``.
   c. **Bare metal:** Follow the same steps as QEMU, but the disks need to be
      two different *physical* disks, and boot from the first disk.

Mirrors
-------

You can generally repackage distfiles for live-bootstrap. The bootstrap
accepts tarballs and raw files, so Git sources need to be packaged first.
Mirroring also reduces load on source servers.

If you use a mirror from https://github.com/fosslinux/live-bootstrap/wiki/Mirrors,
you may need to trust its operator.

To create a local mirror, run
``./mirror.sh path/to/mirror/dir path/to/mirror/state``.
Pass ``--mirror path/to/mirror/dir`` to ``rootfs.py``. If you don't use
``rootfs.py``, copy the files into ``distfiles/`` yourself.

To host a public mirror, run ``./mirror.sh`` or an equivalent script on a
schedule (for example, with a systemd timer or cron). Serve the mirror directory
publicly, ideally over HTTP and HTTPS.

Background
----------

Problem statement
=================

How can we build a usable Linux system from human-auditable source code that,
wherever possible, is also human-written?

* "Usable" means a modern toolchain and utilities for building more software,
  whether interactively or not.
* We judge what counts as "human-auditable" case by case, usually with strict
  criteria. See "Specific things to be bootstrapped" below.

Why is this difficult?
======================

The core of a modern Linux system is written mostly in C and C++. Compilers
for these languages are usually written in C or C++, so building them
normally requires an existing compiler.

To avoid relying on an existing toolchain, we build an initial GCC with TCC.
Before that, we bootstrap earlier compilers, including ``cc_x86``, a small C
compiler written in assembly. Along the way, we build versions of Autotools,
Guile and AutoGen that work with the toolchain available at each stage.

Why should I care?
------------------

For more on why bootstrapping matters:

-  https://bootstrappable.org
-  Trusting Trust Attack (as described by Ken Thompson)
-  https://guix.gnu.org/manual/en/html_node/Bootstrapping.html
-  Collapse of the Internet (eg CollapseOS)

Specific things to be bootstrapped
----------------------------------

GNU Guix automates bootstrapping, but many of its packages still use
non-auditable files. live-bootstrap excludes the following:

1. Binaries (apart from seed hex0, kaem, builder-hex0).
2. Any pre-generated configure scripts, or Makefile.in’s from autotools.
3. Pre-generated bison/flex parsers (identifiable through a ``.y``
   file).
4. Source code or binaries that a build system downloads and that we can't
   verify before use.
5. Software without an FSF-approved license.

How does this work?
-------------------

See ``parts.rst`` for details on each stage.

The default bootstrap starts with ``builder-hex0``, a minimal kernel written
in ``hex0`` with three self-bootstrapping stages. It runs ``stage0-posix``
(see ``seed/stage0-posix``), which builds utilities and the ``M2-Planet``
C compiler.

``stage0-posix`` runs ``after.kaem``, which starts the build of
``script-generator``. The generator reads ``steps/manifest`` and turns it into
shell scripts that run in sequence to complete the bootstrap. Each package's
build scripts are in ``steps/<pkg>``.
