# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

{
  description = "EF2000 Linux original-code main-menu port and reverse-engineering tools";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  # Optional user-supplied EF2000 installation (directory with _EF2000.EXE).
  # The placeholder is used unless overridden:
  #   nix run .#ef2000-hybrid --override-input ef2000 path:/path/to/EF2000
  # Note: a flake input is copied into the (world-readable) Nix store.
  inputs.ef2000 = { url = "path:./nix/no-game"; flake = false; };

  outputs = { self, nixpkgs, ef2000 }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
      inherit (pkgs) lib;
      python = pkgs.python3.withPackages (p: [ p.unicorn ]);
      ghidraHome = "${pkgs.ghidra}/lib/ghidra";
      watcom = pkgs.open-watcom-v2;
      watcomCompat = pkgs.open-watcom-bin;
      versionBase = lib.fileContents ./VERSION;
      gitRev = self.shortRev or self.dirtyShortRev or "dirty";
      version =
        if lib.hasInfix "-dev" versionBase
        then "${versionBase}.${toString (self.revCount or 0)}+g${gitRev}"
        else versionBase;
      # The OpenGL port. Every other target builds without these files, so
      # the faithful decompilation cannot come to depend on them.
      modernFiles = lib.fileset.unions [ ./modern ./decomp/modern ];
      allFiles = lib.fileset.unions [
        ./runtime ./tools ./tests ./probes ./docs ./data ./dev ./decomp ./CMakeLists.txt ./README.md
        ./VERSION ./LICENSES ./REUSE.toml ./TODO.md ./.gitignore ./flake.nix ./flake.lock
      ];
      source = lib.fileset.toSource {
        root = ./.;
        fileset = lib.fileset.difference allFiles modernFiles;
      };
      completeSource = lib.fileset.toSource {
        root = ./.;
        fileset = lib.fileset.union allFiles modernFiles;
      };
      modernSource = lib.fileset.toSource {
        root = ./.;
        fileset = lib.fileset.unions [
          modernFiles ./runtime ./tools ./decomp ./LICENSES
        ];
      };
      windowsFor = target: crossPkgs: import ./nix/windows.nix {
        inherit pkgs crossPkgs target version source;
      };
      win64 = windowsFor "win64" pkgs.pkgsCross.mingwW64;
      win32 = windowsFor "win32" pkgs.pkgsCross.mingw32;
      package = pkgs.stdenv.mkDerivation {
        pname = "ef2000";
        inherit version;
        src = source;

        nativeBuildInputs = [ python pkgs.makeWrapper ];
        buildInputs = [ pkgs.unicorn pkgs.openssl pkgs.sdl3 ];
        # Guest transitions do not provide host TLS for stack canaries; the
        # freestanding harness also needs its linker script's fixed addresses.
        hardeningDisable = [ "pic" "stackprotector" "fortify" "fortify3" ];

        buildPhase = ''
          runHook preBuild
          commonFlags="-std=c11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -fno-builtin"
          mkdir -p objects/native64 objects/qemu
          for backend in native64 qemu; do
            if [ "$backend" = native64 ]; then
              width=64
              defines="-D_GNU_SOURCE -DEF_NATIVE64"
              entry=runtime/native64.S
            else
              width=32
              defines=""
              entry=runtime/entry.S
            fi
            $CC -m$width $commonFlags $defines -c runtime/startup.c -o objects/$backend/startup.o
            $CC -m$width $commonFlags $defines -c runtime/x32.c -o objects/$backend/x32.o
            as --$width -I runtime "$entry" -o objects/$backend/entry.o
            as --$width -I runtime --defsym CHECK_SEGMENT_LIMIT=1 "$entry" -o objects/$backend/entry-limit.o
          done
          # Static Unicorn 2.1.4 needs GNU ld's GOTPCRELX relaxation disabled;
          # keeping the flag with shared Unicorn avoids diverging link recipes.
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror -Wl,--no-relax -DEF_UNICORN_SDL3 \
            runtime/unicorn_cpp.cpp runtime/dos_drive.cpp runtime/cd_audio.cpp runtime/real_mode_cpu.cpp \
            runtime/sb16_probe.cpp runtime/sound_blaster.cpp runtime/isa_audio.cpp \
            runtime/pcm_audio.cpp runtime/wav_capture.cpp \
            -lunicorn -lcrypto -lSDL3 \
            -o objects/ef2000-unicorn-cpp
          runHook postBuild
        '';

        installPhase = ''
          runHook preInstall
          mkdir -p "$out/bin" "$out/lib/ef2000" "$out/libexec/ef2000" \
            "$out/share/doc/ef2000" "$out/share/licenses/ef2000" \
            "$out/share/ef2000" "$out/share/applications" "$out/share/metainfo" \
            "$out/share/man/man6" "$out/share/icons/hicolor/scalable/apps"
          cp -r objects/native64 objects/qemu "$out/lib/ef2000/"
          cp objects/ef2000-unicorn-cpp "$out/bin/ef2000-unicorn-cpp"
          ln -s ef2000-unicorn-cpp "$out/bin/ef2000-unicorn"
          cp -r runtime tools probes "$out/libexec/ef2000/"
          cp VERSION "$out/libexec/ef2000/"
          cp -r docs README.md TODO.md VERSION "$out/share/doc/ef2000/"
          cp LICENSES/GPL-3.0-or-later.txt "$out/share/licenses/ef2000/"
          cp LICENSES/GPL-3.0-linking-exception.txt "$out/share/licenses/ef2000/"
          cp LICENSES/CC0-1.0.txt "$out/share/licenses/ef2000/"
          cp LICENSES/LicenseRef-EF2000-Derived.txt "$out/share/licenses/ef2000/"
          mkdir -p "$out/libexec/ef2000/decomp/include" \
            "$out/libexec/ef2000/decomp/symbols"
          cp decomp/include/ef_abi.h "$out/libexec/ef2000/decomp/include/"
          cp decomp/symbols/functions.tsv decomp/symbols/globals.tsv \
            decomp/symbols/signatures.tsv \
            decomp/symbols/hybrid-exclude.tsv "$out/libexec/ef2000/decomp/symbols/"
          cp data/ef2000.desktop "$out/share/applications/ef2000.desktop"
          cp data/io.github.grumbel.ef2000.metainfo.xml \
            "$out/share/metainfo/io.github.grumbel.ef2000.metainfo.xml"
          cp data/ef2000.6 "$out/share/man/man6/ef2000.6"
          cp data/icons/ef2000.svg "$out/share/icons/hicolor/scalable/apps/ef2000.svg"
          cp data/icons/ef2000.bmp "$out/share/ef2000/ef2000.bmp"
          # Install each expected size explicitly so the layout check validates
          # the same paths the package promises to ship.
          for size in 16x16 32x32 48x48 64x64 128x128 256x256; do
            install -Dm644 "data/icons/hicolor/$size/apps/ef2000.png" \
              "$out/share/icons/hicolor/$size/apps/ef2000.png"
          done

          makeWrapper ${python}/bin/python3 "$out/bin/ef2000" \
            --add-flags "$out/libexec/ef2000/tools/run_startup.py" \
            --add-flags "--runtime-objects $out/lib/ef2000" \
            --set EF2000_VERSION ${lib.escapeShellArg version} \
            --set EF2000_SDL_LIBRARY ${pkgs.sdl3}/lib/libSDL3.so \
            --set EF2000_ICON_BMP "$out/share/ef2000/ef2000.bmp" \
            --prefix PATH : ${lib.makeBinPath [ pkgs.binutils pkgs.qemu-user ]}
          makeWrapper ${python}/bin/python3 "$out/bin/ef2000-unicorn-probe" \
            --add-flags "$out/libexec/ef2000/tools/unicorn_backend.py" \
            --set EF2000_SDL_LIBRARY ${pkgs.sdl3}/lib/libSDL3.so \
            --set EF2000_ICON_BMP "$out/share/ef2000/ef2000.bmp"
          makeWrapper ${python}/bin/python3 "$out/bin/ef2000-unicorn-py" \
            --add-flags "$out/libexec/ef2000/tools/unicorn_app.py" \
            --set EF2000_VERSION ${lib.escapeShellArg version} \
            --set EF2000_SDL_LIBRARY ${pkgs.sdl3}/lib/libSDL3.so \
            --set EF2000_ICON_BMP "$out/share/ef2000/ef2000.bmp"
          ln -s ef2000 "$out/bin/ef2000-startup"
          makeWrapper ${pkgs.python3}/bin/python3 "$out/bin/ef2000-inspect" \
            --add-flags "$out/libexec/ef2000/tools/inspect_exe.py"
          makeWrapper ${pkgs.python3}/bin/python3 "$out/bin/ef2000-extract" \
            --add-flags "$out/libexec/ef2000/tools/extract_image.py"
          makeWrapper ${pkgs.python3}/bin/python3 "$out/bin/ef2000-probe-entry" \
            --add-flags "$out/libexec/ef2000/tools/probe_entry.py" \
            --prefix PATH : ${lib.makeBinPath [ pkgs.qemu-user ]}
          makeWrapper ${pkgs.python3}/bin/python3 "$out/bin/ef2000-reference" \
            --add-flags "$out/libexec/ef2000/tools/reference_run.py" \
            --prefix PATH : ${lib.makeBinPath [ pkgs.binutils pkgs.dosbox-x ]}
          makeWrapper ${pkgs.python3}/bin/python3 "$out/bin/ef2000-read-x32-probe" \
            --add-flags "$out/libexec/ef2000/tools/read_x32_probe.py"
          runHook postInstall
        '';

        meta = {
          description = "Original-code EF2000 main-menu port";
          platforms = [ system ];
          mainProgram = "ef2000";
          license = lib.licenses.gpl3Plus;
        };
      };
      unitTests = pkgs.stdenv.mkDerivation {
        pname = "ef2000-unit-tests";
        inherit version;
        src = source;

        nativeBuildInputs = [ python ];
        buildInputs = [ pkgs.unicorn pkgs.openssl ];
        hardeningDisable = package.hardeningDisable;
        dontConfigure = true;

        buildPhase = ''
          runHook preBuild
          mkdir -p objects
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror -Wl,--no-relax \
            tests/unicorn_x87_smoke.cpp -lunicorn \
            -o objects/ef2000-unicorn-x87-smoke
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/dos_clock_test.cpp -o objects/ef2000-dos-clock-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/dos_drive_test.cpp runtime/dos_drive.cpp \
            -o objects/ef2000-dos-drive-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/bios_disk_test.cpp \
            -o objects/ef2000-bios-disk-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror -Wl,--no-relax \
            tests/real_mode_cpu_test.cpp runtime/real_mode_cpu.cpp runtime/sb16_probe.cpp \
            runtime/sound_blaster.cpp runtime/isa_audio.cpp \
            -lunicorn \
            -o objects/ef2000-real-mode-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror -Wl,--no-relax \
            tests/original_sound_driver_test.cpp runtime/real_mode_cpu.cpp \
            runtime/sb16_probe.cpp runtime/sound_blaster.cpp runtime/isa_audio.cpp \
            -lunicorn -lcrypto \
            -o objects/ef2000-original-sb16-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/cd_audio_test.cpp runtime/cd_audio.cpp \
            -o objects/ef2000-cd-audio-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/sb16_probe_test.cpp runtime/sb16_probe.cpp \
            -o objects/ef2000-sb16-probe-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/isa_audio_test.cpp runtime/isa_audio.cpp \
            -o objects/ef2000-isa-audio-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/sound_blaster_test.cpp runtime/sound_blaster.cpp runtime/isa_audio.cpp \
            runtime/sb16_probe.cpp \
            -o objects/ef2000-sound-blaster-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/pcm_audio_test.cpp runtime/pcm_audio.cpp \
            -o objects/ef2000-pcm-audio-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/wav_capture_test.cpp runtime/wav_capture.cpp \
            -o objects/ef2000-wav-capture-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/ef2000_highscores_test.cpp runtime/ef2000_highscores.cpp \
            -o objects/ef2000-highscores-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/ef2000_mission_layout_test.cpp runtime/ef2000_mission_layout.cpp \
            -o objects/ef2000-mission-layout-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/gamepad_profile_test.cpp \
            -o objects/ef2000-gamepad-profile-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/overlay_windows_test.cpp \
            -o objects/ef2000-overlay-windows-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/host_shortcuts_test.cpp \
            -o objects/ef2000-host-shortcuts-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/nine_slice_test.cpp \
            -o objects/ef2000-nine-slice-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/overlay_skin_test.cpp \
            -o objects/ef2000-overlay-skin-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            tests/menu_font_test.cpp \
            -o objects/ef2000-menu-font-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror -Iruntime \
            tests/efpatch_test.cpp -o objects/ef2000-efpatch-test
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror -Iruntime \
            tests/call_capture_test.cpp -o objects/ef2000-call-capture-test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -Idecomp/include \
            tests/decomp_hiscore_test.c decomp/src/hiscore.c \
            -o objects/ef2000-decomp-hiscore-test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
            -DEF_DECOMP_HOST_TEST=1 -Idecomp/include \
            tests/decomp_gui_script_094_test.c \
            decomp/src/gui_script_properties_094.c \
            decomp/src/gui_script_assets_094.c \
            -o objects/ef2000-decomp-gui-script-094-test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
            -DEF_DECOMP_HOST_TEST=1 -Idecomp/include \
            tests/decomp_gui_script_095_test.c \
            decomp/src/gui_script_pipeline_095.c \
            -o objects/ef2000-decomp-gui-script-095-test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
            -DEF_DECOMP_HOST_TEST=1 -ffunction-sections -fdata-sections \
            -Idecomp/include \
            tests/decomp_gui_options_096_test.c \
            decomp/src/gui_options_reader_096.c \
            decomp/src/gui_script_pipeline_095.c \
            decomp/src/gui_script_text.c \
            decomp/src/text_streams.c \
            -Wl,--gc-sections \
            -o objects/ef2000-decomp-gui-options-096-test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
            -DEF_DECOMP_HOST_TEST=1 -ffunction-sections -fdata-sections \
            -Idecomp/include \
            tests/decomp_gui_display_097_test.c \
            decomp/src/gui_display_097.c \
            -Wl,--gc-sections \
            -o objects/ef2000-decomp-gui-display-097-test
          runHook postBuild
        '';

        doCheck = true;
        checkPhase = ''
          runHook preCheck
          unset EF2000_EXE
          unset EF2000_DATA_DIR
          PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -v
          ${package}/bin/ef2000-unicorn-cpp --self-test | grep -q 'status=guest_exit interrupts=2'
          ${package}/bin/ef2000-unicorn-cpp --self-test-zero-return | grep -q 'zero-return stop detected'
          ${package}/bin/ef2000-unicorn-cpp --self-test-zero-return --timing realtime | grep -q 'zero-return stop detected'
          ${package}/bin/ef2000-unicorn-cpp --self-test-zero-return --trace-block-tail | grep -q 'zero-return stop detected'
          ${package}/bin/ef2000-unicorn-cpp --self-test-zero-return --trace-block-tail --timing realtime | grep -q 'zero-return stop detected'
          for fault_timing in instruction realtime; do
            ${package}/bin/ef2000-unicorn-cpp --self-test-memory-fault --timing "$fault_timing" | grep -q 'memory-fault stop detected'
            ${package}/bin/ef2000-unicorn-cpp --self-test-memory-fault --timing "$fault_timing" --trace-block-tail | grep -q 'memory-fault stop detected'
          done
          objects/ef2000-unicorn-x87-smoke | grep -q '5/5 FLD/FSTP qword memory round-trips passed'
          objects/ef2000-dos-clock-test | grep -q 'deterministic PIT calendar conversion passed'
          objects/ef2000-efpatch-test
          objects/ef2000-call-capture-test call-capture-fixture.efcap
          objects/ef2000-decomp-hiscore-test
          objects/ef2000-decomp-gui-script-094-test
          objects/ef2000-decomp-gui-script-095-test
          objects/ef2000-decomp-gui-options-096-test
          objects/ef2000-decomp-gui-display-097-test
          ${package}/bin/ef2000-unicorn-cpp --self-test --joystick-event 0:0:0:0 \
            --joystick-axes=0,1 --trace-joystick | grep -q 'gameport: axes=2 reads=1 writes=1'
          ${package}/bin/ef2000-unicorn-cpp --self-test-bda | grep -q 'status=guest_exit interrupts=5'
          ${package}/bin/ef2000-unicorn-cpp --self-test-clock | grep -Eq 'status=wall_time_limit interrupts=0 ticks=[1-9].*ax=0x12345678'
          ${package}/bin/ef2000-unicorn-cpp --self-test-retrace | grep -q 'status=guest_exit'
          ${package}/bin/ef2000-unicorn-cpp --self-test-retrace --vga-clock-check 1 --block-clock-check 1 | grep -q 'status=guest_exit'
          ${package}/bin/ef2000-unicorn-cpp --self-test-retrace --profile | grep -Eq 'profile: blocks=[0-9]+.*vga_reads=[1-9]'
          ${package}/bin/ef2000-unicorn-cpp --self-test-fast-copy | grep -q 'fast_copy: calls=1 bytes=1024 fallback_calls=0'
          ${package}/bin/ef2000-unicorn-cpp --self-test-fast-copy --profile-copy-callers | \
            grep -q 'copy_caller: ret=0xab calls=1 bytes=1024 max=1024 ge1024=1 ge4096=0 vga_calls=0 vga_bytes=0 accelerated=1 accelerated_bytes=1024'
          ${package}/bin/ef2000-unicorn-cpp --self-test-fast-copy --fast-copy-vga | \
            grep -q 'fast_copy_vga: calls=1 bytes=1024'
          ${package}/bin/ef2000-unicorn-cpp --self-test-clock --wall-seconds 0.1 --profile-hot-blocks | grep -Eq 'hot_blocks: samples=[1-9]'
          ${package}/bin/ef2000-unicorn-cpp --self-test-clock --tcg-cache-mib 128 | grep -q 'status=wall_time_limit'
          objects/ef2000-dos-drive-test
          objects/ef2000-bios-disk-test
          objects/ef2000-real-mode-test
          objects/ef2000-original-sb16-test
          objects/ef2000-cd-audio-test
          objects/ef2000-sb16-probe-test
          objects/ef2000-isa-audio-test
          objects/ef2000-sound-blaster-test
          objects/ef2000-pcm-audio-test
          objects/ef2000-wav-capture-test
          objects/ef2000-highscores-test
          objects/ef2000-mission-layout-test
          objects/ef2000-gamepad-profile-test
          objects/ef2000-overlay-windows-test
          objects/ef2000-host-shortcuts-test
          objects/ef2000-nine-slice-test
          objects/ef2000-overlay-skin-test
          objects/ef2000-menu-font-test
          runHook postCheck
        '';

        installPhase = ''
          runHook preInstall
          touch "$out"
          runHook postInstall
        '';
      };
      # Keep the recovered object inventory buildable independently of
      # the platform services required by the standalone startup probe.
      decompObjects = pkgs.stdenv.mkDerivation {
        pname = "ef2000-decomp-objects";
        inherit version;
        src = source;
        dontConfigure = true;
        # The native build links these objects; keep their debug info.
        # They are relocatable objects, so patchelf has nothing to do.
        dontStrip = true;
        dontPatchELF = true;
        buildPhase = ''
          runHook preBuild
          mkdir -p objects
          # As in decompWatcom, compile the independent modules in parallel.
          export CC
          printf '%s\0' decomp/src/*.c | \
            xargs -0 -P "''${NIX_BUILD_CORES:-1}" -n 1 sh -c '
              name="$(basename "$1" .c)"
              exec $CC -std=c11 -O2 -g -DEF_DECOMP_NATIVE=1 \
                -fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections \
                -Idecomp/include -c "$1" -o "objects/$name.o"' sh
          $AR rcs libef2000-decomp.a objects/*.o
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          mkdir -p "$out/lib/ef2000" "$out/share/licenses/ef2000"
          mv libef2000-decomp.a "$out/lib/ef2000/"
          mv objects "$out/lib/ef2000/gcc-objects"
          cp LICENSES/LicenseRef-EF2000-Derived.txt decomp/LICENSE-NOTE.md "$out/share/licenses/ef2000/"
          runHook postInstall
        '';
      };
      decompImageTest = pkgs.stdenv.mkDerivation {
        pname = "ef2000-decomp-image-test";
        inherit version;
        src = source;
        buildInputs = [ pkgs.openssl ];
        dontConfigure = true;
        buildPhase = ''
          runHook preBuild
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_NATIVE=1 \
            -fno-strict-aliasing -fwrapv -Idecomp/include -Iruntime \
            tests/decomp_image_test.c runtime/decomp_image.c \
            ${decompObjects}/lib/ef2000/libef2000-decomp.a -Wl,--gc-sections -lcrypto -o decomp-image-test
          ./decomp-image-test
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          install -Dm755 decomp-image-test "$out/bin/decomp-image-test"
          install -Dm644 LICENSES/LicenseRef-EF2000-Derived.txt -t "$out/share/licenses/ef2000"
          runHook postInstall
        '';
        meta.mainProgram = "decomp-image-test";
      };
      decompLinux = pkgs.stdenv.mkDerivation {
        pname = "ef2000-decomp";
        inherit version;
        src = source;
        buildInputs = [ pkgs.openssl pkgs.sdl3 ];
        nativeBuildInputs = [ pkgs.python3 ];
        dontConfigure = true;
        # Keep debug info for ef2000-decomp-gdb backtraces.
        dontStrip = true;
        buildPhase = ''
          runHook preBuild
          # The native global mappings are generated from ef_globals.h.
          python3 tools/gen_native_globals.py --check
          ln -s ${decompObjects}/lib/ef2000/gcc-objects objects
          # The full archive is an inventory of recovered C, not a safe
          # standalone link unit: guest_callptr1/guest_io contain Watcom/DOS
          # dispatchers whose symbols overlap the bounded Linux probe adapters.
          # Link only the recovered source modules exercised by the host tests.
          host_objects=""
          while IFS= read -r module; do
            test -n "$module" || continue
            case "$module" in \#*) continue ;; esac
            name="$(basename "$module" .c)"
            host_objects="$host_objects objects/$name.o"
          done < runtime/decomp_host_sources.txt
          cflags="-std=c11 -O2 -g -Wall -Wextra -Werror -DEF_DECOMP_NATIVE=1 \
            -fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections \
            -Wno-error=int-to-pointer-cast -Wno-error=parentheses \
            -Idecomp/include -Iruntime"
          runtime="runtime/decomp_image.c runtime/decomp_startup.c runtime/decomp_files.c runtime/decomp_did.c runtime/decomp_wrappers.c runtime/decomp_boundaries.c"
          mkdir -p host sdl
          for src in $runtime; do
            $CC $cflags -c "$src" -o "host/$(basename "$src" .c).o"
          done
          for src in decomp/standalone/main.c runtime/decomp_sdl.c runtime/decomp_video_sdl.c runtime/decomp_startup.c; do
            $CC $cflags -DEF_DECOMP_SDL=1 -c "$src" -o "sdl/$(basename "$src" .c).o"
          done
          sdl_objects="sdl/main.o sdl/decomp_sdl.o sdl/decomp_video_sdl.o sdl/decomp_startup.o $(ls host/*.o | grep -v decomp_startup.o)"
          # The indirect-call table keeps its functions alive, so link once
          # without it and keep only the entries whose call closure resolves.
          python3 tools/gen_native_callbacks.py --empty callbacks-empty.c
          $CC $cflags -c callbacks-empty.c -o callbacks-empty.o
          $CC $sdl_objects $host_objects callbacks-empty.o \
            -lSDL3 -lcrypto -lm -Wl,--gc-sections -o ef2000-decomp-baseline
          python3 tools/gen_native_callbacks.py decomp_callbacks.c \
            --baseline ef2000-decomp-baseline $sdl_objects $host_objects
          $CC $cflags -c decomp_callbacks.c -o decomp_callbacks.o
          $CC $sdl_objects $host_objects decomp_callbacks.o \
            -lSDL3 -lcrypto -lm -Wl,--gc-sections -o ef2000-decomp
          ./ef2000-decomp --self-test
          ${decompImageTest}/bin/decomp-image-test
          $CC $cflags -c tests/decomp_startup_test.c -o decomp_startup_test.o
          $CC decomp_startup_test.o host/*.o $host_objects decomp_callbacks.o \
            -lcrypto -lm -Wl,--gc-sections -o decomp-startup-test
          ./decomp-startup-test
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          mkdir -p "$out/bin" "$out/lib/ef2000" "$out/share/licenses/ef2000"
          cp ef2000-decomp "$out/bin/"
          ln -s ${decompObjects}/lib/ef2000/{libef2000-decomp.a,gcc-objects} "$out/lib/ef2000/"
          cp LICENSES/LicenseRef-EF2000-Derived.txt \
            "$out/share/licenses/ef2000/LicenseRef-EF2000-Derived.txt"
          cp decomp/LICENSE-NOTE.md "$out/share/licenses/ef2000/"
          runHook postInstall
        '';
        meta = {
          description = "GCC native Linux recovered-code bootstrap (game not yet linked)";
          platforms = [ system ];
          mainProgram = "ef2000-decomp";
        };
      };
      # The OpenGL port: the objects of the faithful build with the hooks of
      # modern/link_hooks.txt replaced at link time (docs/modern-renderer.md).
      modernLinux = pkgs.stdenv.mkDerivation {
        pname = "ef2000-modern";
        inherit version;
        src = modernSource;
        buildInputs = [ pkgs.openssl pkgs.sdl3 pkgs.libGL pkgs.openxr-loader ];
        nativeBuildInputs = [ pkgs.python3 pkgs.patchelf ];
        dontConfigure = true;
        dontStrip = true;
        buildPhase = ''
          runHook preBuild
          OPENXR=1 CHECK_SHAPE_SCALE=1 bash modern/build.sh ${decompObjects}/lib/ef2000/gcc-objects build ef2000-modern
          ./ef2000-modern --self-test
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          install -Dm755 ef2000-modern -t "$out/bin"
          install -Dm644 LICENSES/LicenseRef-EF2000-Derived.txt decomp/LICENSE-NOTE.md \
            -t "$out/share/licenses/ef2000"
          runHook postInstall
        '';
        # The OpenXR loader opens the headset runtime's library in this
        # process. SteamVR's needs these and does not bring them along.
        postFixup = ''
          patchelf --add-rpath ${pkgs.lib.makeLibraryPath [
            pkgs.libuuid pkgs.libglvnd pkgs.vulkan-loader
          ]} "$out/bin/ef2000-modern"
        '';
        meta = {
          description = "EF2000 recovered code with an OpenGL renderer";
          platforms = [ system ];
          mainProgram = "ef2000-modern";
        };
      };
      # OpenWatcom build: retained OMF objects for hybrid splicing and an
      # independently linked 32-bit DOS/CauseWay bootstrap executable.
      decompWatcom = pkgs.stdenv.mkDerivation {
        pname = "ef2000-decomp-watcom";
        inherit version;
        src = source;
        nativeBuildInputs = [ pkgs.python3 watcom ];
        dontConfigure = true;
        buildPhase = ''
          runHook preBuild
          mkdir -p objects
          # Each module is an independent wcc386 run: compile them in
          # parallel. xargs exits non-zero if any compile fails.
          printf '%s\0' decomp/src/*.c | \
            xargs -0 -P "''${NIX_BUILD_CORES:-1}" -n 1 sh -c '
              name="$(basename "$1" .c)"
              exec ${pkgs.python3}/bin/python3 tools/ef2000_wcc.py \
                --compiler ${watcom}/bin/wcc386 \
                --output "$PWD/objects/$name.obj" "$PWD/$1"' sh
          ${watcom}/bin/wcc386 -bt=dos -3r -zp1 -za99 \
            -i="$PWD/decomp/include" -fo="$PWD/objects/standalone.obj" \
            "$PWD/decomp/standalone/main.c"
          ${watcom}/bin/wlink system causeway \
            name "$PWD/EFDECOMP.EXE" \
            file "$PWD/objects/standalone.obj" \
            file "$PWD/objects/hiscore.obj"
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          mkdir -p "$out/lib/ef2000" "$out/share/ef2000/dos" \
            "$out/share/licenses/ef2000"
          cp -r objects "$out/lib/ef2000/decomp-objects"
          cp EFDECOMP.EXE "$out/share/ef2000/dos/"
          cp LICENSES/LicenseRef-EF2000-Derived.txt \
            "$out/share/licenses/ef2000/LicenseRef-EF2000-Derived.txt"
          cp decomp/LICENSE-NOTE.md "$out/share/licenses/ef2000/"
          runHook postInstall
        '';
      };
      devCommand = name: script: pkgs.writeShellScriptBin name ''
        set -euo pipefail
        exec ${pkgs.bash}/bin/bash ${script} "$@"
      '';
      devCommands = [
        (devCommand "ef2000-configure" ./dev/configure.sh)
        (devCommand "ef2000-build" ./dev/build.sh)
        (devCommand "ef2000-run" ./dev/run.sh)
        (devCommand "ef2000-run-gdb" ./dev/run-gdb.sh)
      ];
      # The headless workflow is a separate tool: keep Ghidra's large runtime
      # out of the main game package closure. Its scripts are read from the
      # Nix source tree, while projects/exports default to the caller's cwd.
      ghidraWorkflow = pkgs.writeShellScriptBin "ef2000-ghidra" ''
        set -euo pipefail
        if [ -z "''${GHIDRA_HOME:-}" ]; then
          export GHIDRA_HOME=${lib.escapeShellArg ghidraHome}
        fi
        if [ -z "''${EF2000_GHIDRA_WORKSPACE:-}" ]; then
          export EF2000_GHIDRA_WORKSPACE="$PWD/local/ghidra"
        fi
        exec ${pkgs.python3}/bin/python3 ${source}/tools/ghidra_ef2000.py "$@"
      '';
      # The wrapped Nixpkgs wcc386 supplies WATCOM, INCLUDE, and the
      # binl64/binl search path internally. Keep v2 explicit even when the
      # 1.9 compatibility package also exists in the development shell.
      watcomWorkflow = pkgs.writeShellScriptBin "ef2000-wcc" ''
        set -euo pipefail
        exec ${pkgs.python3}/bin/python3 ${source}/tools/ef2000_wcc.py \
          --compiler ${watcom}/bin/wcc386 "$@"
      '';
      # The original executable is supplied by the caller, never fetched or
      # included in Nix inputs. The replay compiles the test-only native ABI
      # into a temporary directory and runs original guest code in Unicorn.
      highscoresDifferential = pkgs.writeShellScriptBin "ef2000-highscores-differential" ''
        set -euo pipefail
        exec ${python}/bin/python3 ${source}/tools/highscores_differential.py \
          --compiler ${pkgs.stdenv.cc}/bin/g++ "$@"
      '';
      funcDifferential = pkgs.writeShellScriptBin "ef2000-func-differential" ''
        set -euo pipefail
        exec ${python}/bin/python3 ${source}/tools/func_differential.py "$@"
      '';
      omfInplace = pkgs.writeShellScriptBin "ef2000-omf-inplace" ''
        set -euo pipefail
        exec ${pkgs.python3}/bin/python3 ${source}/tools/omf_inplace.py "$@"
      '';
      replaySuite = pkgs.writeShellScriptBin "ef2000-replay-suite" ''
        set -euo pipefail
        exec ${pkgs.python3}/bin/python3 ${source}/tools/replay_suite.py \
          --runner ${package}/bin/ef2000-unicorn-cpp "$@"
      '';
      # Asset decoding is pure Python; users supply DID archives and select a
      # writable output directory. Nothing proprietary enters the Nix store.
      guiAssetsWorkflow = pkgs.writeShellScriptBin "ef2000-gui-assets" ''
        set -euo pipefail
        exec ${pkgs.python3}/bin/python3 ${source}/tools/ef2000_gui_assets.py "$@"
      '';
      # Until all game code and data are recovered, keep the original-byte
      # hybrid as a separate tool; neither standalone bootstrap runs gameplay.
      hybridWorkflow = pkgs.writeShellScriptBin "ef2000-hybrid" ''
        set -euo pipefail
        export EF2000_DECOMP_OBJECTS="''${EF2000_DECOMP_OBJECTS:-${decompWatcom}/lib/ef2000/decomp-objects}"
        if [ -z "''${EF2000_GAME_DIR:-}" ] && [ -e ${ef2000}/_EF2000.EXE ]; then
          EF2000_GAME_DIR=${ef2000}
        fi
        # Insert the game directory unless the caller gave one first.
        if [ -n "''${EF2000_GAME_DIR:-}" ] && { [ "$#" -eq 0 ] || [ "''${1#-}" != "$1" ]; }; then
          set -- "$EF2000_GAME_DIR" "$@"
        fi
        exec ${python}/bin/python3 ${package}/libexec/ef2000/tools/decomp_app.py \
          --launcher ${package}/bin/ef2000 "$@"
      '';
      dosDecompWorkflow = pkgs.writeShellScriptBin "ef2000-decomp-watcom" ''
        set -euo pipefail
        exec ${pkgs.dosbox-x}/bin/dosbox-x \
          -c "mount c ${decompWatcom}/share/ef2000/dos" \
          -c "c:" -c "EFDECOMP.EXE" "$@"
      '';
      # The untouched game in a real DOS emulator, as the reference for the
      # ports. The caller supplies the installation; it stays unchanged,
      # everything the game writes goes to the overlay in the state directory.
      dosboxLauncher = name: state: builder: pkgs.writeShellApplication {
        inherit name;
        runtimeInputs = [ pkgs.coreutils pkgs.dosbox-x ];
        text = builtins.replaceStrings
          [ "@conf@" "@flakeGame@" "@name@" "@state@" "@builder@" ]
          [ "${./dev/dosbox-x.conf}" "${ef2000}" name state (lib.escapeShellArg builder) ]
          (builtins.readFile ./dev/dosbox.sh);
      };
      dosboxWorkflow = dosboxLauncher "ef2000-dosbox" "dosbox" "";
      # The recovered C as a DOS program: the OpenWatcom objects are linked
      # behind the data of the user's executable, which its loader then boots.
      watcomExe = pkgs.writeShellScriptBin "ef2000-dos-exe" ''
        set -euo pipefail
        exec ${pkgs.python3}/bin/python3 ${source}/tools/dos_exe.py \
          --objects ${decompWatcom}/lib/ef2000/decomp-objects "$@"
      '';
      watcomGame = dosboxLauncher "ef2000-watcom" "watcom" "${watcomExe}/bin/ef2000-dos-exe";
      # Native recovered build under GDB: stop at an unrecovered guest
      # boundary (or Ctrl-C on a hang) with a backtrace and keep the prompt.
      # The recovered code runs on a second thread (on the guest stack)
      # while the main thread waits in pthread_join; select that thread
      # whenever the program stops, so Ctrl-C followed by bt shows it.
      decompGdbInit = pkgs.writeText "ef2000-decomp.gdb" ''
        set pagination off
        set confirm off
        python
        import gdb
        def _ef2000_select_game_thread(event):
            inferior = gdb.selected_inferior()
            threads = sorted(inferior.threads(), key=lambda t: t.num)
            if len(threads) > 1 and gdb.selected_thread().num == threads[0].num:
                threads[1].switch()
        gdb.events.stop.connect(_ef2000_select_game_thread)
        end
      '';
      decompGdbWorkflow = pkgs.writeShellScriptBin "ef2000-decomp-gdb" ''
        set -euo pipefail
        exec ${pkgs.gdb}/bin/gdb -q \
          -x ${decompGdbInit} \
          -ex 'directory ${source}' \
          -ex 'set substitute-path /build/source ${source}' \
          -ex 'break stop_at_guest_boundary' \
          -ex 'run' \
          -ex 'bt' \
          --args ${decompLinux}/bin/ef2000-decomp "$@"
      '';
      nativeSb16Workflow = pkgs.writeShellScriptBin "ef2000-native-sb16" ''
        set -euo pipefail
        exec ${package}/bin/ef2000 --sound sb16 "$@"
      '';
    in {
      packages.${system} = {
        default = package;
        ef2000 = package;
        ef2000-native = package;
        ef2000-unicorn = package;
        ef2000-decomp = decompLinux;
        ef2000-modern = modernLinux;
        ef2000-decomp-objects = decompObjects;
        ef2000-decomp-image-test = decompImageTest;
        ef2000-decomp-watcom = decompWatcom;
        ef2000-hybrid = hybridWorkflow;
        ef2000-dosbox = dosboxWorkflow;
        ef2000-watcom = watcomGame;
        ef2000-dos-exe = watcomExe;
        ef2000-startup = package;
        ef2000-ghidra = ghidraWorkflow;
        ef2000-wcc = watcomWorkflow;
        ef2000-highscores-differential = highscoresDifferential;
        ef2000-func-differential = funcDifferential;
        ef2000-omf-inplace = omfInplace;
        ef2000-replay-suite = replaySuite;
        ef2000-gui-assets = guiAssetsWorkflow;
        ef2000-win64 = win64.dist;
        ef2000-win64-zip = win64.zip;
        ef2000-win32 = win32.dist;
        ef2000-win32-zip = win32.zip;
      };
      apps.${system} = let
        app = program: description: {
          type = "app";
          inherit program;
          meta.description = description;
        };
        native = app "${package}/bin/ef2000"
          "Run the original EF2000 game with the native Linux backend";
        nativeSb16 = app "${nativeSb16Workflow}/bin/ef2000-native-sb16"
          "Run the original EF2000 game with SB16 digital audio enabled";
        unicornCpp = app "${package}/bin/ef2000-unicorn"
          "Run EF2000 in the native C++ Unicorn and SDL3 backend";
        unicornPy = app "${package}/bin/ef2000-unicorn-py"
          "Run EF2000 with the slow, deprecated Python Unicorn and SDL3 backend";
        ghidra = app "${pkgs.ghidra}/bin/ghidra"
          "Open Ghidra to inspect the extracted EF2000 X-32 image";
        decomp = app "${decompLinux}/bin/ef2000-decomp"
          "Run recovered EF2000 C natively against a game directory until it stops";
        modern = app "${modernLinux}/bin/ef2000-modern"
          "Run the recovered EF2000 C code with the OpenGL renderer";
        decompGdb = app "${decompGdbWorkflow}/bin/ef2000-decomp-gdb"
          "Run recovered EF2000 C natively under GDB, stopping at guest boundaries";
        decompDos = app "${dosDecompWorkflow}/bin/ef2000-decomp-watcom"
          "Run the OpenWatcom recovered-code DOS bootstrap in DOSBox-X";
        hybrid = app "${hybridWorkflow}/bin/ef2000-hybrid"
          "Run the original EF2000 game with recovered C hybrid patches";
      in {
        status = app "${pkgs.writeShellScriptBin "ef2000-status" ''
          exec ${pkgs.python3}/bin/python3 ${source}/tools/decomp_status.py status "$@"
        ''}/bin/ef2000-status" "Summarize recorded decompilation progress and verification";
        default = native;
        ef2000 = native;
        ef2000-native = nativeSb16;
        ef2000-unicorn = unicornCpp;
        ef2000-decomp = decomp;
        ef2000-decomp-gdb = decompGdb;
        ef2000-modern = modern;
        ef2000-decomp-watcom = decompDos;
        ef2000-hybrid = hybrid;
        ef2000-watcom = app "${watcomGame}/bin/ef2000-watcom"
          "Run the recovered C compiled by OpenWatcom as a DOS game in DOSBox-X";
        ef2000-dosbox = app "${dosboxWorkflow}/bin/ef2000-dosbox"
          "Run the unmodified original EF2000 game in DOSBox-X";
        ef2000-unicorn-py = unicornPy;
        ghidra = ghidra;
        ghidra-ef2000 = {
          type = "app";
          program = "${ghidraWorkflow}/bin/ef2000-ghidra";
          meta.description = "Import, audit, repair, and export the EF2000 Ghidra project";
        };
        highscores-differential = {
          type = "app";
          program = "${highscoresDifferential}/bin/ef2000-highscores-differential";
          meta.description = "Compare original high-score guest routines with native C++ reconstruction";
        };
        func-differential = {
          type = "app";
          program = "${funcDifferential}/bin/ef2000-func-differential";
          meta.description = "Compare an original EF2000 function with its in-place EFPATCH1 replacement";
        };
        omf-inplace = {
          type = "app";
          program = "${omfInplace}/bin/ef2000-omf-inplace";
          meta.description = "Build a reviewed in-place EFPATCH1 from a compiled OpenWatcom OMF object";
        };
        replay-suite = {
          type = "app";
          program = "${replaySuite}/bin/ef2000-replay-suite";
          meta.description = "Compare original and patched bounded guest game replays";
        };
        gui-assets = {
          type = "app";
          program = "${guiAssetsWorkflow}/bin/ef2000-gui-assets";
          meta.description = "Inventory and extract original EF2000 menu artwork and GUI scripts";
        };
        ghidra-headless = {
          type = "app";
          program = "${ghidraHome}/support/analyzeHeadless";
          meta.description = "Run the Ghidra headless analyzer";
        };
        unicorn-probe = {
          type = "app";
          program = "${package}/bin/ef2000-unicorn-probe";
          meta.description = "Probe the original EF2000 executable with portable Unicorn emulation";
        };
      };
      checks.${system} = self.packages.${system} // {
        unit = unitTests;
        app-default = pkgs.runCommand "ef2000-app-check" {} ''
          test -x ${package}/bin/ef2000
          touch "$out"
        '';
        app-ef2000 = self.checks.${system}.app-default;
        app-native-cli = pkgs.runCommand "ef2000-native-cli-check" {} ''
          ${package}/bin/ef2000 --help > "$out"
          grep -q 'EF2000 installation directory or original _EF2000.EXE' "$out"
          grep -q 'unique directory under the EF2000 cache' "$out"
        '';
        app-unicorn-py = pkgs.runCommand "ef2000-unicorn-py-app-check" {} ''
          test -x ${package}/bin/ef2000-unicorn-py
          ${package}/bin/ef2000-unicorn-py --help > "$out"
          test "$(${package}/bin/ef2000-unicorn-py --version)" = ${lib.escapeShellArg "ef2000-unicorn ${version}"}
        '';
        app-decomp = pkgs.runCommand "ef2000-decomp-app-check" {} ''
          ${decompLinux}/bin/ef2000-decomp --self-test > "$out"
          grep -q 'Linux / GCC' "$out"
          grep -q 'high-score comparison: passed' "$out"
          test -s ${decompLinux}/lib/ef2000/libef2000-decomp.a
        '';
        app-decomp-watcom = pkgs.runCommand "ef2000-decomp-watcom-app-check" {} ''
          exe=${decompWatcom}/share/ef2000/dos/EFDECOMP.EXE
          test -s "$exe"
          test -s ${decompWatcom}/lib/ef2000/decomp-objects/hiscore.obj
          test "$(od -An -N2 -tx1 "$exe" | tr -d ' ')" = '4d5a'
          le_offset="$(od -An -N4 -j60 -tu4 "$exe" | tr -d ' ')"
          test "$le_offset" -ge 64
          test "$(od -An -N2 -j"$le_offset" -tx1 "$exe" | tr -d ' ')" = '4c45'
          touch "$out"
        '';
        app-hybrid = pkgs.runCommand "ef2000-hybrid-app-check" {} ''
          ${hybridWorkflow}/bin/ef2000-hybrid --help > "$out"
          grep -q 'EF2000 installation directory or original _EF2000.EXE' "$out"
          grep -q -- '--objects OBJECTS' "$out"
          test -s ${package}/libexec/ef2000/decomp/symbols/signatures.tsv
        '';
        app-dosbox = pkgs.runCommand "ef2000-dosbox-app-check" {} ''
          ${dosboxWorkflow}/bin/ef2000-dosbox --help > "$out"
          grep -q 'GAME_DIR' "$out"
        '';
        app-watcom = pkgs.runCommand "ef2000-watcom-app-check" {} ''
          ${watcomGame}/bin/ef2000-watcom --help > "$out"
          grep -q 'OpenWatcom' "$out"
          ${watcomExe}/bin/ef2000-dos-exe --help | grep -q 'EF2000.EXE'
        '';
        app-unicorn-cpp = pkgs.runCommand "ef2000-unicorn-cpp-app-check" {} ''
          ${package}/bin/ef2000-unicorn-cpp --help > "$out"
          test -s "$out"
          ${package}/bin/ef2000-unicorn-cpp --self-test | grep -q 'status=guest_exit interrupts=2'
          ${package}/bin/ef2000-unicorn-cpp --self-test-patch-hits \
            --hash-guest 0x300:4 > patch-hits.log
          grep -q 'patch_hit: addr=0x200 count=2' patch-hits.log
          grep -q 'patch_hits: total=3' patch-hits.log
          grep -q 'guest_hash: addr=0x300 length=4 sha256=df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119' patch-hits.log
        '';
        ghidra-workflow = pkgs.runCommand "ef2000-ghidra-workflow-check" {
          nativeBuildInputs = [ pkgs.python3 ];
        } ''
          ${ghidraWorkflow}/bin/ef2000-ghidra --help > "$out"
          grep -q 'audit-flow-gaps' "$out"
          grep -q 'repair-boundaries' "$out"
          grep -q 'export-all' "$out"
          grep -q 'function-facts' "$out"
          grep -q 'subsystem-map' "$out"
          cd ${source}
          PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests \
            -p 'test_ghidra*.py' -q
        '';
        watcom-omf = pkgs.runCommand "ef2000-watcom-omf-check" {
          nativeBuildInputs = [ watcom pkgs.file pkgs.python3 pkgs.stdenv.cc ];
        } ''
          (cd ${source} && PYTHONDONTWRITEBYTECODE=1 python3 -m unittest tests.test_ef2000_wcc -q)
          mkdir -p work
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/tests/fixture.c --output "$PWD/work/fixture.obj"
          test -s work/fixture.obj
          # wdis reads OMF records, unlike an ELF disassembler.
          ${watcom}/bin/wdis work/fixture.obj -l=work/fixture.asm
          test -s work/fixture.asm
          grep -qi 'ef_omf_fixture' work/fixture.asm
          ! grep -qi '__CHK' work/fixture.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/hiscore.c --output "$PWD/work/hiscore.obj"
          ${watcom}/bin/wdis work/hiscore.obj -l=work/hiscore.asm
          grep -qi 'hiscore_qualifies' work/hiscore.asm
          ! grep -qi '__CHK' work/hiscore.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/spatial.c --output "$PWD/work/spatial.obj"
          ${watcom}/bin/wdis work/spatial.obj -l=work/spatial.asm
          grep -qi 'reset_spatial_slot_count' work/spatial.asm
          grep -qi 'append_spatial_slot' work/spatial.asm
          ! grep -qi '__CHK' work/spatial.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/indexed_objects.c --output "$PWD/work/indexed_objects.obj"
          ${watcom}/bin/wdis work/indexed_objects.obj -l=work/indexed_objects.asm
          grep -qi 'lookup_indexed_object' work/indexed_objects.asm
          ! grep -qi '__CHK' work/indexed_objects.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/object_lookup.c --output "$PWD/work/object_lookup.obj"
          ${watcom}/bin/wdis work/object_lookup.obj -l=work/object_lookup.asm
          grep -qi 'lookup_filtered_indexed_object' work/object_lookup.asm
          ! grep -qi '__CHK' work/object_lookup.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/object_state.c --output "$PWD/work/object_state.obj"
          ${watcom}/bin/wdis work/object_state.obj -l=work/object_state.asm
          grep -qi 'switch_on_unit_ecm' work/object_state.asm
          grep -qi 'clear_indexed_object_activation' work/object_state.asm
          grep -qi 'switch_on_unit_radar' work/object_state.asm
          grep -qi 'clear_indexed_object_state' work/object_state.asm
          ! grep -qi '__CHK' work/object_state.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/flight_state.c --output "$PWD/work/flight_state.obj"
          ${watcom}/bin/wdis work/flight_state.obj -l=work/flight_state.asm
          grep -qi 'unit_leads_flight' work/flight_state.asm
          grep -qi 'switch_on_flight_ecm' work/flight_state.asm
          ! grep -qi '__CHK' work/flight_state.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/object_control.c --output "$PWD/work/object_control.obj"
          ${watcom}/bin/wdis work/object_control.obj -l=work/object_control.asm
          grep -qi 'set_indexed_object_mode' work/object_control.asm
          grep -qi 'sync_current_object_slot' work/object_control.asm
          ! grep -qi '__CHK' work/object_control.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/flight_queries.c --output "$PWD/work/flight_queries.obj"
          ${watcom}/bin/wdis work/flight_queries.obj -l=work/flight_queries.asm
          grep -qi 'flight_has_unit_on_ground' work/flight_queries.asm
          grep -qi 'flight_has_unit_in_mode' work/flight_queries.asm
          grep -qi 'is_player_flight' work/flight_queries.asm
          grep -qi 'sides_are_enemies' work/flight_queries.asm
          ! grep -qi '__CHK' work/flight_queries.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/flight_activation.c --output "$PWD/work/flight_activation.obj"
          ${watcom}/bin/wdis work/flight_activation.obj -l=work/flight_activation.asm
          grep -qi 'intercept_flight' work/flight_activation.asm
          grep -qi 'deactivate_flight' work/flight_activation.asm
          ! grep -qi '__CHK' work/flight_activation.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/flight_intercept.c --output "$PWD/work/flight_intercept.obj"
          ${watcom}/bin/wdis work/flight_intercept.obj -l=work/flight_intercept.asm
          grep -qi 'end_intercept_on_mode_change' work/flight_intercept.asm
          grep -qi 'intercept_site' work/flight_intercept.asm
          grep -qi 'copy_intercepted_flight_position' work/flight_intercept.asm
          grep -qi 'copy_intercepted_site_position' work/flight_intercept.asm
          ! grep -qi '__CHK' work/flight_intercept.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/flight_fuel.c --output "$PWD/work/flight_fuel.obj"
          ${watcom}/bin/wdis work/flight_fuel.obj -l=work/flight_fuel.asm
          grep -qi 'update_flight_fuel' work/flight_fuel.asm
          ! grep -qi '__CHK' work/flight_fuel.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/flak_bursts.c --output "$PWD/work/flak_bursts.obj"
          ${watcom}/bin/wdis work/flak_bursts.obj -l=work/flak_bursts.asm
          grep -qi 'remove_oldest_flak_burst' work/flak_bursts.asm
          ! grep -qi '__CHK' work/flak_bursts.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/mission_group_flights.c --output "$PWD/work/mission_group_flights.obj"
          ${watcom}/bin/wdis work/mission_group_flights.obj -l=work/mission_group_flights.asm
          grep -qi 'find_strike_flight' work/mission_group_flights.asm
          grep -qi 'distance_between_flights' work/mission_group_flights.asm
          grep -qi 'distance_to_strike_flight' work/mission_group_flights.asm
          grep -qi 'flight_targets_enemy' work/mission_group_flights.asm
          ! grep -qi '__CHK' work/mission_group_flights.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/flight_weapon_choice.c --output "$PWD/work/flight_weapon_choice.obj"
          ${watcom}/bin/wdis work/flight_weapon_choice.obj -l=work/flight_weapon_choice.asm
          grep -qi 'choose_attack_weapon' work/flight_weapon_choice.asm
          grep -qi 'flight_near_any_player' work/flight_weapon_choice.asm
          ! grep -qi '__CHK' work/flight_weapon_choice.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/object_geometry.c --output "$PWD/work/object_geometry.obj"
          ${watcom}/bin/wdis work/object_geometry.obj -l=work/object_geometry.asm
          grep -qi 'object_type_limit' work/object_geometry.asm
          grep -qi 'object_speed_from_clock' work/object_geometry.asm
          ! grep -qi '__CHK' work/object_geometry.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/flight_bearing.c --output "$PWD/work/flight_bearing.obj"
          ${watcom}/bin/wdis work/flight_bearing.obj -l=work/flight_bearing.asm
          grep -qi 'bearing_to_flight' work/flight_bearing.asm
          grep -qi 'distance_to_flight_km' work/flight_bearing.asm
          ! grep -qi '__CHK' work/flight_bearing.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/scene_nodes.c --output "$PWD/work/scene_nodes.obj"
          ${watcom}/bin/wdis work/scene_nodes.obj -l=work/scene_nodes.asm
          grep -qi 'scene_node_has_active_children' work/scene_nodes.asm
          grep -qi 'next_scene_node_with_active_children' work/scene_nodes.asm
          ! grep -qi '__CHK' work/scene_nodes.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/scene_state.c --output "$PWD/work/scene_state.obj"
          ${watcom}/bin/wdis work/scene_state.obj -l=work/scene_state.asm
          grep -qi 'scene_lookup_named_word' work/scene_state.asm
          grep -qi 'record_scene_event' work/scene_state.asm
          ! grep -qi '__CHK' work/scene_state.asm
          ${watcomWorkflow}/bin/ef2000-wcc \
            ${source}/decomp/src/scene_indexed.c --output "$PWD/work/scene_indexed.obj"
          ${watcom}/bin/wdis work/scene_indexed.obj -l=work/scene_indexed.asm
          grep -qi 'lookup_scene_node' work/scene_indexed.asm
          grep -qi 'clear_paired_object_marks' work/scene_indexed.asm
          ! grep -qi '__CHK' work/scene_indexed.asm
          for module in buffer_cursor plane_sources object_table_queries scene_ui_flag; do
            ${watcomWorkflow}/bin/ef2000-wcc \
              ${source}/decomp/src/$module.c --output "$PWD/work/$module.obj"
            ${watcom}/bin/wdis work/$module.obj -l=work/$module.asm
            ! grep -qi '__CHK' work/$module.asm
          done
          grep -qi 'buffer_read_word' work/buffer_cursor.asm
          grep -qi 'read_plane_cell' work/plane_sources.asm
          grep -qi 'indexed_object_is_canonical' work/object_table_queries.asm
          grep -qi 'request_scene_refresh' work/scene_ui_flag.asm
          $CC -std=c11 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_object_control_test.c \
            ${source}/decomp/src/object_lookup.c \
            ${source}/decomp/src/object_state.c \
            ${source}/decomp/src/flight_state.c \
            ${source}/decomp/src/object_control.c \
            -o work/object_control_host_test
          work/object_control_host_test
          $CC -std=c11 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_flight_queries_test.c \
            ${source}/decomp/src/object_lookup.c \
            ${source}/decomp/src/flight_queries.c \
            ${source}/decomp/src/flight_activation.c \
            -o work/flight_queries_host_test
          work/flight_queries_host_test
          $CC -std=c11 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_flight_intercept_test.c \
            ${source}/decomp/src/object_lookup.c \
            ${source}/decomp/src/flight_intercept.c \
            ${source}/decomp/src/flight_fuel.c \
            -o work/flight_intercept_host_test
          work/flight_intercept_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_mission_group_flights_test.c \
            ${source}/decomp/src/flak_bursts.c \
            ${source}/decomp/src/mission_group_flights.c \
            ${source}/decomp/src/flight_weapon_choice.c \
            -lm -o work/mission_group_flights_host_test
          work/mission_group_flights_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_object_geometry_test.c \
            ${source}/decomp/src/object_geometry.c \
            ${source}/decomp/src/flight_bearing.c \
            -lm -o work/object_geometry_host_test
          work/object_geometry_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_scene_nodes_test.c \
            ${source}/decomp/src/scene_nodes.c \
            -o work/scene_nodes_host_test
          work/scene_nodes_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_scene_state_test.c \
            ${source}/decomp/src/scene_state.c \
            -o work/scene_state_host_test
          work/scene_state_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_scene_indexed_test.c \
            ${source}/decomp/src/scene_indexed.c \
            -o work/scene_indexed_host_test
          work/scene_indexed_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -DEF_DECOMP_NATIVE=1 -I${source}/decomp/standalone -I${source}/runtime \
            -I${source}/decomp/include \
            ${source}/tests/decomp_renderer_streams_test.c \
            ${source}/decomp/src/renderer_streams.c \
            -o work/renderer_streams_host_test
          work/renderer_streams_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_renderer_sort_queue_test.c \
            ${source}/decomp/src/renderer_sort_queue.c \
            ${source}/decomp/src/renderer_endian_helpers.c \
            -o work/renderer_sort_queue_host_test
          work/renderer_sort_queue_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_bitstream_extended_test.c \
            ${source}/decomp/src/bitstream_extended.c \
            -o work/bitstream_extended_host_test
          work/bitstream_extended_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -Wno-unknown-pragmas -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_graphics_driver_entries_test.c \
            ${source}/decomp/src/graphics_driver_entries.c \
            ${source}/decomp/src/scene_stream.c \
            ${source}/decomp/src/driver_aux_entries.c \
            ${source}/decomp/src/dig_output.c \
            -o work/graphics_driver_entries_host_test
          work/graphics_driver_entries_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_opcode_dos_bridge_test.c \
            ${source}/decomp/src/renderer_opcode_entries.c \
            ${source}/decomp/src/dos_regblock_bridge.c \
            -o work/opcode_dos_bridge_host_test
          work/opcode_dos_bridge_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_mission_callbacks_test.c \
            ${source}/decomp/src/mission_map_callbacks.c \
            ${source}/decomp/src/mission_menu_callbacks.c \
            -o work/mission_callbacks_host_test
          work/mission_callbacks_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_campaign_weapon_callbacks_test.c \
            ${source}/decomp/src/campaign_flags.c \
            ${source}/decomp/src/campaign_callbacks.c \
            ${source}/decomp/src/weapons_panel_callbacks.c \
            ${source}/decomp/src/weapons_panel_actions.c \
            -o work/campaign_weapon_callbacks_host_test
          work/campaign_weapon_callbacks_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_network_callbacks_test.c \
            ${source}/decomp/src/network_settings_callbacks.c \
            ${source}/decomp/src/network_status_callbacks.c \
            -o work/network_callbacks_host_test
          work/network_callbacks_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_environment_params_test.c \
            ${source}/decomp/src/environment_damage_params.c \
            ${source}/decomp/src/environment_mode_flags.c \
            -o work/environment_params_host_test
          work/environment_params_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_environment_gui_088_test.c \
            ${source}/decomp/src/environment_normal.c \
            ${source}/decomp/src/environment_mode_flags.c \
            ${source}/decomp/src/gui_callbacks_088.c \
            ${source}/decomp/src/difficulty_zoom.c \
            ${source}/decomp/src/target_close.c \
            -o work/environment_gui_088_host_test
          work/environment_gui_088_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror \
            -I${source}/decomp/include \
            ${source}/tests/decomp_ui_thunks_089_test.c \
            ${source}/decomp/src/gui_jump_thunks_089.c \
            -o work/ui_thunks_089_host_test
          work/ui_thunks_089_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_gui_callbacks_089_test.c \
            ${source}/decomp/src/gui_callbacks_089.c \
            -o work/gui_callbacks_089_host_test
          work/gui_callbacks_089_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_environment_090_test.c \
            ${source}/decomp/src/environment_scanner_090.c \
            ${source}/decomp/src/environment_values_090.c \
            ${source}/decomp/src/environment_world_090.c \
            -o work/environment_090_host_test
          work/environment_090_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_buffer_plane_test.c \
            ${source}/decomp/src/buffer_cursor.c \
            ${source}/decomp/src/plane_sources.c \
            ${source}/decomp/src/object_table_queries.c \
            ${source}/decomp/src/scene_ui_flag.c \
            ${source}/decomp/src/indexed_objects.c \
            -o work/buffer_plane_host_test
          work/buffer_plane_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_scene_controls_vectors_test.c \
            ${source}/decomp/src/scene_controls.c \
            ${source}/decomp/src/vector_math.c \
            -lm -o work/scene_controls_vectors_host_test
          work/scene_controls_vectors_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_runtime_link_controls_test.c \
            ${source}/decomp/src/link_resolution.c \
            ${source}/decomp/src/runtime_control.c \
            -o work/runtime_link_controls_host_test
          work/runtime_link_controls_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_command_packets_test.c \
            ${source}/decomp/src/command_packets.c \
            -o work/command_packets_host_test
          work/command_packets_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_runtime_predicates_test.c \
            ${source}/decomp/src/hud_symbols.c \
            ${source}/decomp/src/map_row_marker.c \
            ${source}/decomp/src/network_players.c \
            ${source}/decomp/src/planner_dialogs.c \
            ${source}/decomp/src/simulation_clock.c \
            ${source}/decomp/src/planner_groups.c \
            ${source}/decomp/src/tactical_text_entry.c \
            -o work/runtime_predicates_host_test
          work/runtime_predicates_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_ui_grid_helpers_test.c \
            ${source}/decomp/src/effect_trails.c \
            ${source}/decomp/src/simulation_clock.c \
            ${source}/decomp/src/tactical_pick.c \
            ${source}/decomp/src/ui_links.c \
            ${source}/decomp/src/waypoint_route.c \
            ${source}/decomp/src/weapon_slots.c \
            -o work/ui_grid_helpers_host_test
          work/ui_grid_helpers_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_tactical_io_test.c \
            ${source}/decomp/src/tactical_io.c \
            -o work/tactical_io_host_test
          work/tactical_io_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_record_callers_test.c \
            ${source}/decomp/src/record_callers.c \
            -o work/record_callers_host_test
          work/record_callers_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_ui_dispatch_test.c \
            ${source}/decomp/src/sound_effects.c \
            -o work/ui_dispatch_host_test
          work/ui_dispatch_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_packet_status_test.c \
            ${source}/decomp/src/packet_status.c \
            -o work/packet_status_host_test
          work/packet_status_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_record_transitions_test.c \
            ${source}/decomp/src/record_transitions.c \
            -o work/record_transitions_host_test
          work/record_transitions_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_ui_operations_test.c \
            ${source}/decomp/src/ui_operations.c \
            -o work/ui_operations_host_test
          work/ui_operations_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_ui_secondary_test.c \
            ${source}/decomp/src/ui_secondary.c \
            -o work/ui_secondary_host_test
          work/ui_secondary_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_parser_records_test.c \
            ${source}/decomp/src/parser_records.c \
            -o work/parser_records_host_test
          work/parser_records_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_parser_enums_test.c \
            ${source}/decomp/src/parser_enums.c \
            -o work/parser_enums_host_test
          work/parser_enums_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_parser_line_records_test.c \
            ${source}/decomp/src/parser_line_records.c \
            -o work/parser_line_records_host_test
          work/parser_line_records_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_runtime_small_ops_test.c \
            ${source}/decomp/src/clock_waits.c \
            ${source}/decomp/src/combat_result.c \
            ${source}/decomp/src/flight_inputs.c \
            ${source}/decomp/src/hit_record.c \
            -o work/runtime_small_ops_host_test
          work/runtime_small_ops_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_runtime_indexed_test.c \
            ${source}/decomp/src/slot_callbacks.c \
            ${source}/decomp/src/x32_pool.c \
            -o work/runtime_indexed_host_test
          work/runtime_indexed_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -ffunction-sections -Wl,--gc-sections \
            -I${source}/decomp/include \
            ${source}/tests/decomp_event_wrappers_test.c \
            ${source}/decomp/src/cockpit_labels.c \
            ${source}/decomp/src/planner_dialogs.c \
            ${source}/decomp/src/simulation_step.c \
            -o work/event_wrappers_host_test
          work/event_wrappers_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_marker_packets_test.c \
            ${source}/decomp/src/marker_packets.c \
            -o work/marker_packets_host_test
          work/marker_packets_host_test
          $CC -std=c11 -O2 -Wall -Wextra -Werror -DEF_DECOMP_HOST_TEST=1 \
            -I${source}/decomp/include \
            ${source}/tests/decomp_status_values_test.c \
            ${source}/decomp/src/status_values.c \
            -o work/status_values_host_test
          work/status_values_host_test
          cp work/fixture.asm "$out"
        '';
        highscores-reconstruction = pkgs.runCommand "ef2000-highscores-check" {
          nativeBuildInputs = [ pkgs.stdenv.cc ];
        } ''
          $CXX -std=c++17 -O2 -Wall -Wextra -Werror \
            ${source}/tests/ef2000_highscores_test.cpp \
            ${source}/runtime/ef2000_highscores.cpp \
            -o ef2000-highscores-test
          ./ef2000-highscores-test
          touch "$out"
        '';
        highscores-differential = pkgs.runCommand "ef2000-highscores-differential-check" {
          nativeBuildInputs = [ pkgs.python3 ];
        } ''
          ${highscoresDifferential}/bin/ef2000-highscores-differential --help > "$out"
          grep -q -- '--random-cases' "$out"
          cd ${source}
          unset EF2000_EXE
          PYTHONDONTWRITEBYTECODE=1 python3 -m unittest \
            tests.test_highscores_differential -q
        '';
        gui-assets = pkgs.runCommand "ef2000-gui-assets-check" {
          nativeBuildInputs = [ pkgs.python3 ];
        } ''
          ${guiAssetsWorkflow}/bin/ef2000-gui-assets --help > "$out"
          grep -q 'inventory' "$out"
          grep -q 'extract' "$out"
          cd ${source}
          unset EF2000_DATA_DIR
          PYTHONDONTWRITEBYTECODE=1 python3 -m unittest tests.test_gui_assets -q
        '';
        windows-layout = pkgs.runCommand "ef2000-windows-layout-check" {
          nativeBuildInputs = [ pkgs.file ];
        } ''
          for target in win64 win32; do
            case "$target" in
              win64) dist=${win64.dist} ;;
              win32) dist=${win32.dist} ;;
            esac
            dir="$dist/ef2000-${version}-$target"
            test -s "$dir/ef2000-unicorn-cpp.exe"
            test -s "$dir/SDL3.dll"
            test -n "$(find "$dir" -maxdepth 1 -iname '*unicorn*.dll' -print -quit)"
            file "$dir/ef2000-unicorn-cpp.exe" | grep -q 'PE32'
          done
          touch "$out"
        '';
        help = pkgs.runCommand "ef2000-help-check" {} ''
          ${package}/bin/ef2000 --help > "$out"
        '';
        version = pkgs.runCommand "ef2000-version-check" {} ''
          test "$(${package}/bin/ef2000 --version)" = ${lib.escapeShellArg "ef2000 ${version}"}
          touch "$out"
        '';
        layout = pkgs.runCommand "ef2000-layout-check" {} ''
          for path in bin/ef2000 share/ef2000 share/applications/ef2000.desktop \
            share/metainfo/io.github.grumbel.ef2000.metainfo.xml share/man/man6/ef2000.6.gz \
            share/icons/hicolor/48x48/apps/ef2000.png; do
            if [ ! -e "${package}/$path" ]; then
              echo "Missing installed EF2000 path: $path" >&2
              exit 1
            fi
          done
          touch "$out"
        '';
        integration = pkgs.runCommand "ef2000-integration-check" {
          nativeBuildInputs = [ pkgs.desktop-file-utils pkgs.appstream ];
        } ''
          desktop-file-validate ${package}/share/applications/ef2000.desktop
          appstreamcli validate --no-net \
            ${package}/share/metainfo/io.github.grumbel.ef2000.metainfo.xml
          touch "$out"
        '';
        man = pkgs.runCommand "ef2000-man-check" {
          nativeBuildInputs = [ pkgs.gzip pkgs.mandoc ];
        } ''
          set -o pipefail
          gzip -cd ${package}/share/man/man6/ef2000.6.gz | mandoc -T lint
          touch "$out"
        '';
        reuse = pkgs.runCommand "ef2000-reuse-check" {
          nativeBuildInputs = [ pkgs.reuse ];
        } ''
          cd ${completeSource}
          reuse lint
          touch "$out"
        '';
      };
        func-differential = pkgs.runCommand "ef2000-func-differential-check" {
          nativeBuildInputs = [ python ];
        } ''
          ${funcDifferential}/bin/ef2000-func-differential --help > "$out"
          grep -q -- '--patch' "$out"
          cd ${source}
          PYTHONDONTWRITEBYTECODE=1 ${python}/bin/python3 -m unittest \
            tests.test_func_differential -q
        '';
        replay-suite = pkgs.runCommand "ef2000-replay-suite-check" {
          nativeBuildInputs = [ pkgs.python3 ];
        } ''
          ${replaySuite}/bin/ef2000-replay-suite --help > "$out"
          grep -q -- '--baseline-repeats' "$out"
          cd ${source}
          PYTHONDONTWRITEBYTECODE=1 python3 -m unittest \
            tests.test_replay_suite -q
        '';
      devShells.${system}.default = pkgs.mkShell {
        inputsFrom = [ package ];
        packages = [ python pkgs.ghidra ghidraWorkflow watcom watcomCompat watcomWorkflow highscoresDifferential omfInplace guiAssetsWorkflow ] ++ devCommands ++ (with pkgs; [
          gcc binutils qemu-user dosbox-x cmake ninja gdb ccache
        ]);
        GHIDRA_HOME = ghidraHome;
        WATCOM = "${watcom.unwrapped}";
        INCLUDE = "${watcom.unwrapped}/h:${watcom.unwrapped}/lh";
        EF2000_SDL_LIBRARY = "${pkgs.sdl3}/lib/libSDL3.so";
        EF2000_VERSION = version;
        shellHook = ''
          export EF2000_SOURCE="$PWD"
          export EF2000_BUILD_DIR="''${EF2000_BUILD_DIR:-/tmp/ef2000-build}"
          export EF2000_ICON_BMP="$EF2000_SOURCE/data/icons/ef2000.bmp"
          printf '\nEF2000 development shell (Debug build, SDL3, Unicorn)\n'
          printf '  Source:    %s\n' "$EF2000_SOURCE"
          printf '  Build:     %s\n' "$EF2000_BUILD_DIR"
          printf '  Build type: %s (set CMAKE_BUILD_TYPE to override)\n\n' "''${CMAKE_BUILD_TYPE:-Debug}"
          printf 'Development commands:\n'
          printf '  ef2000-configure [CMAKE_ARGS]   Configure Ninja and link ./build for clangd\n'
          printf '  ef2000-build [BUILD_ARGS]       Configure if needed, then build\n'
          printf '  ef2000-run [GAME_ARGS]          Build and run the original DOS game on Linux\n'
          printf '  ef2000-run-gdb [GAME_ARGS]      Build and debug the native game ELF in GDB\n\n'
          printf 'Portable original-code emulator (experimental, slower than native):\n'
          printf '  nix run .#ef2000-unicorn -- /path/to/EF2000\n'
          printf '                                  Native C++ Unicorn/SDL3 menu and flight frontend\n'
          printf '  nix run .#ef2000-unicorn-py -- --data-dir /path/to/EF2000\n'
          printf '                                  Deprecated slow Python frontend\n'
          printf '  nix run .#unicorn-probe -- /path/to/_EF2000.EXE\n'
          printf '                                  Run bounded headless startup diagnostics\n\n'
          printf 'Windows MinGW cross-builds (original game assets are not included):\n'
          printf '  nix build .#ef2000-win64-zip    Windows x64 executable plus SDL3/Unicorn DLLs\n'
          printf '  nix build .#ef2000-win32-zip    Windows x86 executable plus SDL3/Unicorn DLLs\n\n'
          printf '  python tools/unicorn_backend.py /path/to/_EF2000.EXE --windowed\n'
          printf '                                  Direct Unicorn backend for development\n\n'
          printf 'Ghidra reverse engineering (original executable stays external):\n'
          printf '  ef2000-ghidra import /path/to/_EF2000.EXE\n'
          printf '                                  Import SHA-pinned X-32 image once\n'
          printf '  ef2000-ghidra decompile 0xe9a24 0x8b274\n'
          printf '                                  Export targeted pseudo-C and incoming references\n'
          printf '  ef2000-ghidra export-all --custom-storage-fallback\n'
          printf '                                  Export all recognized functions to pseudo-C\n'
          printf '  ef2000-ghidra function-facts\n'
          printf '                                  Export read-only per-function references and branches\n'
          printf '  ef2000-ghidra subsystem-map --seed 0x4aa0\n'
          printf '                                  Rank possible subsystem neighbors without rerunning Ghidra\n'
          printf '  ef2000-ghidra audit-flow-gaps\n'
          printf '                                  Audit suspicious fall-through decoding gaps\n'
          printf '  ef2000-ghidra audit-body-holes 0x9820\n'
          printf '                                  Inspect disconnected function-body spans\n'
          printf '  ef2000-ghidra repair-boundaries\n'
          printf '                                  Audit nine pinned function-body repairs (read-only)\n'
          printf '  nix run .#ghidra-ef2000 -- --help\n'
          printf '                                  Same workflow without entering the dev shell\n'
          printf '  ghidra                          Open Ghidra GUI\n\n'
          printf 'OpenWatcom (v2 default, 1.9 available for comparison):\n'
          printf '  ef2000-wcc decomp/src/MODULE.c  Compile recovered C to decomp/build/MODULE.obj\n'
          printf '  wdis decomp/build/MODULE.obj    Disassemble OpenWatcom OMF\n\n'
          printf 'Original game in DOSBox-X (reference; leaves the installation unchanged):\n'
          printf '  nix run .#ef2000-dosbox -- /path/to/EF2000 [--cd IMAGE] [--config]\n\n'
          printf 'Recovered C compiled by OpenWatcom, as a DOS game in DOSBox-X:\n'
          printf '  NIXPKGS_ALLOW_UNFREE=1 nix run --impure .#ef2000-watcom -- /path/to/EF2000\n\n'
          printf 'Standalone decomp bootstraps (not playable yet):\n'
          printf '  nix run .#ef2000-decomp -- /path/to/EF2000 [--dump-frames DIR]\n'
          printf '                                  GCC-built Linux recovered-C executable\n'
          printf '  nix run .#ef2000-decomp-watcom OpenWatcom DOS executable in DOSBox-X\n'
          printf '  nix run .#ef2000-hybrid -- /path/to/EF2000 --objects DIR\n'
          printf '                                  Original-game hybrid with recovered OMF\n'
          printf '                                  (--override-input ef2000 path:/path/to/EF2000 for no args)\n\n'
          printf '  ef2000-omf-inplace --help       Pack a reviewed, in-place-only OMF patch\n\n'
          printf 'Original/native high-score differential replay (requires your EF2000.EXE):\n'
          printf '  ef2000-highscores-differential /path/to/_EF2000.EXE --random-cases 300\n'
          printf '                                  Compare guest routines to reconstructed C++\n'
          printf '  nix run .#highscores-differential -- /path/to/_EF2000.EXE\n\n'
          printf 'GUI archaeology (requires original DID archives):\n'
          printf '  ef2000-gui-assets inventory /path/to/EF2000\n'
          printf '  ef2000-gui-assets extract /path/to/EF2000 gui/mainmenu.gui iff/256/newgui03.lbm --out local/gui-assets\n'
          printf '                                  Export menu scripts, structured JSON and PNGs\n\n'
          printf 'Examples:\n'
          printf '  ef2000-run --data-dir /path/to/EF2000 --windowed\n'
          printf '  ef2000-run-gdb --data-dir /path/to/EF2000 --verbose\n'
          printf '  ef2000-run --help               List game, display and diagnostic options\n'
          printf '  nix develop -c ef2000-run --data-dir /path/to/EF2000\n\n'
          printf 'The original game assets are external; all guest writes go to a run overlay.\n'
          printf 'Run logs and extracted startup.elf are saved in each run output directory.\n\n'
        '';
      };
    };
}
