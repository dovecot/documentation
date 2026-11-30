---
layout: doc
title: imapc
dovecotlinks:
  imapc: imapc
  imapc_quota:
    hash: quota
    text: "Imapc: Quota"
---

<script setup>
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# Imapc Mailbox Format

The imapc storage accesses a remote IMAP server as if it were a regular
(local) Dovecot mailbox format. Dovecot can treat it as a dummy storage or
optionally a more capable storage.

## Settings

<SettingsComponent tag="imapc" />

The login to the remote server is configured with the [[link,client_auth]]
settings inside the [[setting,imapc]] filter.

## Configuration Example

Do a regular IMAP LOGIN, using STARTTLS, to imap.example.com:

```doveconf[dovecot.conf]
# In-memory index files:
mail_driver = imapc
mail_path =

# OR, Store index files locally:
#mail_path = ~/imapc

imapc {
  host = imap.example.com
  port = 143
  ssl = starttls
  client_auth_authzid = user@example.com
  client_auth_password = secret
}
```

## Quota

Using the `imapc` quota driver allows asking for the quota from remote
IMAP server. By default it uses `GETQUOTAROOT INBOX` to retrieve the quota.

There are two parameters that can be used to control how the quota is looked
up:

<SettingsComponent tag="quota-imapc" />

### Example

```doveconf[dovecot.conf]
quota "User Quota" {
  driver = imapc
  imapc_root_name = Remote Quota
}
```
