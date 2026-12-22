 * [[link,settings_variables]] such as `%{user}` are now normalized to Unicode
   NFC, and most text filters work on characters instead of bytes. Provider
   values, passwords and home directories are not changed. This affects only
   names with non-ASCII characters. [[setting,auth_username_chars]] does not
   allow them in logins by default, but a passdb or userdb can still return
   such a `user`. If you have such names, check these before upgrading:
    * Usernames that are not in NFC in the database, in directory names or in
      hashed paths must be renamed to NFC. Login fails or the mails are not
      found otherwise.
    * `lower` now maps also non-ASCII letters, so the default
      [[setting,auth_username_format]] changes `É` to `é`. The names in the
      database and directories must match that.
    * Usernames that differ only in their Unicode form, or in the case of
      non-ASCII letters, become the same user.
    * Usernames in ACLs must match the changed names. A negative ACL entry with
      the old form of a name no longer denies access.
    * If OAuth2 tokens have usernames that are not in NFC, set
      `oauth2_username_validation_format = %{user | text}`. Do this only if
      the identity provider does not allow separate users whose names differ
      only in their Unicode form.
    * Normalization is done after the [[setting,auth_username_chars]] check. If
      non-ASCII characters are allowed but `;` is not, a username can still end
      up with a `;`, because the Greek question mark (U+037E) is normalized to
      it.
