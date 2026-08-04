# Qt 6 Internationalization (i18n) & Localization (l10n)

A practical guide to translating Qt / Qt Quick (QML) applications.

---

## Part I — Concepts

### 1. Introduction

Qt provides a mature, end-to-end system for making applications speak multiple languages. The same toolchain works for both C++ and QML, and the two can share a single set of translation files.

This document focuses on **Qt 6** with **CMake** and **QML**, while still covering the underlying C++ mechanisms that power everything.

### 2. Internationalization (i18n)

**Internationalization** is the process of designing and writing an application so that it can be adapted to different languages and regions **without engineering changes**.

In practice this means:

- Never hard-code user-visible strings.
- Mark every user-visible string for extraction.
- Support different plural rules, text directions (LTR/RTL), number/date formats, etc.
- Keep layout flexible so translated text of different lengths still fits.

### 3. Localization (l10n)

**Localization** is the actual adaptation of the internationalized application to a specific language and region. It includes:

- Translating strings.
- Providing locale-specific resources (images, audio, etc.).
- Adjusting formats (dates, numbers, currencies, units).
- Handling cultural conventions.

i18n is done by developers; l10n is mostly done by translators (with help from tools).

### 4. Why Translation is Needed

- Reach a global user base.
- Legal / regulatory requirements in some markets.
- Better user experience and perceived quality.
- Competitive advantage.
- Accessibility for non-English speakers.

### 5. Qt Translation Architecture

```
Source code (C++ / QML)
        │
        ▼  lupdate
   .ts files  (XML, human-readable)
        │
        ▼  Qt Linguist (human translation)
   .ts files  (now contain translations)
        │
        ▼  lrelease
   .qm files  (binary, compact)
        │
        ▼  QTranslator / QQmlEngine
   Runtime lookup & display
```

Key components:

| Component              | Role                                      |
|------------------------|-------------------------------------------|
| `lupdate`              | Extracts translatable strings → `.ts`     |
| Qt Linguist            | GUI for translators                       |
| `lrelease`             | Compiles `.ts` → binary `.qm`             |
| `QTranslator`          | Loads `.qm` and provides translations     |
| `qsTr()` / `tr()`      | Marks strings at source level             |
| `qt_add_translations`  | CMake convenience API (Qt 6.2+)           |

### 6. Translation APIs

#### `qsTr()` (QML)

The primary function in QML:

```qml
Text {
    text: qsTr("Hello World")
}
```

- Context is usually the QML file name (without path).
- Supports disambiguation, comments, and plurals.

#### `tr()` (C++)

Member function of `QObject` (and classes that inherit it):

```cpp
label->setText(tr("Hello World"));
```

- Context is the class name by default.
- Can be overridden with `Q_CLASSINFO` or explicit context.

#### `qsTranslate()` (QML)

Allows an explicit context:

```qml
text: qsTranslate("MyContext", "Hello World")
```

#### `QCoreApplication::translate()` (C++)

Static function that does not require a `QObject`:

```cpp
QString s = QCoreApplication::translate("MyContext", "Hello World");
```

#### Other useful helpers

| Function / Macro          | Purpose                              |
|---------------------------|--------------------------------------|
| `qsTrId()` / `QT_TRID_NOOP` | ID-based translation               |
| `QT_TR_NOOP` / `QT_TRANSLATE_NOOP` | Mark strings without translating at that point |
| `qsTr(...).arg(...)`      | Placeholders                         |
| `%n`                      | Plural forms                         |

---

## Part II — Building a Translation Project

### 7. Project Structure

A typical layout for a Qt Quick application:

```
MyApp/
├── CMakeLists.txt
├── main.cpp
├── Main.qml
├── qml/
│   └── ... other QML files
└── i18n/                    # or translations/
    ├── qml_en.ts            # source language (optional)
    ├── qml_de.ts
    ├── qml_fr.ts
    └── qml_ja_JP.ts
```

For pure C++ applications the `.ts` files are often named after the target:

```
translations/
├── myapp_de.ts
└── myapp_fr.ts
```

### 8. Configuring CMake

Minimal modern setup (Qt 6.5+ recommended):

