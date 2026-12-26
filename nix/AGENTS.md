# Nix environment and package

The dev environment is a Nix flake (`flake.nix`, loaded through direnv `use flake`). Its `default` shell brings everything the package builds with (Qt 6, OpenCV, Tesseract, CMake and Ninja), plus `clang-tools` and `nixfmt`, and points Qt at its plugins and QML modules and Tesseract at its language data, so `./build/src/asuka` runs from the shell. It has no Android toolchain yet.

The package lives in `nix/packages/asuka` (`.#asuka`, also the default), and runs the tests without a screen while it builds. Its `version` attribute reaches the program through the `ASUKA_VERSION` CMake option. It is `dev` everywhere but on release tags (see the `release` skill, `.agents/skills/release/SKILL.md`), which rewrite that exact line; keep it as `  version = "dev";`. A new library goes in its `buildInputs`, which the shell takes too.

`flake.lock` pins `nixpkgs` (unstable) and `flake-utils`. Update it with `nix flake update`, and check `nix build .#asuka` before committing it. Format every Nix file with `nixfmt`.
