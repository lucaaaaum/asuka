# src: the program

- `main.cpp` only starts Qt and loads the QML module `Asuka`.
- `qml/` holds the interface, as the module `Asuka`. A new file goes in `QML_FILES` in `CMakeLists.txt`, with its `QT_RESOURCE_ALIAS`, so it is loaded without the `qml/` directory in its path.
- The C++ code goes in one directory per DDD layer, created with its first file: `domain` (value objects, rules and contracts), `application` (use cases) and `infra` (camera, files, autran). Never create another layer beside them.
- The domain depends on neither Qt Quick nor Qt Multimedia, and no third-party type crosses into it.
- QML shows state and passes on what the user does; rules, files and image work stay in C++, which reaches QML through types registered with `QML_ELEMENT`.
- Code for a single platform stays in `infra`, behind a contract.

The code must build with C++20 and Qt 6.8, the minimum `CMakeLists.txt` declares, even though the dev shell brings newer ones.