```cmake
cmake_minimum_required(VERSION 3.16)

project(MyApp VERSION 1.0 LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Quick LinguistTools)

qt_standard_project_setup(
    REQUIRES 6.5
    I18N_TRANSLATED_LANGUAGES de fr ja_JP
    # I18N_SOURCE_LANGUAGE en   # default is English
)

qt_add_executable(MyApp main.cpp)

qt_add_qml_module(MyApp
    URI MyApp
    VERSION 1.0
    QML_FILES
        Main.qml
)

qt_add_translations(MyApp
    TS_FILE_BASE qml
    TS_FILE_DIR i18n
    RESOURCE_PREFIX /qt/qml/MyApp/i18n
)
```

Key points:

- `LinguistTools` is required for the translation CMake functions.
- `I18N_TRANSLATED_LANGUAGES` tells Qt which languages you support.
- For QML, `TS_FILE_BASE` is conventionally `qml`.
- `RESOURCE_PREFIX` must match the location the QML engine expects (usually next to the main QML file under `/i18n`).

### 9. Understanding `qt_add_translations()`

Introduced in Qt 6.2 and significantly improved in Qt 6.7+.

It is a convenience wrapper that:

1. Runs `lupdate` (creates/updates `.ts` files).
2. Runs `lrelease` (produces `.qm` files).
3. Embeds the `.qm` files into a Qt resource (by default under `/i18n`).

Common signatures:

```cmake
# Modern (Qt 6.7+) – languages come from qt_standard_project_setup
qt_add_translations(MyApp)

# Explicit files
qt_add_translations(MyApp
    TS_FILES
        i18n/qml_de.ts
        i18n/qml_fr.ts
)

# Full control for QML
qt_add_translations(MyApp
    TS_FILE_BASE qml
    TS_FILE_DIR i18n
    RESOURCE_PREFIX /qt/qml/MyApp/i18n
    LUPDATE_OPTIONS -no-obsolete
    LRELEASE_OPTIONS -idbased          # only for ID-based workflow
)
```

Generated targets:

- `update_translations` / `<target>_lupdate`
- `release_translations` / `<target>_lrelease`

### 10. Marking Strings for Translation

#### QML

```qml
// Simple
text: qsTr("Save")

// With disambiguation
text: qsTr("Save", "Save document")

// With translator comment
//: This is the button that saves the current document
text: qsTr("Save")

// Placeholders
text: qsTr("Hello %1").arg(userName)

// Plurals
text: qsTr("%n item(s)", "", count)
```

#### C++

```cpp
// Inside a QObject subclass
tr("Save")
tr("Save", "Save document")

// Outside QObject
QCoreApplication::translate("MainWindow", "Save")

// Mark without translating (for later use)
const char *msg = QT_TR_NOOP("Save");
// later:
tr(msg);
```

**Best practices for marking:**

- Always use `qsTr()` / `tr()` for user-visible text.
- Prefer `.arg()` over string concatenation.
- Provide context/disambiguation when the same English word has different meanings.
- Add `//:` comments for translators when the meaning is not obvious.
- Never translate debug messages, log output, or internal identifiers.

### 11. Running `update_translations`

```bash
cmake --build . --target update_translations
# or
cmake --build . --target MyApp_lupdate
```

This runs `lupdate` and updates (or creates) the `.ts` files with all newly marked strings.

### 12. Translation Source Files (`.ts`)

`.ts` files are XML files. Example structure:

```xml
<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="de_DE">
<context>
    <name>Main</name>
    <message>
        <location filename="Main.qml" line="12"/>
        <source>Hello World</source>
        <translation>Hallo Welt</translation>
    </message>
</context>
</TS>
```

- Kept under version control.
- Human-readable and merge-friendly.
- Contain source text, translations, comments, and location information.

### 13. Translating with Qt Linguist

1. Open the `.ts` file(s) in **Qt Linguist**.
2. Set source and target languages if prompted.
3. Translate each string.
4. Mark strings as “Finished” when done.
5. Save.

Useful features:

- Side-by-side view for multiple languages.
- Validation of accelerators, plurals, placeholders.
- Phrase book / translation memory.
- Context comments from the developer (`//:` and `//~`).

### 14. Running `release_translations`

```bash
cmake --build . --target release_translations
# or
cmake --build . --target MyApp_lrelease
```

This runs `lrelease` and produces the binary `.qm` files. In a normal CMake build the `.qm` files are also generated automatically when the application target is built.

### 15. Binary Translation Files (`.qm`)

- Compact binary format.
- Fast to load.
- Not human-editable.
- Embedded into the application resources by `qt_add_translations` (default prefix `/i18n`).
- Can also be shipped as external files next to the executable.

### 16. Runtime Language Switching

