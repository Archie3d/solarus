/*
 * Copyright (C) 2014-2018 Christopho, Solarus - http://www.solarus-games.org
 *
 * Solarus Quest Editor is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus Quest Editor is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#include "widgets/lua_syntax_highlighter.h"
#include "editor_style.h"
#include <QApplication>
#include <QVariant>

namespace SolarusEditor {

/**
 * @brief Creates a Lua syntax highlighter.
 * @param document The text document to highlight.
 */
LuaSyntaxHighlighter::LuaSyntaxHighlighter(QTextDocument* document) :
    QSyntaxHighlighter(document) {

  const EditorStyle* style = qobject_cast<const EditorStyle*>(qApp->style());
  if (style != nullptr) {
    connect(style, &EditorStyle::actual_mode_changed,
            this, &LuaSyntaxHighlighter::create_rules);
  }
  create_rules();
}

/**
 * @brief Creates or recreates highlighting rules.
 */
void LuaSyntaxHighlighter::create_rules() {

  const ModeInfo& mode_info = EditorStyle::get_mode_info();

  rules.clear();
  HighlightingRule rule;

  // Keywords.
  QTextCharFormat keyword_format;
  keyword_format.setForeground(mode_info.lua_keyword_color);
  keyword_format.setFontWeight(QFont::Bold);
  const QStringList keyword_patterns = {
    "\\band\\b",
    "\\bbreak\\b",
    "\\bdo\\b",
    "\\belse\\b",
    "\\belseif\\b",
    "\\bend\\b",
    "\\bfalse\\b",
    "\\bfor\\b",
    "\\bfunction\\b",
    "\\bif\\b",
    "\\bin\\b",
    "\\blocal\\b",
    "\\bnil\\b",
    "\\bnot\\b",
    "\\bor\\b",
    "\\brepeat\\b",
    "\\breturn\\b",
    "\\bthen\\b",
    "\\btrue\\b",
    "\\buntil\\b",
    "\\bwhile\\b"
  };

  for (const QString& pattern : keyword_patterns) {
    rule.pattern = QRegularExpression(pattern);
    rule.format = keyword_format;
    rules.append(rule);
  }

  // "self".
  {
    QTextCharFormat self_format;
    self_format.setForeground(mode_info.lua_self_color);
    rule.pattern = QRegularExpression("\\bself\\b");
    rule.format = self_format;
    rules.append(rule);
  }

  // Function/method names: an identifier followed by "(", allowing spaces
  // around it (e.g. "table.insert(", "map : on_started (", "print (").
  // The identifier may optionally be preceded by "." or ":" (table/object
  // member) but this is not required, so plain calls like "foo()" and
  // function definitions like "function foo()" are matched too.
  // Lua keywords immediately followed by "(" (e.g. "if (", "while (") are
  // excluded since they are not function names.
  {
    QTextCharFormat function_format;
    function_format.setForeground(mode_info.lua_function_color);
    rule.pattern = QRegularExpression(
        "(?:[.:]\\s*)?\\b"
        "(?!(?:and|break|do|else|elseif|end|false|for|function|if|in|local|"
        "nil|not|or|repeat|return|then|true|until|while)\\b)"
        "([A-Za-z_]\\w*)\\s*(?=\\()"
    );
    rule.format = function_format;
    rules.append(rule);
  }

  // Operators (Lua 5.1 set: multi-character ones first so they are not
  // split into their individual characters).
  {
    QTextCharFormat operator_format;
    operator_format.setForeground(mode_info.lua_operator_color);
    rule.pattern = QRegularExpression("==|~=|<=|>=|\\.\\.|[+\\-*/%^#<>=]");
    rule.format = operator_format;
    rules.append(rule);
  }

  // Number literals (integers, decimals, exponents and hexadecimal).
  {
    QTextCharFormat number_format;
    number_format.setForeground(mode_info.lua_number_color);
    rule.pattern = QRegularExpression(
        "\\b0[xX][0-9a-fA-F]+\\b"
        "|\\b\\d+\\.?\\d*(?:[eE][+-]?\\d+)?\\b"
        "|\\.\\d+(?:[eE][+-]?\\d+)?\\b"
    );
    rule.format = number_format;
    rules.append(rule);
  }

  // Strings.
  {
    QTextCharFormat string_format;
    string_format.setForeground(mode_info.literal_string_color);
    rule.pattern = QRegularExpression("\"[^\"]*\"");
    rule.format = string_format;
    rules.append(rule);

    rule.pattern = QRegularExpression("'[^']*'");
    rule.format = string_format;
    rules.append(rule);
  }

  // Comments.
  {
    QTextCharFormat single_line_comment_format;
    single_line_comment_format.setForeground(mode_info.comment_color);
    single_line_comment_format.setFontItalic(true);
    // Avoid to highlight comments in strings,
    // and don't match the --[[ marker.
    rule.pattern = QRegularExpression(
        R"((?<![-\\])--(?!\[\[)(?![^\n]*?(?:\\["']))[^\n]*)"
    );
    rule.format = single_line_comment_format;
    rules.append(rule);

    comment_start_pattern = QRegularExpression("--\\[\\[");
    comment_end_pattern = QRegularExpression("\\]\\]");
    QTextCharFormat multi_line_comment_format;
    multi_line_comment_format.setForeground(mode_info.comment_color);
  }

  rehighlight();
}

/**
 * @brief Highlights part of the document.
 * @param text The text to highlight.
 */
void LuaSyntaxHighlighter::highlightBlock(const QString& text) {

  for (const HighlightingRule& rule : std::as_const(rules)) {
    QRegularExpression pattern(rule.pattern);
    QRegularExpressionMatchIterator match_iterator = pattern.globalMatch(text);

    while (match_iterator.hasNext()) {
      QRegularExpressionMatch match = match_iterator.next();

      if (match.lastCapturedIndex() == 0) {
        // Only the full regexp matched.
        setFormat(static_cast<int>(match.capturedStart(0)), static_cast<int>(match.capturedLength(0)), rule.format);
      } else {
        // There are some inner captures: only highlight them and not the full regexp.
        for (int i = 1; i <= match.lastCapturedIndex(); ++i) {
          const int index = static_cast<int>(match.capturedStart(i));
          if (index != -1) {
            setFormat(index, static_cast<int>(match.capturedLength(i)), rule.format);
          }
        }
      }
    }
  }
  setCurrentBlockState(0);

  int start_index = 0;
  if (previousBlockState() != 1) {
    start_index = static_cast<int>(comment_start_pattern.match(text).capturedStart());
  }

  while (start_index >= 0) {
    QRegularExpressionMatch match = comment_end_pattern.match(text, start_index);
    const int end_index = static_cast<int>(match.capturedStart());
    int comment_length;
    if (end_index == -1) {
      setCurrentBlockState(1);
      comment_length = static_cast<int>(text.length()) - start_index;
    } else {
      comment_length = end_index - start_index
          +  static_cast<int>(match.capturedLength());
    }
    QTextCharFormat multi_line_comment_format;
    multi_line_comment_format.setForeground(EditorStyle::get_mode_info().comment_color);
    multi_line_comment_format.setFontItalic(true);
    setFormat(start_index, comment_length, multi_line_comment_format);
    match = comment_start_pattern.match(text, start_index + comment_length);
    start_index = static_cast<int>(match.capturedStart());
  }
}

}
