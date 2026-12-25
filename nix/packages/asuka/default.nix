{
  lib,
  stdenv,
  cmake,
  ninja,
  qt6,
  src,
  ...
}:
stdenv.mkDerivation rec {
  pname = "asuka";
  version = "dev";
  inherit src;
  nativeBuildInputs = [
    cmake
    ninja
    qt6.wrapQtAppsHook
  ];
  buildInputs = [
    qt6.qtbase
    qt6.qtdeclarative
  ]
  ++ lib.optionals stdenv.hostPlatform.isLinux [ qt6.qtwayland ];
  cmakeFlags = [ (lib.cmakeFeature "ASUKA_VERSION" version) ];
  doCheck = true;
  # The build sandbox has no screen.
  env.QT_QPA_PLATFORM = "offscreen";
  preCheck = ''
    export QT_PLUGIN_PATH=${lib.makeSearchPath qt6.qtbase.qtPluginPrefix buildInputs}
    export QML_IMPORT_PATH=${lib.makeSearchPath qt6.qtbase.qtQmlPrefix buildInputs}
  '';
  meta.mainProgram = "asuka";
}