#### Automatic loading (QML)

When using `QQmlApplicationEngine` and the conventional `qml_*.qm` naming + correct resource prefix, the engine can load translations automatically based on the system locale or `Qt.uiLanguage`.

#### Explicit loading (C++)

```cpp
QTranslator translator;
if (translator.load(QLocale(), "qml", "_", ":/qt/qml/MyApp/i18n")) {
    qApp->installTranslator(&translator);
}
```

#### Dynamic switching

```cpp
// C++
void switchLanguage(const QString &lang)
{
    qApp->removeTranslator(&m_translator);
    if (m_translator.load(QLocale(lang), "qml", "_", ":/i18n")) {
        qApp->installTranslator(&m_translator);
        // For QML:
        engine->retranslate();
    }
}
```

```qml
// QML – simplest way with modern Qt
Button {
    text: qsTr("Switch Language")
    onClicked: Qt.uiLanguage = Qt.uiLanguage === "en" ? "de" : "en"
}
```

Changing `Qt.uiLanguage` (or `QJSEngine::uiLanguage`) triggers retranslation of all `qsTr()` strings.

### 17. Useful Commands

```bash
# Update .ts files from source
lupdate . -ts i18n/qml_de.ts i18n/qml_fr.ts

# Or via CMake
cmake --build . --target update_translations

# Compile .ts → .qm
lrelease i18n/*.ts

# Or via CMake
cmake --build . --target release_translations

# Open in Linguist
linguist i18n/qml_de.ts
```

### 18. Complete Workflow Diagram

```
┌────────────────────┐
│  Write code with   │
│  qsTr() / tr()     │
└─────────┬──────────┘
          │
          ▼
┌────────────────────┐
│  cmake --build     │
│  --target          │
│  update_translations│  ← lupdate
└─────────┬──────────┘
          │
          ▼
┌────────────────────┐
│  Edit .ts files    │
│  in Qt Linguist    │
└─────────┬──────────┘
          │
          ▼
┌────────────────────┐
│  cmake --build     │
│  --target          │
│  release_translations│ ← lrelease
└─────────┬──────────┘
          │
          ▼
┌────────────────────┐
│  .qm files embedded│
│  or shipped        │
└─────────┬──────────┘
          │
          ▼
┌────────────────────┐
│  QTranslator /     │
│  QQmlEngine loads  │
│  translations at   │
│  runtime           │
└────────────────────┘
```

---

## Part III — Inside Qt

### 19. Build Time vs Runtime

| Phase       | Tools / Components              | Output          |
|-------------|---------------------------------|-----------------|
| Build time  | `lupdate`, `lrelease`, CMake    | `.ts` → `.qm`   |
| Runtime     | `QTranslator`, `QQmlEngine`     | Translated UI   |

### 20. How `lupdate` Parses Source Code

- Scans C++ and QML for known macros/functions (`tr`, `qsTr`, `QT_TR_NOOP`, etc.).
- Respects contexts, disambiguation strings, and translator comments.
- Can be told which files to include/exclude.
- Merges new strings into existing `.ts` files without destroying existing translations.
- Supports `-no-obsolete` to remove vanished strings.

### 21. Translation Contexts

A context disambiguates identical source strings that have different meanings.

- **C++**: defaults to the class name (`MyWindow::tr("Save")`).
- **QML**: defaults to the QML file name (`Main`).
- Can be overridden with `qsTranslate("ExplicitContext", "Save")` or `QCoreApplication::translate`.

### 22. How `QObject::tr()` Works

```cpp
QString QObject::tr(const char *sourceText,
                    const char *disambiguation = nullptr,
                    int n = -1) const
{
    return QCoreApplication::translate(
        metaObject()->className(),  // context
        sourceText,
        disambiguation,
        n);
}
```

It ultimately calls the installed `QTranslator` objects.

### 23. How `qsTr()` Works

In QML, `qsTr()` is provided by the QML engine. It:

1. Determines the current context (usually the file name).
2. Looks up the string in the active translators.
3. Falls back to the source text if no translation is found.
4. Reacts to changes of `Qt.uiLanguage` / `QJSEngine::uiLanguage`.

### 24. How `QTranslator` Loads QM Files

```cpp
bool QTranslator::load(const QLocale &locale,
                       const QString &filename,
                       const QString &prefix = QString(),
                       const QString &directory = QString(),
                       const QString &suffix = QString());
```

Typical call for QML:

