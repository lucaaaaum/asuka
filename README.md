# asuka

streamlining book scanning

asuka turns a printed book into a file with nothing but a camera. Point your phone at the open book and turn the pages: asuka watches the camera's live feed, scans each page and puts the whole book together as a PDF at the end. From there, [autran](https://github.com/lucaaaaum/autran) can turn it into an EPUB.

## Status

> [!WARNING]
> asuka is a prototype: it scans books with the camera and makes PDFs, on Linux only. Phones and EPUB come next.

[ROADMAP.md](ROADMAP.md) lists what comes next, open questions included.

## How it will work

1. Start a book and point the camera at it.
2. Turn the pages. asuka scans each one from the live feed, with no button to press.
3. Review the pages, and scan again the ones that did not turn out well.
4. Export the book as a PDF or, through autran, as an EPUB.

asuka is made for phones first, and runs on the desktop too.

## Building it

*Just use nix*:

```sh
nix build .#asuka
```

CMake works too, as long as you have Qt 6.8 or later, OpenCV 4, Tesseract 5 and a C++20 compiler:

```sh
cmake -B build -G Ninja
cmake --build build
```

## Developing

`nix develop` (or direnv with `use flake`) gives Qt, CMake and the rest of the tools. Run the tests with `ctest --test-dir build --output-on-failure`.

Work for a version gathers in `release/vX.Y.Z` through pull requests; merging it into `main` tags the version.

## License

asuka is licensed under the [PolyForm Noncommercial License 1.0.0](LICENSE).
