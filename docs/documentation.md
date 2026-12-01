# Doxygen documentation

Documentation has two source locations with different purposes:

- API comments remain beside declarations in `app/modules/imu/include/imu.h` and
  `app/include/application.h`, where code and its contract can be reviewed together.
- This `docs` directory holds the human-written guides and the Doxygen build
  configuration, `Doxyfile`.

The generated HTML goes into `docs/_build/html`, which is ignored by Git.
Edit comments or Markdown sources, then regenerate; do not edit generated HTML.

## Generate

Install Doxygen and make its executable available on PATH. The previously
downloaded temporary executable was inside an old build directory and was
removed during cleanup. Use the [official Doxygen distribution](https://www.doxygen.nl/download.html)
or your Linux distribution's package manager for a persistent installation.

From the repository root, on PowerShell or Bash:

```sh
cd docs
doxygen Doxyfile
```

Run from `docs`: the Doxyfile's input and output paths are relative to the working
directory. Doxygen creates `_build`; no firmware build or SDK compiler is needed.
Open `_build/html/index.html` from this directory in a browser.

## Configuration

| Setting | Purpose |
| --- | --- |
| `INPUT` | Read the public headers, module README and guides in this folder |
| `FILE_PATTERNS = *.h *.md` | Document headers and Markdown rather than private C implementation |
| `USE_MDFILE_AS_MAINPAGE` | Use the module README as the generated homepage |
| `OUTPUT_DIRECTORY = _build` | Keep generated files separate from authored guides |
| `WARN_AS_ERROR = YES` | Fail generation when Doxygen reports a documentation warning |

For APIs, use `/** ... */` comments with `@brief`, `@param`, and `@retval` or
`@return`. Describe units, buffer ownership, threading constraints and failure
behavior. `@defgroup` and `@ingroup` organize related interfaces in the output.

`globals.html` is a generated index of symbols. `index.html` is the main entry
point. Both are rebuilt from the same source comments and configuration.
