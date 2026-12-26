# src: the program

- `main.cpp` only creates the implementations and hands them to the interface. It is the only file that knows both `infra` and `ui`.
- The code follows the DDD layers, one directory and one CMake library each: `domain` (entities, rules and contracts), `application` (use cases) and `infra` (OpenCV, Tesseract, files, PDF, autran). Never create another layer beside them, nor link a library to one it may not know; [ARCHITECTURE.md](../ARCHITECTURE.md) has the table. Inside each, a directory per domain (`documents`, `scanning`).
- The domain depends on neither Qt Quick nor Qt Multimedia, and no third-party type, such as OpenCV's, crosses into it.
- `ui/` holds the interface: C++ types registered with `QML_ELEMENT`, and the screens in `ui/qml/`, in the QML module `Asuka`. A new screen goes in the list in `ui/CMakeLists.txt`.
- QML shows state and passes on what the user does; rules, files and image work stay in C++. Image work never runs on the interface's thread: `Scanner` has a thread of its own for it.
- Errors of the infrastructure are exceptions (`StorageError`), and none leaves the thread it was thrown in: `ui` turns them into a `failed` signal.
- Every text the user sees goes through `qsTr`, in English. After changing one, run `cmake --build build --target update_translations` and translate it in `translations/`.
- Code for a single platform stays in `infra`, behind a contract.

The code must build with C++20 and Qt 6.8, the minimum `CMakeLists.txt` declares, even though the dev shell brings newer ones.
