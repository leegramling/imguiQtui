# CSS-like theme files

The theme parser intentionally supports a small styling language. It is not a browser CSS engine and does not implement Qt stylesheets.

## Variants and semantic palette roles

Themes begin with the built-in light and dark palettes. Override shared roles with `:root`, or set a role for one variant with `:root[theme="light"]` or `:root[theme="dark"]`:

```css
:root[theme="light"] {
  --window-background: #f5f7fb;
  --surface-background: #ffffff;
  --text: #192238;
  --muted-text: #596579;
  --border: #8f9bad;
  --accent: #285cba;
  --selection: #d6e3fb;
  --hover: #e9eef7;
  --active: #c4d5f1;
  --disabled-text: #7d8796;
  --disabled-surface: #e6e9ee;
}
```

Role values must use six digit hexadecimal colors (`#RRGGBB`). A root role updates the semantic palette and its mapped defaults for widgets; later widget-type and class rules override those defaults.

## Widget and class rules

Supported type selectors are `container`, `label`, `button`, `text-input`, `combo-box`, `spin-box`, `double-spin-box`, `slider`, `checkbox`, `menu-bar`, `menu`, and `status-bar`. Class selectors use a dot followed by a class name, such as `.primary`. The form applies matching classes in the order attached to the widget. Resolution order is palette/default, widget type, ordered classes, then an individual widget override.

Supported declarations are:

| Declaration | Effect |
| --- | --- |
| `color` | Foreground text color |
| `background-color` | Widget background color |
| `border-color` | Border color |
| `border-width` | Border width from 0 through 128 pixels |
| `border-radius` | Corner rounding from 0 through 128 pixels |
| `padding` | Uniform frame padding from 0 through 128 pixels |
| `--selected` | Persistent selected/checked color |

Colors use `#RRGGBB`. Measurements may be unitless or end in `px`. Negative, non-finite, and values above 128 are rejected. Unsupported declarations and selectors, malformed blocks, and invalid values return line-numbered diagnostics.

## C++ API

```cpp
const auto parsed = ui::parseThemeCss(cssText);
if (!parsed.ok()) {
    for (const auto& diagnostic : parsed.diagnostics)
        std::cerr << diagnostic.line << ": " << diagnostic.message << '\n';
}
const auto& light = parsed.variants.at("light");
const std::string savedCss = ui::serializeThemeCss(parsed.variants);
```

The parser always provides the built-in `light` and `dark` variants as a starting point. The serializer writes their palette roles, supported type overrides, and class rules in the same subset. The preview accepts `--theme <file>` and `--variant light|dark`; without `--variant`, it uses the preview's selected light/dark mode.
