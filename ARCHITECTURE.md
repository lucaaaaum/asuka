# Architecture

The sections up to [Design](#design) describe only what is implemented. [Design](#design) describes what is decided but not built yet; [ROADMAP.md](ROADMAP.md) lists every planned item, open questions included.

## Program

`src/main.cpp` starts Qt and loads `Main` from the QML module `Asuka`, whose files live in `src/qml/`. The program exits with an error when that window cannot be created. The window only shows the program's name and version so far.

The version is set at build time (`ASUKA_VERSION`, a CMake option): `dev`, or the version on release tags.

## Tests

`tests/` builds `qml_tests`, a Qt Quick Test program that runs every `tst_*.qml` in that directory. CTest runs it, and so does `nix build`.

## Design

### Platforms

asuka is a single Qt Quick program for every platform, made for phones first: every screen is designed for a phone held in one hand or lying on a stand, then adapted to the desktop.

### Scanning

The camera stays in live feed while the user turns the pages, and asuka scans each page from it. At the end, the scanned pages become one PDF.

### Layers

`src/` will follow DDD, as lum and ranka do: `domain` holds value objects and contracts, `application` the use cases, and `infra` the implementations that talk to the outside world (camera, files, autran). The interface, in `src/qml/`, only shows state and passes on what the user does.

### autran

[autran](https://github.com/lucaaaaum/autran) converts the PDF into an EPUB. asuka only hands it the PDF: OCR and the EPUB's making stay in autran. autran reads a PDF through the images in it (`pdfimages`), so each page of asuka's PDF is a single image.
