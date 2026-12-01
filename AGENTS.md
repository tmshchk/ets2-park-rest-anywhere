# Documentation and releases

- All mods and plugins are free and must remain free. Patreon is exclusively voluntary financial support for the author. Do not promise paywalled features, exclusive content or subscriber benefits.
- Keep the Patreon badge near the title in README.md, README.en.md and README.ru.md. Use a flat Shields.io badge with text "Patreon — Support My Work", Patreon logo and color #FF424D, linking to https://www.patreon.com/cw/ingword.
- Preserve the complete /cw/ Patreon URL in documentation and .github/FUNDING.yml. Keep other funding options if any are added later.
- Releases are currently published manually; there is no release-generation workflow. Use RELEASE-NOTES.md as the starting point for the release description.
- Append the following support footer exactly once to every future release description. If notes are rewritten or generated automatically, retain this footer at the end. Do not duplicate an existing support block.

```markdown
## ☕ Support My Work

All my plugins are free and always will be. If you'd like to support future updates and new projects, you can buy me a coffee on Patreon.

[Support me on Patreon](https://www.patreon.com/cw/ingword)

No paywalls. Just coffee, code, and trucks. 🚛
```

- Support-only documentation updates must not change plugin functionality, version, license or existing release assets, or create a new release.

- Keep the main README bilingual with English and Russian in-page anchors, concise usage/settings instructions, and localized images under docs/images. README.en.md and README.ru.md link to the corresponding main-page sections.
- The distributed INI uses 16 hours driving and 8 hours rest. Preserve existing user settings when updating an installed plugin.