```cpp
translator.load(QLocale(), "qml", "_", ":/qt/qml/MyApp/i18n");
// looks for qml_de.qm, qml_de_DE.qm, etc.
```

The search order tries increasingly general locale names until a match is found.

### 25. Multiple Translators

You can install several `QTranslator` instances:

```cpp
qApp->installTranslator(&appTranslator);
qApp->installTranslator(&qtBaseTranslator);   // for Qt’s own strings
```

They are queried in reverse order of installation (most recently installed first).

### 26. Translator Search Order

When a translation is requested:

1. The most recently installed `QTranslator` is asked.
2. If it returns an empty string (or does not contain the key), the next one is tried.
3. If none provide a translation, the original source text is returned.

### 27. Missing Translation Fallback

- If a string has no translation in the loaded `.qm` file, the source text is shown.
- If the entire `.qm` file for the requested language is missing, the application falls back to the source language (usually English).
- You can install a “null” translator or keep the previous translator to avoid falling back to English unintentionally.

### 28. Runtime Language Switching Internals

1. Remove the old translator (`removeTranslator`).
2. Load the new `.qm` file into a `QTranslator`.
3. Install the new translator (`installTranslator`).
4. For QML: call `QQmlEngine::retranslate()` (or change `Qt.uiLanguage`, which triggers the same mechanism).
5. All `qsTr()` / `tr()` bindings that are still alive are re-evaluated.

### 29. Why QM Files Are Binary

- Much smaller than XML.
- Faster to load and parse.
- Harder to accidentally edit or corrupt.
- Can be compressed further by the resource system.

### 30. Complete Translation Lifecycle

```
Developer marks strings with qsTr()/tr()
        │
        ▼
lupdate extracts → .ts files (under VCS)
        │
        ▼
Translators work in Qt Linguist
        │
        ▼
lrelease compiles → .qm files
        │
        ▼
CMake embeds .qm into resources (or ships them)
        │
        ▼
Application starts → QTranslator / QQmlEngine loads matching .qm
        │
        ▼
User switches language → retranslate() → UI updates
```

---

## Best Practices

1. **Mark early, mark everything**  
   Use `qsTr()` / `tr()` from the first day. Retrofitting is painful.

2. **Never concatenate user-visible strings**  
   Use `.arg()` or `%n` so translators can reorder words.

3. **Provide context**  
   Identical English words often need different translations. Use disambiguation or explicit contexts.

4. **Add translator comments**  
   `//: What this string means` and `//~ meta data` save translation rounds.

5. **Keep source language consistent**  
   Prefer English (or another single language) as the source language of all strings.

6. **Use the modern CMake API**  
   Prefer `qt_standard_project_setup` + `qt_add_translations` over manual `lupdate`/`lrelease` rules.

7. **Name QML translation files with the `qml_` prefix**  
   This is required for automatic loading by `QQmlApplicationEngine`.

8. **Test with long translations and RTL languages**  
   German, Finnish, Arabic, Hebrew quickly expose layout problems.

9. **Handle plurals correctly**  
   Always use the `%n` form; different languages have different plural rules.

10. **Ship Qt’s own translations** if you use standard dialogs  
    Load `qtbase_*.qm` (and others) so “OK”, “Cancel”, etc. are translated.

11. **Prefer resource embedding for simple apps**  
    External `.qm` files are useful when you want to add languages without rebuilding.

12. **Keep `.ts` files in version control; treat `.qm` as build artifacts** (unless you ship them externally).

13. **Use ID-based translation (`qsTrId`) for very large projects**  
    It decouples source text changes from translation keys, but requires more discipline.

14. **Test runtime language switching**  
    Make sure every visible string updates and that no stale translators remain installed.

---

## Quick Reference

| Task                        | Command / API                                      |
|-----------------------------|----------------------------------------------------|
| Mark string (QML)           | `qsTr("text")`                                     |
| Mark string (C++)           | `tr("text")`                                       |
| Update .ts files            | `cmake --build . --target update_translations`     |
| Compile .qm files           | `cmake --build . --target release_translations`    |
| Load translator             | `QTranslator::load(...)` + `installTranslator`     |
| Switch language (QML)       | `Qt.uiLanguage = "de"`                             |
| Force QML retranslate       | `engine.retranslate()`                             |

---

*Document written for Qt 6.5+ with CMake and Qt Quick. APIs may receive small improvements in later Qt 6 releases; always consult the official documentation for the exact version you target.*
