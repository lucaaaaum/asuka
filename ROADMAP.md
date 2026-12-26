# Roadmap

## Foundations

### Releases

- [x] Release branches (`release/vX.Y.Z`, `hotfix/vX.Y.Z`) into `main`, the branch name being the version.
- [x] Nix flake with the Qt dev shell and the `asuka` package.
- [x] CI on every PR: `nix build` on `x86_64-linux` and `aarch64-linux`, tests included.
- [x] Release rules check on PRs into `main` and `support/vN`.
- [x] Release workflow: version tag and release notes on merge.
- [ ] Android package (APK) attached to each release.
- [ ] Desktop packages attached to each release.

### Tests

- [ ] At least 90% code coverage, required by CI on every pull request and before every release.
- [ ] Recorded camera feeds as test data, so scanning is tested without a camera.

### Program

- [x] A window, on Qt Quick.
- [x] DDD layers (`domain`, `application`, `infra`), with the interface apart from them.
- [x] Interface in Portuguese and English, following the system's language.
- [x] Settings screen.
- [ ] A theme of its own.

### Platforms

- [ ] Android.
- [ ] Android dev shell in the flake.
- [ ] iOS.
- [x] Linux.
- [ ] Windows.
- [ ] macOS.
- [ ] Decide: where Qt for Android comes from in the dev shell.
- [ ] Decide: the oldest Android and iOS versions supported.

## Scanning

### Camera

- [x] Live feed of the camera.
- [ ] Camera permission, asked for when the first book is started.
- [ ] Choice of camera, the back one by default.
- [ ] Flashlight.
- [ ] Screen kept on while scanning.

### Pages

- [x] Page found in the live feed, with its outline drawn over it.
- [x] Area of the feed where pages are looked for, chosen on the screen.
- [x] Preview of the page as it will be stored.
- [x] Page scanned on its own once it is still, from its sharpest frame.
- [x] Turned page detected from the turn itself; in doubt, scanned.
- [x] Setting: compare the text of the pages, read with Tesseract (off by default).
- [ ] Setting: compare matching points of the pages (off by default).
- [ ] Setting: read the page numbers to find missing pages (off by default).
- [ ] Page scanned by hand when it cannot be found.
- [ ] Sound and vibration when a page is scanned.
- [ ] Setting: a button to scan each page instead.
- [ ] Two facing pages scanned at once and split.
- [ ] Decide: the library that finds the pages (OpenCV or another).
- [ ] Decide: scanned pages taken from the live feed's frames or from a full-resolution photo.
- [ ] Decide: a page put together from the sharpest parts of many frames, as the camera passes over it.

### Image

- [x] Perspective corrected and page cropped.
- [ ] Curvature of the open book flattened.
- [ ] Shadows removed and contrast evened out.
- [ ] Fingers holding the page removed.
- [ ] Setting: color, grayscale or black and white.

## Books

- [x] Book in progress kept on the device, page by page, so closing the app loses nothing.
- [x] List of the books scanned.
- [x] Title of a book, renamed and deleted from the list.
- [ ] Author and language of a book.
- [x] Last page scanned again.
- [ ] Review of the pages: reorder, delete, rotate, adjust the crop and scan again.
- [ ] Warning about pages that seem to be missing or blurred.
- [ ] Decide: how a book is stored on the device.

## Export

### PDF

- [x] PDF with one image per page, in the book's order.
- [x] Progress of the PDF.
- [ ] Canceling the PDF.
- [x] Title in the PDF's metadata.
- [ ] Author and language in the PDF's metadata.
- [ ] Setting: quality of the images.
- [x] PDF opened in the system's own viewer.
- [ ] Saving and sharing through the system's own dialogs.

### EPUB

- [ ] Conversion of the PDF into an EPUB through autran.
- [ ] Progress of the conversion, and canceling it.
- [ ] Language and author of the book passed on to autran.
- [ ] A way for other programs to run autran without its terminal interface, in autran.
- [ ] Decide: how autran runs on a phone, where Poppler, Tesseract and ImageMagick are not installed (on a server, on a computer in the same network or built into the app).
