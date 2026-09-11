---
name: solarus-editor-translation-update
description: Use whenever new user-visible text is added, renamed, or removed in the Solarus Editor (Qt) UI — a new tr() call in editor/src, a new/changed <string> in an editor/src/**/*.ui file, a new dialog, label, checkbox, button, menu entry, or tooltip. Covers finding the right Qt Linguist context, avoiding duplicate <source> entries for words already translated elsewhere, and adding translations to all 6 editor/translations/*.ts files without the huge line-churn diff that a full lupdate run produces.
---

# Adding translations for new Solarus Editor UI text

The Solarus Editor is a Qt app. Every `tr("...")` call in `editor/src/**/*.cpp`
and every `<string>` inside a `<property name="text">` in `editor/src/**/*.ui`
is a translatable string, tracked in six Qt Linguist files under
`editor/translations/`: `solarus_editor_{de,es,fr,pt_BR,zh_CN,zh_TW}.ts`. They
compile to `.qm` files at build time via `qt6_add_translation` (see
`editor/cmake/AddQtFiles.cmake`) — a string with no matching `<message>` in a
`.ts` file just falls back to showing the raw English source at runtime, so a
missing translation is a silent gap, not a build error.

Whenever you add, rename, or remove a piece of UI text, add the corresponding
entries to **all six** `.ts` files in the same commit. Do this by hand,
surgically — do not run `lupdate` across the whole source tree. `lupdate`
re-scans every source file and rewrites the `line="N"` attribute of every
`<location>` in the project, so a single new label turns into a diff touching
hundreds of unrelated lines across six files. The project's real history
(e.g. commit `fc2e38852`, "Added translations for enum user property type
feature") shows the actual convention: small, hand-written, pure-addition
diffs — only the new strings' `<message>` blocks are added, nothing else in
the file moves.

## The `.ts` file structure

Each file is Qt Linguist XML, organized into `<context>` blocks, one per C++
class (using its fully-namespaced name, e.g. `SolarusEditor::EditEntityDialog`
— not just `EditEntityDialog`). Inside a context, each distinct English
string is one `<message>`:

```xml
<message>
    <location filename="../src/widgets/edit_entity_dialog.cpp" line="1145"/>
    <location filename="../src/widgets/edit_entity_dialog.cpp" line="1153"/>
    <source>Right</source>
    <translation>Droite</translation>
</message>
```

A `<message>` can have several `<location>` lines: Qt deduplicates by
`(context, source text)`, so if the same English string is used at several
call sites in the same class, it's one `<message>` with one `<location>` per
call site — never two `<message>` blocks with the same `<source>` in the same
context (Qt Linguist treats that as a duplicate/error).

## Step by step

1. **Find every new/changed translatable string** you introduced. For C++,
   grep the diff for `tr("`. For `.ui` files, look for new or edited
   `<property name="text"><string>...</string></property>` entries. Note the
   exact English text and the file + line number of each call site.

2. **Identify the context name.** It's almost always the enclosing class,
   with its namespace (check an existing entry from that same `.cpp`/`.ui`
   file in any already-populated `.ts` file to get the exact spelling, e.g.
   `grep -n "edit_entity_dialog.cpp" solarus_editor_fr.ts` and look at the
   nearest `<name>...</name>` above the match).

3. **Check for an existing `<message>` with the same `<source>` in that
   context first.** Short, generic labels (`"Left"`, `"Right"`, `"Cancel"`,
   direction/side words, etc.) are frequently reused across unrelated
   features. If you find one:
   - Don't add a new `<message>`. Add one more `<location .../>` line inside
     the existing block, right before `</source>`, pointing at your new call
     site.
   - Otherwise, insert a brand-new `<message>` block. Put it right before the
     context's closing `</context>` — that's where the project's own history
     adds new entries for a feature, and it keeps the diff a clean append.

4. **Pick the translated text.**
   - If the concept already has an established translation elsewhere in the
     *same* file (e.g. "Up"/"Down" already translated for a direction field,
     and you're now adding "Top"/"Bottom"), reuse that wording instead of
     inventing a new one — consistency inside one app matters more than a
     "more precise" alternative.
   - For genuinely new labels, write a natural, idiomatic phrase in each
     language rather than a literal word-for-word translation, matching the
     terse label style already used for section headers in that dialog
     (short nouns/adjectives like "Rotation", "Flip", "Playback" — not full
     sentences).
   - It's fine to produce your own best-effort translation for all six
     languages even without native fluency: getting the English `<source>`
     exact and the XML structure right matters most, native speakers can
     refine wording later. Never leave a language out.

5. **Do this identically across all six files** — same context, same new
   `<location>`/`<message>` shape, only the `<translation>` text differs per
   language.

6. **Validate and verify:**
   - XML sanity check per file:
     ```bash
     python3 -c "import xml.etree.ElementTree as ET; ET.parse('editor/translations/solarus_editor_fr.ts')"
     ```
   - Diff shape check — every touched file should be a pure addition:
     ```bash
     git diff --stat -- editor/translations/
     ```
     If you see far more churn than the number of strings you added, you (or
     a tool) probably ran a full `lupdate` — revert and redo by hand.
   - Build check — compiles `.ts` → `.qm` and reports how many translations
     are "unfinished" (missing a `<translation>`):
     ```bash
     cmake --build editor/build
     ```
     Look for a line like `Generated N translation(s) (N finished and 0
     unfinished)` for each of the six languages; `0 unfinished` confirms every
     new `<message>` you added actually has translated text.

## Doing several new strings at once

When a single feature adds more than one or two strings (as is typical), a
short Python script that walks all six files in one pass is far less
error-prone than six rounds of manual XML editing — build a small dict of
`{lang: {string_key: translation}}`, locate the target `<context>` block with
a regex, do the location-append / message-insert logic once, and run it
against every file. Validate with the XML parser check above afterward.

## If you notice a pre-existing, unrelated mistranslation

While digging through a `.ts` file for context (e.g. copy-pasted text from
the wrong language, or a translation that clearly doesn't match its source),
don't silently "fix" it as a drive-by change — it's out of scope for a
translation-*addition* task and would blur the diff. Mention it to the user
and let them decide whether to file it separately.
