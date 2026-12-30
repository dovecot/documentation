---
layout: doc
title: Overview
order: 101
dovecotlinks:
  authentication_proxies: proxy passdb
  auth_forward_fields:
    hash: forwarding-fields
    text: forwarding fields
---

# Dovecot Proxying

Dovecot supports proxying IMAP, POP3, [[link,submission]], [[link,lmtp]],
[[link,managesieve]] and doveadm connections to other hosts.

The proxying can be done for all users, or only for some specific users. There
are two ways to do the authentication on the remote server:

<!-- @include: include/proxy-auth-methods.inc -->

## Configuration

Proxying is enabled by the `proxy` or `proxy_maybe` extra field.
Additionally, `host` is also a required field. See below for details on
them and other optional extra fields.

In backends, set [[setting,login_trusted_networks]] to point to the proxies'
IP addresses. This way you'll get the clients' actual IP addresses logged
instead of the proxy's.

The destination servers don't need to be running Dovecot, but you should make
sure that the Dovecot proxy doesn't advertise more capabilities than the
destination server can handle. For IMAP you can do this by changing
[[setting,imap_capability]]. For POP3 you'll have to modify Dovecot's sources
for now (`src/pop3/capability.h`).

Dovecot IMAP proxy also automatically sends updated untagged CAPABILITY reply
if it detects that the remote server has different capabilities than what it
already advertised to the client, but some clients simply ignore the
updated CAPABILITY reply.

## Fields

### `proxy`

Enables the proxying.

Either this or `proxy_maybe` is required to enable proxying.

### `proxy_maybe`

Enables optional proxying.

Either this or `proxy` is required to enable proxying.

`proxy_maybe` can be used to implement "automatic proxying" to implement
a mixed mode of running proxies and backends in the same servers. If the
proxy destination matches the current connection, the user gets logged in
normally instead of being proxied. If the same happens with `proxy`, the
login fails with `Proxying loops` error.

[[setting,auth_proxy_self]] can be used to specify extra IPs that are also
considered to be the proxy's own IPs.

### `host=<s>`

The destination server's IP address.

This field is required.

### `source_ip=<s>`

The source IP address to use for outgoing connections.

### `port=<s>`

The destination server's port. The default is `143` with IMAP and `110`
with POP3.

### `protocol=<s>`

The protocol to use for the connection to the destination server. This
field is currently only relevant for LMTP: it can be used to select
either `lmtp` or `smtp`.

### `destuser=s`

Tell client to use a different username when logging in.

### `proxy_mech=<s>`

Tell client to use this SASL authentication mechanism when logging in.
See [[setting,client_auth_mechanism]] for supported mechanisms.

### `proxy_timeout=<time_msecs>`

Abort connection after this much time has passed.

This overrides the default [[setting,login_proxy_timeout]].

This setting applies only to proxying via login processes, not to lmtp or
doveadm processes.

### `proxy_no_multiplex`

[[added,proxy_no_multiplex_added]]

IMAP only: Do not enable multiplexing for the backend connection.

By default the proxy requests a multiplexed connection from the backend by
sending `x-multiplex` in the pre-login `ID` command. The multiplexed stream
adds a side channel that the backend uses to hand off work to the proxy.
Currently this is used only for handling the IMAP `COMPRESS` extension in
the proxy, see [[setting,imap_compress_on_proxy]].

::: warning
This field should normally not be set: the multiplexed connection is the
intended default between a Dovecot proxy and a backend.
:::

When the field is set, the proxy-backend connection is a plain stream and
the side channel functionality is disabled:

* [[setting,imap_compress_on_proxy]] has no effect for the connection. The
  `COMPRESS` extension keeps working, but compression is handled by the
  backend imap process instead of the proxy, increasing CPU usage on the
  backends.

This is a passdb extra field [[link,passdb_extra_fields]] only; there is no
equivalent global setting. To disable multiplexing for all connections,
return the field unconditionally from the proxy's passdb, e.g.:

```
passdb static {
  fields {
    proxy = yes
    host = 10.0.0.1
    proxy_no_multiplex = yes
    nopassword = yes
  }
}
```

### `proxy_nopipelining`

Don't pipeline IMAP commands. This is a workaround for broken IMAP servers
that hang otherwise.

### `proxy_not_trusted`

IMAP/POP3 proxying never sends the `ID/XCLIENT` command to remote. This can be
used when proxying to remote servers that shouldn't see the clients' original
IP addresses or other information.

### `proxy_haproxy`

[[added,proxy_haproxy_added]]

