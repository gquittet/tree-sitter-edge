# tree-sitter-edge

Tree-sitter grammar for Edge.js templates (`.edge`). The language name is
`edge`. The grammar targets the syntax of Edge.js 6.5.1.

## Development

Use Node.js, npm and a C compiler. The CLI version is pinned in package.json.

```sh
npm ci
npm run generate
npm test
npx tree-sitter parse path/to/template.edge
```

Add examples and expected trees to `test/corpus` when changing the grammar.
Regenerate the files in `src` after editing `grammar.js`. The external scanner
in `src/scanner.c` is handwritten.

## Syntax tree

- A `document` contains host language `text` and Edge nodes. Text can span
  fragments of HTML tags, attributes, scripts and styles.
- `expression` and `raw_expression` expose their contents as
  `content: (expression_content)`, excluding the delimiters. Directive
  `arguments` use the same field inside parentheses. Escaped expressions,
  escaped directives and comments expose no JavaScript injection ranges.
- Directives start on their own line, optionally indented. A `block` groups
  `@if`, `@unless`, `@each`, `@pushTo` or `@pushOnceTo` with its body,
  branches and matching generic or named end directive.
- Explicit components and slots have dedicated nodes. `@!component(...)`
  is self-closing. Unknown names, including project-specific component
  shortcuts, are standalone directives. For example, `@ui.modal()` cannot
  open a block without knowing the project's component registry.

The scanner counts parentheses in arguments and braces in expressions.
It does not parse JavaScript. The Edge compiler remains responsible for
diagnostics. Editor queries and integrations are maintained separately.

## Local inspection in Neovim

On Linux, build a shared library from the repository root.

```sh
npx tree-sitter build -o edge.so
```

From the same directory, open an Edge template in Neovim and run these
commands to inspect the syntax tree for this session.

```vim
:lua vim.treesitter.language.add("edge", { path = vim.fn.getcwd() .. "/edge.so" })
:setlocal filetype=edge
:InspectTree
```

## Neovim releases

Pushing a version tag such as `v0.1.0` runs the release workflow. It builds
the checked-in parser and scanner for Linux, macOS and Windows on x64 and
ARM64. After all six builds succeed, the workflow creates a GitHub release
with assets named `edge-{linux,macos,windows}-{x64,arm64}.so`. The binaries
use the native format of each target and share Neovim's `.so` suffix.

The `:EdgeInstall` command in `edgejs.nvim` pins a release tag. Keep the
asset names in sync with the plugin when publishing new versions.
