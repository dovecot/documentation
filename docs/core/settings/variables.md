---
layout: doc
title: Settings Variables
dovecotlinks:
  settings_variables: Settings Variables
  settings_variables_filters:
    hash: list-of-filters
    text: Variable Filters
  settings_variables_distribution_variables:
    hash: distribution-variables
    text: Distribution Variables
  settings_variables_mail_user_variables:
    hash: mail-user-variables
    text: Mail User Variables
  login_variables:
    hash: login-variables
    text: Login Variables
  settings_variables_modifiers:
    hash: modifiers
    text: Variable Modifiers
  conditionals:
    hash: conditionals
    text: Conditionals
  cryptography_support:
    hash: cryptography-support
    text: Cryptography support
---

# Settings Variables

You can use special variables in several places:

* All settings, except of type [[link,settings_types_string_novar]]. Most
  commonly used by [[link,mail_location]].
* Static [[link,userdb]] and [[link,auth_passwd_file]] template strings
* [[link,auth_ldap]], [[link,auth_sql]], and [[link,userdb]] query strings
* Log prefix for imap/pop3 process

## Variable expansion syntax

[[changed,var_expand]]

We have introduced an entirely new variable expansion syntax.

The basic syntax is `%{variable (| filter | filter ...)}`, which means that most existing
variables work, but there are some changes, so check variable usage carefully when converting old syntax.

The simple case of just getting a value of variable is `%{variable}`.
These can be in middle of strings.

Another syntax is `%{provider:variable}`, where the value is provided by
a provider. There are global providers, and context-specific providers.

A variable can be then filtered with various filters, such as `%{variable | upper}` to get
uppercase representation of variable. You can chain as many filters as you need.
If a pipeline contains the `safe` filter, it applies to the whole pipeline output.
The `safe` filter must always be the last filter in the pipeline.

Filters can accept parameters, both positional and named. E.g. `%{literal('\r\n\')}` will expand
to CR LF. `%{user | substr(0, 1)}` will take first character of username. Example of named parameters
would be `%{user | md5(rounds=1000,salt='pepper')}`

For escaping:
 * `%%{text}` emits `%{text}`
 * `%%%{text}` emits `%%{text}`
 * `%{concat('%', variable)}` emits `%<expanded variable>`
 * Otherwise `%` doesn't need any escaping. `%%` emits the same `%%`.

Filters accept strings, numbers and variables as parameters. Parameters can be positional or
named key-value pairs. Key names cannot be variables.
The left side of pipe character (`|`) is provided as input to a filter. Some filters can be used
in place of variables, e.g. lookup, literal and if.

When value is missing or empty, you can use the `default` filter to provide value. Missing variables
will cause errors and must be negated with default. This does not apply to all providers, some
providers return empty when value is missing.

If the last filter would output binary data, the data is encoded with `hexlify` filter by default.
To avoid this, you can use `text` filter, which will sanitize the input and mark it as text.

The new syntax also supports simple maths, you can do one operation. E.g. `%{port + 1000}`.
Addition, substraction, multiplication, division and modulo operations are supported for now.

A special case for modulo operation is that it can be applied to binary input, e.g. `sha1 % 256`.
The input is treated as 64-bit unsigned number and modulo is taken from that.

All strings must be encapsulated with `"` or `'`, and you can escape them using `\\` within string.
Numbers when used as parameters must be provided without quotes.

## Characters and bytes

[[changed,variables_nfc_changed]]

Variable values are either text or bytes:

| Value | Handled as |
| ----- | ---------- |
| Variables without a provider, e.g. `%{user}`, and quoted strings inside `%{}` | Text |
| `%{password}`, OAuth2 tokens, `%{home}` and `%{owner_home}` | Bytes |
| All provider values, e.g. `%{ldap:mail}`, `%{passdb:name}`, `%{userdb:name}` and `%{env:NAME}` | Bytes |
| Output of e.g. `unhexlify` and the hash filters | Bytes |
| Output of the [[plugin,mail-lua]] `lua_call` and `lua_file` filters | Bytes |
| Anything that is not valid UTF-8 | Bytes |

Text is normalized to Unicode NFC, so the same name gives the same result no matter which Unicode
form it was typed in. Bytes are never changed. The parts of a setting that are outside `%{}` are not
changed either.

