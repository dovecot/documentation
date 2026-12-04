---
layout: doc
title: last-login
dovecotlinks:
  last_login: Last Login
---

<script setup>
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# Last Login Plugin (`last-login`)

This plugin can be used to update user's last-login timestamp in a configured
dictionary.

Last login information is useful for troubleshooting scenarios, which usually
starts with end user contacting customer care agent that the mailbox is
unreachable or empty. Amongst the first things is to check when the customer
last successfully did login to the mailbox and using which protocol, as this
might indicate that there might be some device with POP3 configured thus
emptying the mailbox. Last login feature is designed for this use case, to
allow easy way to search per any account the timestamp of last login or last
mail delivery to the mailbox.

Last login information is also useful in determining system usage statistics.

## Settings

<SettingsComponent plugin="last-login" />

## Example Configuration

```doveconf[dovecot.conf]
protocol imap {
  mail_plugins {
    last_login = yes
  }
}
protocol pop3 {
  mail_plugins {
    last_login = yes
  }
}

redis_host = 127.0.0.1
redis_port = 6379
last_login {
  dict redis {
  }
  #key = last-login/%{user} # default
}
```

In this example, last_login plugin is explicitly enabled only for imap & pop3
protocols.

If enabled globally, it'll also update the timestamp whenever new mails are
delivered via lda/lmtp or when doveadm is run for the user. This can also be
thought of as a feature, so if you want to update a different timestamp for
user when new mails are delivered, you can do that by enabling the last_login
plugin also for lda/lmtp and changing the [[setting,last_login_key]] setting
to include `%{service}`.

### MySQL Example

This includes the service and remote IP address as well. Using
[[setting,last_login_dict_fields]] ensures that both the timestamp and the IP
address are updated if a login record for that user/service already exists.

::: code-group

```doveconf[dovecot.conf]
last_login {
  dict proxy {
    name = sql
  }
  key = last-login/%{service}/%{user}/access
  last_login_dict_fields {
    ip = %{remote_ip}
  }
  precision = ms
}

dict_server {
  dict sql {
    sql_driver = mysql
    mysql sql.example.com {
      dbname = mails
      user = dovecot
      password = pass
    }

    dict_map shared/last-login/$service/$user/access {
      sql_table = last_login
      value_field last_access {
        type = uint
      }

      key_field userid {
        value = $user
      }
      key_field service {
        value = $service
      }
    }

    dict_map shared/last-login/$service/$user/ip {
      sql_table = last_login
      value_field last_ip {
      }

      key_field userid {
        value = $user
      }
      key_field service {
        value = $service
      }
    }
  }
}
```

```sql[SQL Schema]
CREATE TABLE last_login (
  userid VARCHAR(255) NOT NULL,
  service VARCHAR(10) NOT NULL,
  last_access BIGINT NOT NULL,
  last_ip VARCHAR(40) NOT NULL,
  PRIMARY KEY (userid, service)
);
```
:::

### Cassandra Example

This includes the service and remote IP address as well.

::: code-group

```doveconf[dovecot.conf]
last_login {
  dict proxy {
    name = cassandra
    socket_path = dict-async
  }
  key = last-login/%{service}/%{user}/access
  last_login_dict_fields {
    ip = %{remote_ip}
  }
  precision = ms
}

dict_server {
  dict cassandra {
    driver = sql
    sql_driver = cassandra
    cassandra {
      hosts = cassandra.example.com
      keyspace = mails
      user = dovecot
      password = pass
    }

    dict_map shared/last-login/$service/$user/access {
      sql_table = last_login
      value_field last_access {
        type = uint
      }

      key_field userid {
        value = $user
      }
      key_field service {
        value = $service
      }
    }

    dict_map shared/last-login/$service/$user/ip {
      sql_table = last_login
      value_field last_ip {
      }

      key_field userid {
        value = $user
      }
      key_field service {
        value = $service
      }
    }
  }
}
```

```cql[Cassandra Schema]
CREATE TABLE last_login (
  userid TEXT,
  service TEXT,
  last_access TIMESTAMP,
  last_ip TEXT,
  PRIMARY KEY ((userid), service)
);
```
:::

### Alternative Schema Cassandra Example

Instead of using a separate last_login table, add different services as
separate fields to the main users table.

::: code-group

```doveconf[dovecot.conf]
last_login {
  dict proxy {
    name = cassandra
    socket_path = dict-async
  }
  key = last-login/%{service}/%{user}/%{remote_ip}
  precision = ms
}

dict_server {
  dict cassandra {
    driver = sql
    sql_driver = cassandra
    cassandra {
      hosts = cassandra.example.com
      keyspace = mails
      user = dovecot
      password = pass
    }

    dict_map shared/last-login/imap/$user/$remote_ip {
      sql_table = users
      value_field last_imap_access {
        type = uint
      }

      key_field userid {
        value = $user
      }
      key_field last_imap_ip {
        value = $remote_ip
      }
    }

    dict_map shared/last-login/pop3/$user/$remote_ip {
      sql_table = users
      value_field last_pop3_access {
        type = uint
      }

      key_field userid {
        value = $user
      }
      key_field last_pop3_ip {
        value = $remote_ip
      }
    }

    dict_map shared/last-login/lmtp/$user/$remote_ip {
      sql_table = users
      value_field last_lmtp_access {
        type = uint
      }

      key_field userid {
        value = $user
      }
      key_field last_lmtp_ip {
        value = $remote_ip
      }
    }
  }
}
```

```cql[Cassandra Schema]
CREATE TABLE users (
  userid TEXT,
  last_imap_access TIMESTAMP,
  last_pop3_access TIMESTAMP,
  last_lmtp_access TIMESTAMP,
  last_imap_ip TEXT,
  last_pop3_ip TEXT,
  last_lmtp_ip TEXT,
  PRIMARY KEY ((userid))
);
```
:::
