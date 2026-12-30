#### Old Setting Defaults

Earlier 2.4.x releases used the new default of these settings in services even
with an older [[setting,dovecot_config_version]], although `doveconf -h` mostly
showed the old one. 2.4.6 uses the old default. Values set in the configuration
are unaffected, so to keep a new default that you have been running with, set it
there. The exception is `mailbox_directory_name_legacy` in the `doveadm`
commands below. For [[setting,passdb_default_password_scheme]], see the list
below first.

| Setting | Old Default | New Default | Old Default Used When `dovecot_config_version` Is Older Than |
| ------- | ----------- | ----------- | ------------------------------------------------------------ |
| [[setting,imap_compress_on_proxy]] | `no` | `yes` | `2.4.5` |
| [[setting,lazy_expunge_only_last_instance]] | `no` | `yes` | `2.4.3` |
| [[setting,lmtp_user_concurrency_limit]] | `unlimited` | `10` | `2.4.1` |
| [[setting,mailbox_directory_name_legacy]] | `yes` | `no` | `2.4.2` |
| [[setting,passdb_default_password_scheme]] (e.g. in passdb sql; not in passwd-file, passwd, ldap or static) | `PLAIN` | `CRYPT` | `2.4.3` |
| [[setting,sieve_max_cpu_time]] | `0` (unlimited) | `30s` | `2.4.5` |

With a `dovecot_config_version` older than `2.4.2`, Dovecot can now warn that
`mailbox_directory_name_legacy=yes` is deprecated, even when it isn't in your
configuration. The warning appears at startup, and on stderr of commands that
read the configuration file themselves, e.g. `dovecot-lda`, whose output some
MTAs report. No warning doesn't mean there is nothing to do: check the
[[setting,mailbox_directory_name_legacy]] item in the list below.

::: danger
Before upgrading, check your scripts for [[doveadm,import]], [[doveadm,sync]]
and [[doveadm,backup]] commands that give a local sdbox or mdbox location its
own [[setting,mail_index_path]], [[setting,mail_index_private_path]],
[[setting,mail_control_path]] or [[setting,mail_cache_path]] with `-p`.

2.4.6 uses your configuration's `mailbox_directory_name_legacy` for that
location, also when it is only the old default. `-o` and userdb fields don't
count. Unless the command had `-p mailbox_directory_name_legacy`, 2.4.2 .. 2.4.5
used `no` there, and 2.4.0 and 2.4.1 used `yes`.

If a location's layout differs from your configuration, add
`-p mailbox_directory_name_legacy=` to match the location: `no` if its files are
in e.g. `<index path>/mailboxes/Foo/dbox-Mails/`, `yes` if in
`<index path>/mailboxes/Foo/`. Use the same value for new locations in the same
set of backups. A new location that this configuration will use as the mail
location needs no `-p`.

If your configuration sets it inside a `namespace` block, `sync` and `backup`
already used that value in 2.4.x, and a plain `-p` doesn't override it. Use
`-p namespace/<name>/mailbox_directory_name_legacy=` instead. `import` ignores
the value in the `namespace` block and uses only the global one, so it may need
a plain `-p mailbox_directory_name_legacy=`.

If `-p mail_index_path` is read with the wrong layout, mdbox looks empty:
[[doveadm,backup,-R]] deletes the user's mails to match it, `backup` without
`-R` copies all mails there again in the other layout, and `import` and `sync`
find no mails. With sdbox the mails are found, but their flags are lost.
:::

Check these before upgrading:

* [[setting,mailbox_directory_name_legacy]]: set it to `no` if all of these
  apply:
  * your [[setting,mailbox_directory_name]] is non-empty (the default with
    sdbox and mdbox),
  * you have a separate [[setting,mail_index_path]],
    [[setting,mail_index_private_path]], [[setting,mail_control_path]] or
    [[setting,mail_cache_path]],
  * you have run 2.4.2 .. 2.4.5 with a `dovecot_config_version` older than
    `2.4.2`, and
  * the setting isn't in your configuration.

  Those releases kept these files in e.g.
  `<index path>/mailboxes/Foo/dbox-Mails/`, and 2.4.6 would look in
  `<index path>/mailboxes/Foo/` again: flags are lost, and mdbox folders can
  look empty. With `no`, this happens instead to folders that those releases
  never opened, whose index is only in the old path.

  Upgrading directly from 2.4.0 or 2.4.1 needs nothing while
  `dovecot_config_version` stays older than `2.4.2`. Before raising it, set the
  setting to `yes` if the first two conditions apply and it isn't in your
  configuration.

  About the warning: if no mail location, including namespace and
  userdb-provided ones, meets both of the first two conditions (e.g. only
  Maildir), the setting has no effect on them, so set it to `no` after checking
  your scripts as described above. If some location meets both and you weren't
  told to set `no` above, see
  [[link,dbox_migrating_away_from_mailbox_directory_name_legacy,how to migrate away from it]].
* [[setting,passdb_default_password_scheme]]: if e.g. passdb sql returns crypt
  hashes without a `{SCHEME}` prefix, those logins would fail. Set
  `passdb_default_password_scheme = CRYPT` inside that passdb block, not
  globally: that also changes passwd-file, where plaintext passwords without a
  prefix then fail.
* [[setting,sieve_max_cpu_time]]: Sieve scripts run at delivery lose the 30s CPU
  time limit that 2.4.5 applied, while scripts run by IMAP keep it. To keep it
  at delivery too, set `sieve_max_cpu_time = 30s`.
