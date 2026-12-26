# Architecture

The sections up to [Design](#design) describe only what is implemented. [Design](#design) describes what is decided but not built yet; [ROADMAP.md](ROADMAP.md) lists every planned item, open questions included.

## Project Structure

The project follows a [DDD (Domain-Driven Design)](https://en.wikipedia.org/wiki/Domain-driven_design) kind of pattern, as lum does, with a clear separation of concerns between the domain, application and infrastructure layers. We do not follow a strict DDD approach, but we do keep the domain layer free of infrastructure concerns.

The project is structured as follows:

- `src/main.cpp`: The entry point, which creates the implementations and hands them to the interface;
- `src/domain/`: Contains the domain layer, which defines the entities, their rules and the contracts the infrastructure fulfills;
- `src/application/`: Contains the application layer, the use cases that orchestrate the domain;
- `src/infra/`: Contains the infrastructure layer, which fulfills the domain's contracts with OpenCV, Tesseract, the file system and Qt's PDF writer;
- `src/ui/`: Contains the interface: the C++ types QML sees and, in `src/ui/qml/`, the screens. It is to asuka what `cmd/lum/handlers` is to lum: it calls the layers and holds no rule of its own;
- `translations/`: Contains the interface's texts in every language but English, the language of the source;
- `tests/`: Contains the tests, in a directory per layer;
- `nix/`: Contains the Nix package.

Each layer is a CMake library linked only to the layers it may know, so a wrong dependency does not compile:

| Library | Knows |
|---|---|
| `asuka_domain` | Qt Core and Qt Gui, for value types such as `QImage` and `QUuid`. |
| `asuka_application` | `asuka_domain`. |
| `asuka_infra` | `asuka_domain`, OpenCV and Tesseract. |
| `asuka_ui` | `asuka_application`, Qt Quick and Qt Multimedia. |

Only `main.cpp` knows both the interface and the infrastructure.

## Adherence to standards

Where a standard exists, we follow it instead of coming up with our own design. Each domain below lists the standards it follows.

## Domains

### Common

#### Domain Rules

- Every entity has a UUID and every date is in UTC;
- A failure to read or write is a `StorageError`, which the interface shows without losing what was already scanned.

#### Standards

- [UUID](https://www.rfc-editor.org/rfc/rfc9562) (RFC 9562): Ids;
- [RFC 3339](https://www.rfc-editor.org/rfc/rfc3339): Dates and times.

### Documents

The Documents domain (`src/domain/documents`) is responsible for the books the user scans. It provides the following entity and contracts:

- `Document`: A scanned book: its title, its status, its dates and the ids of its pages, in order;
- `DocumentRepository`: Where documents and the images of their pages are kept;
- `PdfWriter`: What turns the pages into a PDF.

#### Domain Rules

- A `Document` is `scanning` from its creation until the user finishes it, then `finished`. It may stay `scanning` for as long as the user wants: they leave and come back whenever they need to;
- A new page takes a `finished` document back to `scanning`, since its PDF no longer has every page;
- Only a document with pages can be finished;
- A title is never blank and has at most 500 characters;
- A new document is only stored with its first page, so giving up before it leaves nothing behind;
- Every page is stored as soon as it is scanned, so closing the app loses nothing;
- The PDF has one image per page, in the order of the document, and the document's title. It is written one page at a time, so memory does not grow with the book.

#### Use cases

- `renameDocument` changes a document's title;
- `finishDocument` writes the PDF and only then marks the document as `finished`, telling its progress page by page.

#### Storage

`FileDocumentRepository` keeps a directory per document in the application's data directory (`~/.local/share/asuka/documents` on Linux):

```
<document id>/
  document.json      the title, the status, the dates and the ids of the pages
  document.pdf       once finished
  pages/<page id>.jpg
```

Every file is written to a temporary one and then renamed, so a crash never leaves half a file. A document that cannot be read is left out of the list, with a warning in the log, and stays on disk.

#### Standards

- [PDF](https://www.iso.org/standard/75839.html) (ISO 32000): The exported book;
- [JPEG](https://www.iso.org/standard/18902.html) (ISO/IEC 10918): The images of the pages.

### Scanning

The Scanning domain (`src/domain/scanning`) is responsible for telling, from the camera's live feed, when there is a new page to scan. It provides the following types and contract:

- `PageOutline`: The four corners of a page, relative to the frame's size;
- `PageLook`: The light and dark areas of a page, blind to its text, where a hand or a turning sheet shows;
- `PageFingerprint`: The details of a page, free of what every page of a book shares, such as the lighting, the line spacing and the fold of an open book, which tell one page from another. They are compared region by region, and each printed region counts the same, so a likeness in one place does not hide that the others differ. Of two blank pages nothing is sure;
- `PageText`: The words read from a page;
- `PageTracker`: Follows the page from frame to frame and tells in which `ScanPhase` it is;
- `PageImaging`: The contract that finds a page in a frame and flattens it;
- `TextReader`: The contract that reads the text of a page;
- `ScanSettings`: What the user chose about scanning, kept by a `ScanSettingsRepository`.

#### Domain Rules

- The phase is `searching` with no page in sight, `steadying` while a page that may be new is not yet still, `settled` when it is, and `scanned` once it is dealt with, until something happens;
- **A turn brings a page.** After a page is scanned, asuka waits for something to disturb it: the page moves, leaves the view, or a hand or a sheet covers part of it. Whatever is there once everything is still again for 0.8 s is taken for a new page. A page that clearly differs from the last one counts as turned too, even when the turn itself was not seen;
- A settled page is left out only when it is beyond doubt the last one again, as when a hand passes by. In doubt it is scanned: the user sees a repeated page and deletes it, but may only miss a skipped one once the book is closed;
- When the user chooses to compare the text, and both pages could be read, their words decide first: many in common are the same page, and hardly any, another. Between the two, or with a page that cannot be read, the looks decide;
- A frame or two without the page, up to 0.25 s, do not start it over. Slow changes, such as daylight or a tired hand, are not a turn;
- When the user comes back to a document, its last page is not scanned again;
- Of the frames seen while the page was still, the sharpest one is scanned.

#### Use cases

`ScanSession` is the scanning of one document. Each frame goes through `observe`, which finds the page, flattens it, asks the tracker for the phase and, when a page settles, stores it unless it is the last one again. It answers with what the interface shows: the phase, the outline, the preview of the page as it will be stored and the number of pages. `discardLastPage` takes the last page back, so it can be scanned again.

#### Finding the page

`OpenCvPageImaging` looks for the largest convex shape with four corners in a small gray copy of the frame, both by its edges and by its brightness, and leaves out the ones too small, too skewed or as big as the frame. The page is flattened by undoing the perspective, at the resolution it has in the frame.

When the user chooses an area, only that part of the frame is searched, and how large a page must be is measured against it. The outline stays relative to the whole frame, so the page is still flattened from the frame at full resolution.

#### Reading the text

`TesseractTextReader` reads a page with [Tesseract](https://tesseract-ocr.github.io), in the system's language and in English, from the language data in `TESSDATA_PREFIX` or where Linux distributions keep it. It keeps only the words read with confidence, since a blurred page yields made-up ones. It reads a page at most once, only after a turn, and takes about a second. Without the data, the setting cannot be turned on.

#### Settings

`FileScanSettingsRepository` keeps the settings in `asuka.ini`, in the application's configuration directory. `comparesText`, off by default, turns on the comparison by text; it applies from the next time a document is opened to scan. `area` is the part of the frame where pages are looked for, the whole of it by default; an area too small or outside the frame counts as the whole frame. It applies at once.

## Interface

The interface is written in Qt Quick with the default style of Qt Quick Controls, which is each platform's own where there is one. It has four screens, in a stack:

- **Library** (`LibraryScreen`): The documents, the most recently changed first, each with its first page, its number of pages and whether it is finished. The user renames or deletes one, opens it, or starts a new one;
- **Scan** (`ScanScreen`): The camera's live feed with the page's outline over it, the preview of the page as it will be stored and what to do now. *Choose the area* shows a box over the feed (`ScanArea`), which the user moves and resizes around the book, with nothing scanned meanwhile; the rest of the feed stays in view, darkened. *Finish* turns the document into a PDF. A new document and an unfinished one open here;
- **Document** (`DocumentScreen`): The pages of a finished document, which the user opens as a PDF or goes on scanning;
- **Settings** (`SettingsScreen`): What the user can choose, reached from the library.

The camera is handed to `Main` as a parameter, the system's default one unless told otherwise, so tests run without any.

The C++ types behind them are `LibraryModel` (the list), `Scanner` (the scanning of a document), `Settings` and `ImageView` (which draws an image kept in memory).

### Threads

The interface's thread never works on images. `Scanner` hands frames to a thread of its own, one at a time, and drops those that arrive while one is being worked on, so the feed never lags behind the camera. The same thread writes the PDF, after any page still being stored.

### Languages

Texts are written in English in the source and translated into Portuguese in `translations/`. The interface follows the system's language.

## Startup Routine

1. Load the translation of the system's language, if there is one.
2. Create the repositories, the page imaging, the text reader and the PDF writer, and hand them to `LibraryModel`, `Settings` and `Scanner`.
3. Load `Main` from the QML module `Asuka`, and exit with an error when it cannot be created.

The version is set at build time (`ASUKA_VERSION`, a CMake option): `dev`, or the version on release tags.

## Design

### Platforms

asuka is a single Qt Quick program for every platform, made for phones first: every screen is designed for a phone held in one hand or lying on a stand, then adapted to the desktop.

### autran

[autran](https://github.com/lucaaaaum/autran) converts the PDF into an EPUB. asuka only hands it the PDF: OCR and the EPUB's making stay in autran. autran reads a PDF through the images in it (`pdfimages`), which is why each page of asuka's PDF is a single image.
