{
  lib,
  stdenv,
  cmake,
  dejavu_fonts,
  makeFontsConf,
  ninja,
  opencv,
  pkg-config,
  qt6,
  tesseract,
  src,
  ...
}:
let
  languages = tesseract.override {
    enableLanguages = [
      "eng"
      "por"
    ];
  };
  tessdata = "${languages}/share/tessdata";
in
stdenv.mkDerivation rec {
  pname = "asuka";
  version = "dev";
  inherit src;
  nativeBuildInputs = [
    cmake
    ninja
    pkg-config
    qt6.qttools
    qt6.wrapQtAppsHook
  ];
  buildInputs = [
    languages
    opencv
    qt6.qtbase
    qt6.qtdeclarative
    qt6.qtmultimedia
  ]
  ++ lib.optionals stdenv.hostPlatform.isLinux [ qt6.qtwayland ];
  cmakeFlags = [
    (lib.cmakeFeature "ASUKA_VERSION" version)
    # Tesseract's pkg-config file also links libraries that are not in
    # buildInputs, and CMake drops their paths from what it installs.
    (lib.cmakeBool "CMAKE_INSTALL_RPATH_USE_LINK_PATH" true)
  ];
  qtWrapperArgs = [ "--set-default TESSDATA_PREFIX ${tessdata}" ];
  passthru = { inherit tessdata; };
  doCheck = true;
  # The build sandbox has no screen.
  env.QT_QPA_PLATFORM = "offscreen";
  env.TESSDATA_PREFIX = tessdata;
  preCheck = ''
    export FONTCONFIG_FILE=${makeFontsConf { fontDirectories = [ dejavu_fonts ]; }}
    export QT_PLUGIN_PATH=${lib.makeSearchPath qt6.qtbase.qtPluginPrefix buildInputs}
    export QML_IMPORT_PATH=${lib.makeSearchPath qt6.qtbase.qtQmlPrefix buildInputs}
  '';
  meta.mainProgram = "asuka";
}