Send a PROXY protocol v2 header to the destination server when connecting.
The destination server then sees the client's original IP address and port,
and the TLS details of the client connection, instead of the proxy's.

The header is sent first on the connection, before any TLS handshake with the
destination server.

The destination server's [[setting,inet_listener]] must have
[[setting,inet_listener_haproxy,yes]] set, and its
[[setting,haproxy_trusted_networks]] must include the proxy's IP address.
See [[link,haproxy]].

::: warning
The header is sent even if the destination listener is not flagged `haproxy`.
The destination then reads it as the start of the protocol and the login
fails. An IMAP destination, for example, replies with
`* BAD Error in IMAP command received by server.` lines followed by
`* BYE Too many invalid IMAP commands.` and logs
`Login aborted: Too many invalid commands`. The proxy logs
`Disconnected by server: Connection closed`, retries as described below and
then fails the login.
:::

This applies to proxying via login processes and doveadm, not to lmtp. For
doveadm the header carries only the addresses and ports, not the details below.

This field and `proxy_not_trusted` are independent. `proxy_haproxy` does not
stop the proxy from sending `ID/XCLIENT`, and `proxy_not_trusted` does not stop
the header. The destination server trusts the header through
[[setting,haproxy_trusted_networks]], and `ID/XCLIENT` through
[[setting,login_trusted_networks]].

