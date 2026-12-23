const blocks = ["if", "unless", "each", "pushTo", "pushOnceTo"]
const tags = [...blocks, "component", "slot"]

function name($, value) {
  return field("name", alias(value, $.directive_name))
}

function tail($) {
  return seq(optional($.trim), $._line_end)
}

function block($, tag) {
  return seq(
    $._at,
    name($, tag),
    field("arguments", $.arguments),
    tail($),
    repeat(field("body", $._item)),
    repeat($.branch),
    field("end", alias($[`_end_${tag}`], $.end_directive)),
  )
}

module.exports = grammar({
  name: "edge",
  extras: ($) => [],
  conflicts: ($) => [[$.branch]],
  word: ($) => $.directive_name,
  reserved: {
    global: ($) => ["else", "elseif", "end", ...tags.map((tag) => `end${tag}`)],
    escaped: ($) => [],
  },
  externals: ($) => [
    $.text,
    $._at,
    $._line_end,
    $._argument_content,
    $._double_content,
    $._triple_content,
  ],

  rules: {
    document: ($) => repeat($._item),
    _item: ($) =>
      choice(
        $.text,
        $.expression,
        $.raw_expression,
        $.escaped_expression,
        $.comment,
        $.directive,
        $.escaped_directive,
        $.block,
        $.component,
        $.slot,
      ),

    expression: ($) =>
      seq(
        "{{",
        field("content", alias($._double_content, $.expression_content)),
        "}}",
      ),
    raw_expression: ($) =>
      seq(
        "{{{",
        field("content", alias($._triple_content, $.expression_content)),
        "}}}",
      ),
    escaped_expression: ($) =>
      choice(
        seq("@{{", optional($._double_content), "}}"),
        seq("@{{{", optional($._triple_content), "}}}"),
      ),
    comment: ($) => seq("{{--", repeat(choice(/[^-]+/, "-")), "--}}"),

    directive_name: ($) => /[a-zA-Z_.]+/,
    trim: ($) => /[ \t]*~/,
    arguments: ($) =>
      seq(
        optional(/[ \t]{1,2}/),
        "(",
        optional(
          field("content", alias($._argument_content, $.expression_content)),
        ),
        ")",
      ),
    directive: ($) =>
      seq(
        $._at,
        optional("!"),
        field("name", $.directive_name),
        optional(field("arguments", $.arguments)),
        tail($),
      ),
    escaped_directive: ($) =>
      seq(
        $._at,
        "@",
        optional("!"),
        field("name", reserved("escaped", $.directive_name)),
        optional(field("arguments", alias($._escaped_arguments, $.arguments))),
        tail($),
      ),
    _escaped_arguments: ($) =>
      seq(optional(/[ \t]{1,2}/), "(", optional($._argument_content), ")"),

    block: ($) => choice(...blocks.map((tag) => block($, tag))),
    component: ($) =>
      choice(
        block($, "component"),
        seq(
          $._at,
          "!",
          name($, "component"),
          field("arguments", $.arguments),
          tail($),
        ),
      ),
    slot: ($) => block($, "slot"),
    branch: ($) =>
      seq(
        $._at,
        choice(
          name($, "else"),
          seq(name($, "elseif"), field("arguments", $.arguments)),
        ),
        tail($),
        repeat(field("body", $._item)),
      ),
    ...Object.fromEntries(
      tags.map((tag) => [
        `_end_${tag}`,
        ($) => seq($._at, name($, choice("end", `end${tag}`)), tail($)),
      ]),
    ),
  },
})
