---
layout: doc
title: fts-flatcurve
---

<script setup>
import EventsComponent from '@components/EventsComponent.vue'
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# Dovecot Flatcurve FTS Plugin (`fts-flatcurve`)

[[added,fts_flatcurve]]

This is a Dovecot FTS plugin to enable message indexing using the
[Xapian](https://xapian.org/) Open Source Search Engine Library.

::: warning
Requires Xapian 1.4+.
:::

The plugin relies on Dovecot to do the necessary stemming. It is intended
to act as a simple interface to the Xapian storage/search query
functionality.

This driver supports match scoring and substring matches (on by default),
which means it is [[rfc,3501]] (IMAP4rev1) compliant. This driver does not
support fuzzy searches.

The driver passes all of the
[ImapTest search tests](https://github.com/dovecot/imaptest/).

::: tip
This plugin requires the [[plugin,fts]] to be activated and configured
:::

Enabling flatcurve is designed to be as easy as adding this to configuration:

```doveconf[dovecot.conf]
mail_plugins {
  fts = yes
  fts_flatcurve = yes
}

fts flatcurve {
}
```

## Settings

::: tip
The default settings should be fine in most scenarios.
:::

<SettingsComponent plugin="fts-flatcurve" />

## Configuration Example

```doveconf[dovecot.conf]
mail_plugins {
  fts = yes
  fts_flatcurve = yes
}

fts flatcurve {
  # All of these are optional, and indicate the default values.
  # They are listed here for documentation purposes; most people should not
  # need to define/override in their config.
  commit_limit = 500
  min_term_size = 2
  optimize_limit = 10
  rotate_count = 5000
  rotate_time = 5000
  substring_search = no
}
```

## Data Storage

Xapian search data is stored separately for each mailbox under an
`fts-flatcurve` directory in the mailbox's index directory (configured via
[[setting,mail_index_path]]). The Xapian library manages all index data files
in that directory; Dovecot only creates a transient `flatcurve-lock` file
there (or under [[setting,mail_volatile_path]], if configured).

### Locking

Both Xapian (via its per-shard `flintlock` files) and `fts-flatcurve` (via
`flatcurve-lock`) always use POSIX `fcntl` locking. The Dovecot
[[setting,lock_method]] setting is ignored by `fts-flatcurve`.

### Using with NFS

`fts-flatcurve` works on [[link,nfs]] when the index mount satisfies the
following requirements:

* Follow Dovecot's [[link,nfs]] requirements, especially ensuring each user is
  accessed by only one server at a time. Users can move between backends
  without re-indexing, but concurrent writes from multiple hosts to the same
  mailbox's Xapian shards are not supported and can corrupt the index.
* The NFS mount storing the index directory (`[[setting,mail_index_path]]`)
  must support `fcntl` locking:
  * **NFSv4** (built-in locking) or **NFSv3 with `lockd`/`statd`** enabled on
    both client and server.
  * **NFSv3 mounted with `nolock` / `local_lock=all`** works when users are
    strictly pinned to a single backend at a time. Because locks are enforced
    locally only, accidental simultaneous access from multiple hosts carries
    the same corruption risk noted in [[link,nfs]].
  * **NFSv3 without `lockd` (and without `nolock`)** is not supported:
    `fcntl()` fails with `ENOLCK` and Xapian write operations will fail.
* Setting [[setting,mail_volatile_path]] moves `flatcurve-lock` off NFS to
  local storage (such as tmpfs), but Xapian's per-shard `flintlock` files
  remain inside the `fts-flatcurve` directory on NFS and still require working
  `fcntl` locking on that mount.

## Logging/Events

::: info
This plugin emits with category `fts-flatcurve`, a child of the category `fts`
(see [[link,event_design]]).
:::

<EventsComponent root="fts-flatcurve" />
