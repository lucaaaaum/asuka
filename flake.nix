{
  description = "asuka, the book scanner";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs?ref=nixpkgs-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
    }:
    flake-utils.lib.eachDefaultSystem (
      system:
      let
        pkgs = import nixpkgs {
          inherit system;
        };
        asuka = pkgs.callPackage ./nix/packages/asuka/default.nix { src = self; };
        qtModules = map (module: module.out) asuka.buildInputs;
      in
      {
        packages = {
          inherit asuka;
          default = asuka;
        };
        devShells.default = pkgs.mkShell {
          inputsFrom = [ asuka ];
          packages = with pkgs; [
            clang-tools
            nixfmt
          ];
          # Qt finds its plugins and QML modules through the wrapper Nix puts
          # around the package, which a program run from build/ does not have.
          shellHook = ''
            export QT_PLUGIN_PATH=${pkgs.lib.makeSearchPath pkgs.qt6.qtbase.qtPluginPrefix qtModules}
            export QML_IMPORT_PATH=${pkgs.lib.makeSearchPath pkgs.qt6.qtbase.qtQmlPrefix qtModules}
            unset QML2_IMPORT_PATH
            export TESSDATA_PREFIX=${asuka.tessdata}
          '';
        };
      }
    );
}
