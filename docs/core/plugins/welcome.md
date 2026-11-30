---
layout: doc
title: welcome
dovecotlinks:
  welcome: welcome
---

<script setup>
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# Welcome Plugin (`welcome`)

Call a script when the user logs in for the first time. This is specifically
done when the INBOX is (auto)created. The scripts are called similarly to
[[link,quota_warning_scripts]].

## Settings

<SettingsComponent plugin="welcome" />

## Example Configuration

<!-- @include: @docs/core/plugins/include/welcome.inc -->
