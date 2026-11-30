---
layout: doc
title: All Settings
dovecotlinks:
  summary_settings:
    hash: all-dovecot-settings
    text: All Dovecot Settings
---

<script setup>
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# All Dovecot Settings

## Settings

<SettingsComponent filter="no_advanced" :show_plugin="true" />

## Advanced Settings

::: danger
These settings should not normally be changed.
:::

<SettingsComponent filter="advanced" :show_plugin="true" />
