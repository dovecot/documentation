---
layout: doc
title: pop3c
dovecotlinks:
  pop3c: pop3c
---

<script setup>
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# Pop3c Mailbox Format

The pop3c storage accesses a remote POP3 server as if it were a regular
(local) Dovecot mailbox format.

The remote POP3 mailbox is visible as the INBOX folder on the Dovecot side.

## Settings

<SettingsComponent tag="pop3c" />

## Configuration Example

Connect using STARTTLS to pop3.example.com:
```doveconf[dovecot.conf]
# In-memory index files:
mail_driver = pop3c
mail_path =

# OR, Store index files locally:
#mail_path = ~/pop3c

pop3c_host = pop3.example.com
pop3c_password = secret
pop3c_port = 110
pop3c_ssl = starttls
pop3c_user = user@example.com
```