The header carries the following about the client's connection to the proxy.
It does not describe the proxy's connection to the destination server, which
has its own TLS settings (see [SSL](#ssl)).

* Source and destination IP addresses and ports of the client's connection.
* TLS details, only if the client connected with TLS (including STARTTLS):
  * That TLS is in use, whether the client presented a valid certificate and
    the verification result.
  * The client certificate's username, taken from the field set by
    [[setting,ssl_server_cert_username_field]]. It is sent only for a valid
    certificate.
  * The TLS protocol version and cipher. These are not sent if TLS was
    terminated by an upstream [[link,haproxy]]; the certificate details
    that HAProxy forwarded are passed on instead.
* The TLS server name (SNI) that the client requested, or the one forwarded
  by HAProxy, if there is one. It is left out when there is none.

If the header cannot be built or written, the proxy logs
`haproxy header build failed` or `write(haproxy header) failed` and treats it
as a failed connection to the destination server. It retries like it does for
any other connection failure, see [[setting,login_proxy_max_reconnects]] and
[[setting,login_proxy_timeout]]. When the retries run out, the login fails with
a temporary error; IMAP clients get
`NO [UNAVAILABLE] Account is temporarily unavailable.` For doveadm the error
is logged as `haproxy emit failed` and the connection is dropped.

## SSL

You can use SSL/TLS connection to destination server by returning:

* `ssl=yes`: Use SSL and require a valid verified remote certificate.

* `ssl=any-cert`: Use SSL, but don't require a valid remote certificate.

* `starttls=yes`: Use STARTTLS command instead of doing SSL handshake
  immediately after connected.

* `starttls=any-cert`: Combine `starttls` and `ssl=any-cert`.

::: info
Login processes are chrooted, so [[setting,ssl_client_ca_dir]] setting
doesn't work. You can instead use [[setting,ssl_client_ca_file]].
:::

Additionally you can also tell Dovecot to send SSL client certificate to the
remote server using [[setting,ssl_client_cert_file]] and
[[setting,ssl_client_key_file]] settings.

## Source IPs

If your proxy handles a lot of connections `(~64k)` to the same destination
IP, you may run out of TCP ports. The only way to work around this is to use
either multiple destination IPs or ports, or multiple source IPs.

Multiple source IPs can be easily used by adding them to
[[setting,login_source_ips]]. You can also use hostnames which expand to
multiple IPs.

It's probably better not to include the server's default outgoing IP
address in the setting, as explained here:
https://idea.popcount.org/2014-04-03-bind-before-connect/.

## Disconnection Delay

To avoid reconnection load spikes when a backend server dies, you can tell
proxy to spread the client disconnections over a longer time period (after the
server side of the connection is already disconnected).

[[setting,login_proxy_max_disconnect_delay]] controls this.

## Forwarding Fields

You can forward arbitrary variables by returning them prefixed with
`forward_`.

Dovecot will use a protocol-dependent extension to forward these
variables to the next hop. The next hop imports these to the auth request as
passdb extra fields, so they are visible in, e.g.,
`%{passdb:forward_variable}`.

If the proxying continues, all these fields are further forwarded to the next
hop again.

This feature requires that the sending host is in the destination's
[[setting,login_trusted_networks]].

See [[link,forwarding_parameters]] for more details on how this is implemented
for different protocols, which includes limits to the key and value lengths
and counts.

::: info
Most importantly the IMAP ID command restricts the forward key length
to just 20 bytes (excluding `forward_` prefix). Larger keys are silently
dropped.
:::

## Moving Users Between Backends/Clusters

A safe way to move users from one cluster to another is to do it like:

* Set `delay_until=<timestamp>` [[link,passdb_extra_fields]] where
  `<timestamp>` is the current timestamp plus some seconds into future (e.g.
  31s). You may also want to append, e.g., +5 for some load balancing if a
  lot of users are moved at once.
* Set `host=<new host>` [[link,passdb_extra_fields]]. This update
  should be atomic together with the `delay_until` field.
* Use [[doveadm,kick]] to kick the user's
  existing connections.

  * The processes may still continue running in the backend for a longer time.
    If you want to be absolutely sure, you could also run a script to `kill
    -9` all processes for the user in the backend. This of course has its own
    problems.

The idea here is that while the user's connections are being kicked and the
backend processes are finishing up and shutting down, new connections are being
delayed in the proxy. This delay should be long enough that the user's existing
processes are expected to die, but not so large that clients get connection
timeouts. A bit over 30 seconds is likely a good value. Once the
`delay_until` timestamp is reached, the connections continue to the new host.

If you have a lot of users, it helps to group some of them together and do the
`host/delay_until` updates on a per-group basis rather than per-user basis.

## ID Command Forwarding

If you want to forward, for some reason, the IMAP ID command provided by the
client, set [[setting,imap_id_retain,yes]].

This will also enable `client_id` variable in variable expansions for auth
requests, which will contain the ID command as IMAP arglist.

## Password Forwarding

If you don't want proxy itself to do authentication, you can configure it to
succeed with any given password. You can do this by returning an empty
password and `nopassword` field.

## Master Users

Note that this is different from master passwords.

This way of forwarding requires the destination server to support master user
feature. The users will be normally authenticated in the proxy and the common
proxy fields are returned, but you'll need to return two fields specially:

* `master=<s>`: This contains the master username (e.g. `proxy`). It's used as
  SASL authentication ID.

  * Alternatively you could return `destuser=user*master` and set
    [[setting,auth_master_user_separator,*]].

* `pass=<s>`: This field contains the master user's password.

See [[link,auth_master_users]] for more information how to configure this.

## Examples

### Password Forwarding with Static DB

See [[link,auth_staticdb]].

### Password Forwarding with SQL

Create the SQL table:

```sql
CREATE TABLE proxy (
    user varchar(255) NOT NULL,
    host varchar(16) default NULL,
    destuser varchar(255) NOT NULL default '',
    PRIMARY KEY  (user)
);
```

Insert data to SQL corresponding your users.

Working data could look like this:

| user | host | destuser |
| ---- | ---- | -------- |
| john | 192.168.0.1 | |
| joe | 192.168.0.2 | joe@example.com |

::: code-group
```doveconf[dovecot.conf]
# If you want to trade a bit of security for higher performance, change
# these settings:
service imap-login {
  restart_request_count = unlimited
}
service pop3-login {
  restart_request_count = unlimited
}

# If you are not moving mailboxes between hosts on a daily basis you can
# use authentication cache pretty safely.
auth_cache_size = 4096

auth_mechanisms = plain
sql_driver = mysql
mysql sqlhost1 {
}
mysql sqlhost2 {
}
mysql_dbname = mail
mysql_user = dovecot
mysql_password = secret

passdb sql {
  query = SELECT NULL AS password, 'Y' as nopassword, host, destuser, 'Y' AS proxy \
    FROM proxy \
    WHERE user = '%{user}'
}
```

### `proxy_maybe` with SQL

::: code-group
```sql[SQL Table]
CREATE TABLE users (
    user varchar(255) NOT NULL,
    domain varchar(255) NOT NULL,
    password varchar(100) NOT NULL,
    host varchar(16) NOT NULL,
    home varchar(100) NOT NULL,
    PRIMARY KEY (user)
);
```

```doveconf[dovecot.conf]
# user/group who owns the message files:
mail_uid = vmail
mail_gid = vmail

auth_mechanisms = plain

sql_driver = mysql
mysql localhost {
}

passdb sql {
  query = SELECT concat(user, '@', domain) AS user, password, host, 'Y' AS proxy_maybe \
    FROM users \
    WHERE user = '%{user | username}' AND domain = '%{user | domain}'
}
userdb sql {
  query = SELECT user AS username, domain, home \
    FROM users \
    WHERE user = '%{user | username}' AND domain = '%{user | domain}'
}
```
:::