These filters work on characters when their input is text, and on bytes otherwise: `domain`,
`index`, `ldap_dn`, `lfill`, `reverse`, `rfill`, `substr`, `truncate` and `username`. A character is
what a reader sees as one, for example a letter with all of its accents. `lower` and `upper` map all
Unicode letters in text, but only ASCII letters in bytes.

Use the `text` filter to handle a provider value as text. For example
`%{ldap:cn | text | truncate(1)}` returns the first character, but `%{ldap:cn | truncate(1)}` returns
the first byte.

::: warning
Quoted strings are always normalized, so comparing them to bytes that are not in NFC does not match.
Use the `text` filter for the compared value, e.g. `%{ldap:ou | text | if('eq', 'é', 'yes', 'no')}`.
:::

## List of filters

All parameters are strings unless stated otherwise.
If parameter is `any`, it accepts both numbers and strings.
Boolean type is `0` for false and `1` for true.

Filters that have `any` in input and output mean that they will accept bytes or string, and the result
will be bytes or strings, depending on the input. The types indicated as interpreted types, as everything
is stored as strings internally.

Bytes output type indicates that the output will be tagged as binary output. Subsequent filters can change this.

| Filter | Input | Output | Description |
| ------ | ----- | ------ | ----------- |
| `base64(pad=boolean, url=boolean)` | Bytes | String | Base64 encode given input, defaults to pad and not url scheme. |
| `benumber` | Bytes | Number | Convert big-endian encoded input into a number. |
| `concat(any, any...)` | Bytes | Bytes | Concatenates input with value(s). Numbers are coerced to strings. Input is optional. |
| `date(format, tz=string)` | Number | String | Format a UNIX timestamp using [`strftime(3)`](https://man7.org/linux/man-pages/man3/strftime.3.html) `format`. The input may be a plain seconds value or the `<seconds>.<nanoseconds>` form produced by the [`time:unix`](#time-variables) provider; any fractional part is ignored. `tz` selects the timezone used to break the timestamp into calendar fields: `utc` (alias `gmt`, the default) or `local`. Fails if the timestamp is out of range or the result is too long (tens of kilobytes). [[added,variables_timestamp_added]] |
| `decrypt(key=bytes, iv=bytes, raw=boolean, algorithm=string)` | Any | Any | Decrypts given input, see [cryptography support](#cryptography-support). |
| `decrypt(key=string, salt=string, rounds=number, raw=boolean, hash=string, algorithm=string)` | Any | Any | Decrypts given input, see [cryptography support](#cryptography-support). |
| `default(value)` | String | String | Replace empty or missing input with value. Clears missing variable error. If no value is provided, empty string is used. |
| `dn_attr(name, nth)` | String | String | Returns the value of the nth attribute of type `name` from an [[rfc,4514]] distinguished name. Zero based, default 0, negative values are looked relative to end of list; see [distinguished name attributes](#distinguished-name-attributes). [[added,variables_dn_attr_added]] |
| `domain` | String | String | Provides domain part of user@domain value. |
| `encrypt(key=bytes, iv=bytes, raw=boolean, algorithm=string)` | Any | Any | Encrypts given input, see [cryptography support](#cryptography-support). |
| `encrypt(key=string, salt=string, rounds=number, raw=boolean, hash=string, algorithm=string)` | Any | Any | Encrypts given input, see [cryptography support](#cryptography-support). |
| `epoch(unit=string)` | Number | Number | Convert a UNIX timestamp into an integer in the requested `unit`: `s` (seconds, the default), `ms` (milliseconds), `us` (microseconds) or `ns` (nanoseconds). The input may be a plain seconds value or the `<seconds>.<nanoseconds>` form produced by the [`time:unix`](#time-variables) provider. The output never contains a decimal point. [[added,variables_timestamp_added]] |
| `escape` | String | String | Apply the configured escape function to the input. Returns an error if no escape function is configured. This filter is intended to be used with `safe` filter, when used without, the output is escaped again at output time (double-escaped). [[added,variables_escape_added]] |
| `from_epoch(unit=string)` | Number | Number | Inverse of `epoch`: convert an integer UNIX timestamp expressed in `unit` (`s`, `ms`, `us` or `ns`, default `s`) into the canonical `<seconds>.<nanoseconds>` form produced by the [`time:unix`](#time-variables) provider. Useful for feeding millisecond/nanosecond timestamps from external input into the `date` filter. [[added,variables_timestamp_added]] |
| `hash(method, rounds=number, salt=string)` | Bytes | Bytes | Returns raw hash from input using given hash method. Rounds and salt are optional. `rounds` must be at least 1. |
| `hexlify(width)` | Bytes | String | Convert bytes into hex with optional width, truncates or pads up to width. |
| `hex(width)` | Number | Number | Convert base-10 number to base-16 number. If width is specified the result is truncated or padded with 0 to width. Negative width is applied after number. |
| `if(left, operator, right, true, false)` | String | String | Evaluates given comparison and returns true or false value. See [conditionals](#conditionals). |
| `if(operator, right, true, false)` | String | String | Evaluates given comparison against input value and retuns true or false value. |
| `index(separator, nth)` | String | String | Returns nth element from separator separated string. Zero based. Negative values are looked relative to end of list. If the only parameter is a literal number, it is `nth` and the separator is `,`: `index(1)` is `index(',', 1)`. [[changed,variables_index_position_changed]] |
| `iso8601(tz=string)` | Number | String | Format a UNIX timestamp as an ISO 8601 / RFC 3339 date-time string, e.g. `2025-06-08T10:40:00Z`. The input may be a plain seconds value or the `<seconds>.<nanoseconds>` form from the [`time:unix`](#time-variables) provider; any fractional part is ignored. `tz` is `utc` (alias `gmt`, the default), which uses the `Z` suffix, or `local`, which uses a `+HH:MM`/`-HH:MM` offset. Fails if the timestamp is out of range. [[added,variables_timestamp_added]] |
| `ldap_dn` | String | String | Converts any `.` into `,dc=`. For example `domain.com` converts into `domain,dc=com`. |
| `lenumber` | Bytes | Number | Convert little-endian encoded input into a number. |
| `lfill(width, filler)` | Any | Any | Pads value from left with filler until length is width, in [characters or bytes](#characters-and-bytes). Default filler is `0`. An empty filler is an error. |
| `list(separator)` | String | String | Converts tab-escaped list into separator separated list. There is no escaping if the value already contains the separator. Defaults to `,`. |
| `literal(string)` | None | String | Expands into literally the value. If variable is used, works like lookup. Input is ignored. |
| `lookup(name)` | None | String | Lookup var from table. If var is variable, the name is taken from variable's contents. Input is ignored. |
| `lower` | String | String | Lowercases input. |
| `md5(rounds=number, salt=string)` | Bytes | Bytes | Alias for hash with method md5. |
| `regexp(expression, replacement)` | String | String | Replaces the first match of the pattern in the input, see [[link,settings_regex]]. |
| `reverse` | Any | Any | Reverses the order of the [characters or bytes](#characters-and-bytes). |
| `rfill(width, filler)` | Any | Any | Pads value to right with filler until length is width, in [characters or bytes](#characters-and-bytes). Default filler is `0`. An empty filler is an error. |
| `sha1(rounds=number, salt=string)` | Bytes | Bytes | Alias for hash with method sha1. |
| `sha256(rounds=number, salt=string)` | Bytes | Bytes | Alias for hash with method sha256. |
| `sha384(rounds=number, salt=string)` | Bytes | Bytes | Alias for hash with method sha384. |
| `sha512(rounds=number, salt=string)` | Bytes | Bytes | Alias for hash with method sha512. |
| `substr(offset, length)` | Any | Any | Extracts a substring out of input and returns it, counting [characters or bytes](#characters-and-bytes). First character is at offset zero. If offset is negative, starts that far back from the end of the string. If length is omitted, returns everything through the end of the string. If length is negative, leaves that many characters off the end of the string. |
| `switch(left, operator, condition1, value1, condition2, value2[, ...][, default])` | String | String | Evaluates given comparison with left variable and returns matching condition value or default. See [conditionals](#conditionals). [[added,variables_switch_added]] |
| `switch(operator, right, condition1, value1, condition2, value2[, ...][, default])` | String | String | Evaluates given comparison against pipeline and returns matching condition value or default. See [conditionals](#conditionals). [[added,variables_switch_added]] |
| `text` | Bytes | String | Convert input into [text](#characters-and-bytes) in Unicode NFC and clear binary tag. Invalid UTF-8 and control characters are replaced with U+FFFD. |
| `truncate(len, bits=number)` | Any | Any | Truncate to len [characters or bytes](#characters-and-bytes), or number of bits. The parameters are mutually exclusive. |
| `unbase64(pad=boolean, url=boolean)` | String | Bytes | Base64 decode given input, defaults to not url scheme. The input can be with or without padding, regardless of `pad`. Fails if the input is not valid base64. |
| `unhex` | String | Number | Convert base-16 number to base-10 number. |
| `unhexlify` | String | Bytes | Convert hex encoded input into bytes. |
| `upper` | String | String | Uppercases input. |
| `username` | String | String | Provides user part of user@domain value. |
| `safe` | String | String | Don't escape the output of the whole pipeline. This must always be the last filter in the pipeline. If there is no value, because the variable is missing or an earlier filter failed, that error is returned. This is mainly intended for [[setting,ldap_base]] when the DN comes from a variable. [[added,variables_safe_added]] |

## Global providers

Global providers that work everywhere are:

| Long Name | Description |
| --------- | ----------- |
| `date:<name>`    | [[deprecated,variables_timestamp_added]] Get a local-time date field, available keys are `year`, `month`, `day`. See [replacements](#time-variables). |
| `dovecot:<name>` | Get a distribution variable, see [below](#distribution-variables) for a list of supported names. |
| `env:<name>` | Environment variable \<name\>. Returns empty string if unset. |
| `event:<name>`   | Get an event field. Returns empty string if no such field is found from event. |
| `process:<name>` | Get a process variable, see [below](#process-variables) for list of supported names. |
| `system:<name>` | Get a system variable, see [below](#system-variables) for list of supported names. |
| `time:unix`    | [[added,variables_timestamp_added]] Returns the current time as a `<seconds>.<nanoseconds>` UNIX timestamp. See [below](#time-variables). |
| `time:<name>`    | [[deprecated,variables_timestamp_added]] Get a local-time field, available keys are `hour`, `min`, `minute`, `sec`, `second`, `usec`. See [replacements](#time-variables). |
| `generate:<name>`    | Generate a GUID/UUID. Available keys are `guid`, `guid128`, `uuid`, `uuid:record`, `uuid:compact` and `uuid:microsoft`. |

## System Variables

### `cpu_count`

Number of CPUs available. Works only on Linux and FreeBSD-like systems.

Can be overridden with `NCPU` environment variable.

This needs to be included in [[setting,import_environment]].

### `hostname`

Hostname (without domain). Can be overridden with `DOVECOT_HOSTNAME`
environment variable.

This needs to be included in [[setting,import_environment]].

### `os`

OS name reported by `uname()` call. (Similar to `uname -s` output.)

### `os-version`

OS version reported by `uname()` call. (Similar to `uname -r` output.)

## Process Variables

### `pid`

Current process ID.

### `uid`

Effective user ID of the current process.

### `gid`

Effective group ID of the current process.

## Distribution Variables

### `name`

Name of distributed package. (Default: `Dovecot`)

### `version`

Dovecot version.

### `support-url`

Support webpage set in Dovecot distribution. (Default:
https://www.dovecot.org/)

### `support-email`

Support email set in Dovecot distribution. (Default: `dovecot@dovecot.org`)

### `revision`

Short commit hash of Dovecot git source tree HEAD. (Same as the commit hash
reported in `dovecot --version`.)

## Time variables

### `unix`

Returns the current time as a `<seconds>.<nanoseconds>` UNIX timestamp
(for example `1749379200.123456789`). This is the starting point for the
[`epoch`](#list-of-filters), [`from_epoch`](#list-of-filters) and
[`date`](#list-of-filters) filters. These also work on UNIX timestamps coming
from any other variable, not just the current time:

```
# Current time as a UNIX timestamp with nanosecond precision:
%{time:unix}                                 -> 1749379200.123456789
# Current time in milliseconds:
%{time:unix | epoch('ms')}                   -> 1749379200123
# Format an arbitrary UNIX timestamp variable in UTC:
%{mytimestamp | date('%Y-%m-%d %H:%M:%S')}   -> 2025-06-08 10:40:00
# ...or in the local timezone:
%{mytimestamp | date('%H:%M', 'local')}
# Convert a millisecond timestamp from input and format it:
%{ms_timestamp | from_epoch('ms') | date('%Y-%m-%d')}
# Current time as an ISO 8601 / RFC 3339 string:
%{time:unix | iso8601}                        -> 2025-06-08T10:40:00Z
```

## User Variables

::: tip
See also:
* [Global Variables](#global-variables)
:::

Variables that work nearly everywhere where there is a username:

| Variable | Description |
| -------- | ----------- |
| `user` | Full username (e.g. user@domain) |
| `session` | Session ID for this client connection (unique for 9 years) |
| `auth_user` | SASL authentication ID (e.g. if master user login is done, this contains the master username). If username changes during authentication, this value contains the original username. Otherwise the same as `user`. |

## Mail Service User Variables

::: tip
See also:
* [Global Variables](#global-variables), and
* [User Variables](#user-variables).
:::

| Variable | Description |
| -------- | ----------- |
| `service` | imap, pop3, smtp, lda (and doveadm, etc.) |
| `local_ip` | local IP address |
| `remote_ip` | remote IP address |
| `local_port` | local port |
| `remote_port` | remote port |
| `userdb:<name>` | Return userdb extra field "name". |

## Mail User Variables

::: tip
See also:
* [Global Variables](#global-variables),
* [User Variables](#user-variables), and
* [Mail Service User Variables](#mail-service-user-variables).
:::

| Variable | Description |
| -------- | ----------- |
| `home` | home directory. Use of `~/` is better whenever possible. |
| `hostname` | Expands to the hostname setting. Overrides the global `hostname`. |

## Login Variables

::: tip
See also:
* [Global Variables](#global-variables), and
* [User Variables](#user-variables).
:::

| Variable | Description |
| -------- | ----------- |
| `protocol` | imap, pop3, smtp, lda (and doveadm, etc.)<br/>[[added,variables_login_variables_protocol]] Renamed from `service` variable. |
| `local_name` | TLS SNI hostname, if given. |
| `local_ip` | Local IP address. |
| `remote_ip` | Remote IP address. |
| `local_port` | Local port. |
| `remote_port` | Remote port. |
| `real_remote_ip` | Same as `remote_ip`, except in proxy setups contains the remote proxy's IP instead of the client's IP. |
| `real_local_ip` | Same as `local_ip`, except in proxy setups contains the local proxy's IP instead of the remote proxy's IP. |
| `real_remote_port` | Similar to `real_remote_ip` except for port instead of IP. |
| `real_local_port` | Similar to `real_local_ip` except for port instead of IP. |
| `mechanism` | [[link,sasl]], e.g., PLAIN. |
| `secured` | "TLS" with established SSL/TLS connections, "TLS handshaking", or "TLS [handshaking]: error text" if disconnecting due to TLS error. "secured" with secured connections (see: [[setting,ssl]]). Otherwise empty. |
| `ssl_security` | TLS session security string. If HAProxy is configured and it terminated the TLS connection, contains "(proxied)". |
| `ssl_ja3` | [[link,ssl_ja3]] composed from TLS Client Hello. |
| `ssl_ja3_hash` | MD5 hash from [[link,ssl_ja3]] composed from TLS Client Hello. |
| `ssl_client_cert_fp` | [[setting,ssl_peer_certificate_fingerprint_hash]] of client certificate. |
| `ssl_client_cert_pubkey_fp` | [[setting,ssl_peer_certificate_fingerprint_hash]] of client certificate public key. |
| `mail_pid` | PID for process that handles the mail session post-login. |
| `original_user` | Same as `user`, except using the original username the client sent before any changes by auth process. With master user logins (also with [[setting,auth_master_user_separator]] based logins),this contains only the original master username. |
| `listener` | Socket listener name as specified in config file, which accepted the client connection. |
| `owner_user` | For shared storage this is the `user` variable of the owner, otherwise it is the same as `user`.<br />[[added,variables_owner_user_added]] |
| `passdb:<name>` | Return passdb extra field "name". ASCII control characters and invalid UTF-8 bytes in the value are replaced with `?`. [[changed,login_passdb_variables_sanitized]] |
| `passdb:forward_<name>` | Used by proxies to pass on extra fields to the next hop, see [[link,auth_forward_fields]]. ASCII control characters and invalid UTF-8 bytes in the value are replaced with `?`. [[changed,login_passdb_variables_sanitized]] |

## Authentication Variables

::: tip
See also:
* [Global Variables](#global-variables), and
* [User Variables](#user-variables).
:::

| Variable | Description |
| -------- | ----------- |
| `protocol` | imap, pop3, smtp, lda (and doveadm, etc.)<br/>[[added,variables_auth_variables_protocol]] Renamed from `service` variable. |
| `domain_first` | For "username@domain_first@domain_last" style usernames.|
| `domain_last` | For "username@domain_first@domain_last" style usernames. |
| `local_name` | TLS SNI hostname, if given. |
| `local_ip` | Local IP address. |
| `remote_ip` | Remote IP address |
| `local_port` | Local port. |
| `remote_port` | Remote port. |
| `real_remote_ip` | Same as `remote_ip`, except in proxy setups contains the remote proxy's IP instead of the client's IP. |
| `real_local_ip` | Same as `local_ip`, except in proxy setups contains the local proxy's IP instead of the remote proxy's IP. |
| `real_remote_port` | Similar to `real_remote_ip` except for port instead of IP. |
| `real_local_port` | Similar to `real_local_ip` except for port instead of IP. |
| `client_pid` | Process ID of the authentication client. |
| `session_pid` | For user logins: The PID of the IMAP/POP3 process handling the session. |
| `mechanism` | [[link,sasl]], e.g., PLAIN. |
| `password` | Cleartext password from cleartext authentication mechanism. |
| `secured` | "TLS" with established SSL/TLS connections, "secured" with secured connections (see: [[setting,ssl]]). Otherwise empty. |
| `ssl_ja3_hash` | MD5 hash from JA3 string composed from TLS Client Hello. |
| `ssl_client_cert_fp` | [[setting,ssl_peer_certificate_fingerprint_hash]] of client certificate. |
| `ssl_client_cert_pubkey_fp` | [[setting,ssl_peer_certificate_fingerprint_hash]] of client certificate public key. |
| `cert` | "valid" if client had sent a valid client certificate, otherwise empty. |
| `login_user` | For master user logins: Logged in user@domain. |
| `master_user` | For master user logins: The master username. |
| `original_user` | Same as `user`, except using the original username the client sent before any changes by auth process. |
| `passdb:<name>` | Return passdb extra field "name". |
| `userdb:<name>` | Return userdb extra field "name". Note that this can also be used in passdbs to access any userdb_\* extra fields added by previous passdb lookups. |
| `client_id` | If [[setting,imap_id_retain]] is enabled this variable is populated with the client ID request as IMAP arglist. For directly logging the ID see the [[event,imap_id_received]] event. |
| `passdb:forward_<name>` | Used by proxies to pass on extra fields to the next hop, see [[link,auth_forward_fields]]. |
| `id` | Internal ID number of the current passdb/userdb. |
| `token` | [[deprecated,variables_oauth2_token_deprecated]] Use `access_token` instead. Only present in [[setting,oauth2_fields]]. [[added,variables_oauth2]] |
| `oauth2:<name>` | Return oauth2 field "name". This is only present in [[setting,oauth2_fields]]. |
| `access_token` | The OAuth2 bearer token. Only present in [[setting,oauth2_fields]], [[setting,oauth2_tokeninfo_url]] and [[setting,oauth2_introspection_url]]. In the two URL settings all expanded values are URL-escaped, see [[link,auth_oauth2_url_variables]]. [[added,oauth2_access_token_added]] |

## Conditionals

The following operators are supported:

| Operator | Explanation |
| -------- | ----------- |
| `==` | Numeric equality. |
| `!=` | Numeric inequality. |
| `<` | Numeric less than. |
| `<=` | Numeric less or equal. |
| `>` | Numeric greater than. |
| `>=` | Numeric greater or equal. |
| `eq` | String equality. |
| `ne` | String inequality. |
| `lt` | String less than. |
| `le` | String less or equal. |
| `gt` | String greater than. |
| `ge` | String greater or equal. |
| `*` | Wildcard match (mask on value2). |
| `!*` | Wildcard non-match (mask on value2). |
| `~` | Regular expression match (pattern on value2), see [[link,settings_regex]]. |
| `!~` | Regular expression non-match (pattern on value2), see [[link,settings_regex]]. |

Dovecot supports two kinds of conditional filters, the `if` and the `switch `filter.
The difference is that `if` can be used to do single comparison, and `switch` can do multiple comparisons.

::: warning
  Nested `if` or `switch` statements will not work. You also cannot chain `if` or `switch` in a pipeline to emulate this.
  If you need to do complicated `if` or `switch` statements, you should use [[link,auth_lua]] instead.

Examples:
```
# If %{user} is "testuser", return "INVALID". Otherwise return %{user} uppercased.
%{user | if ("=", "testuser, "invalid", user) | upper }

# Select subdomain for tenant
postmaster@%{switch(userdb:tenant, 'eq', 'one', 'one.com', 'two', 'two.com', 'default.com')}

# Or default to user variable's domain, if it's provided. Note the domain operator at the end since you can't use pipelines in values either.
postmaster@%{switch(userdb:tenant, 'eq', 'one', '@one.com', 'two', '@two.com', user) | domain | default('default.com')}

# Choose by limit.
%{switch(number, '<', 100, 'one', 200, 'two', 300, 'three', 'bigger')}
```

## Cryptography support

### Parameters

| Key                | Value                                                                           |
| ------------------ | --------------------------------------------------------------------------------|
| key                | The encryption key.                                                             |
| iv                 | Initialization vector.                                                          |
| salt               | Salt to use in PBKDF2 algorithm.                                                |
| hash               | Hash to use in PBKDF2. Defaults to `sha256`.                                    |
| rounds             | Number of rounds to use in PBKDF2. Defaults to 10 000, maximum 1 000 000.       |
| algorithm          | Encryption algorithm. Expects OpenSSL naming. Defaults to `aes-256-cbc`.        |
| raw                | When set to 1, will return encrypted result in raw output format. Default is 0. |

### Key, initialization vector and salt.

For legacy reasons, this function supports direct keying and salted keying.
In direct keying, the `key` and `iv` must be provided hex encoded, and must match the algorithm's requirements.

If `key` and `salt` are provided, then the actual encryption key and initialization vector are generated with [PBKDF2 algorithm](https://en.wikipedia.org/wiki/PBKDF2).

If only `key` is provided a random salt is generated. Random salt cannot be generated in raw mode, because it would not get stored,
so it must be always provided.

### Structured output format

Dovecot supports structured encrypted data.
If initialization vector is directly provided, the output syntax is `iv$data$`.
With salt based keying material generation, the format is `s=salt,r=rounds$data$`.
The output is text, also when the input is binary.

### Raw output format

If raw is used, the raw encryption result is emitted with no salt, rounds or IV included.

### Recommended usage

For best results, you should leave salt and IV management to Dovecot.

### Examples

```doveconf[dovecot.conf]
import_environment {
   SECRET_KEY = %{env:SECRET_KEY}
}
imapc {
  client_auth_password = "%{literal('s=3-?I&-a|,r=10000$e80e6ab3c18c0da69b20bf201eaf6269$') | decrypt(key=env:SECRET_KEY)}"
}
```

Stores imap client password securely so that it can be decrypted only if `SECRET_KEY` environment variable is provided.

To easily generate an encrypted value, you can use [[doveadm,user,user -e "%{literal('value') | encrypt(key='secret')}"]].

## Distinguished name attributes

The `dn_attr(name, nth)` filter parses its input as an [[rfc,4514]]
distinguished name (DN).

- Attributes are counted in certificate order: the comma-separated RDNs in
  reverse of the string order, and the attributes joined with `+` within one
  RDN in their written order.
- Type names match case-insensitively, except `uid`, `UID`, `mail` and `Mail`.
  These are four different types, and each matches only in exactly that case.
- `CN`, `L`, `ST`, `O`, `OU`, `C`, `street`, `DC`, `UID`, `uid`, `mail`,
  `Mail` and `emailAddress` also match by OID, such as `2.5.4.3` for `CN`.
- Values are unescaped and returned NFC normalized. A `#hex` value
  is decoded if it is a DER-encoded text string, such as UTF8String,
  PrintableString, IA5String or BMPString.
- The filter fails if:
  - there is no such attribute,
  - the input is not a valid DN or is binary,
  - the value is a `#hex` value that is not a DER-encoded text string,
  - the value contains ASCII control characters or U+FFFD, which also stands for
    an escaped NUL or invalid UTF-8.

For `CN=user,OU=team,OU=people,O=example`, `dn_attr('OU')` returns `people`
and `dn_attr('OU', -1)` returns `team`.
