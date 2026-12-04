---
layout: doc
title: charset-alias
---

<script setup>
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# Charset Alias Plugin (`charset-alias`)

This plugin allows treating the specified source charset as a different
charset when decoding to UTF-8.

Example: when decoding from shift_jis to UTF-8, using cp932 (or sjis-win)
instead of shift_jis may be preferable to handle Microsoft extended chars
properly.

## Settings

<SettingsComponent plugin="charset-alias" />

## Sample Configuration

```doveconf[dovecot.conf]
mail_plugins {
  charset_alias = yes
}

charset_aliases {
  shift_jis = sjis-win
  euc-jp = eucjp-win
  iso-2022-jp = iso-2022-jp-3
}
```
