---
layout: doc
title: Dict Protocol
dovecotlinks:
  dict_protocol: Dovecot dict protocol
---

# Dovecot Dict Protocol

::: info
This document describes Dovecot Dict protocol v4.1.
:::

Dovecot's dict protocol is a line based protocol between the dict client and
server processes. The dict server receives lines containing commands and
responds to the client with results. Each line ends with an LF character and
the maximum line the client is allowed to send a command is 65536 (64KB of data).
There is no maximum length enforced for dict server's response.

Each command is in format:

```
<command short name><parameters separated with TAB>
```

The command short name is a single character and the rest of the line
containing the command parameters are followed immediately without any
whitespace in between.

Commands available in dict protocol and their corresponding short name:

| Command | Command Short Name |
| ------- | ------------------ |
| `HELLO` | `H` |
| `LOOKUP` | `L` |
| `ITERATE` | `I` |
| `BEGIN` | `B` |
| `COMMIT` | `C` |
| `ROLLBACK` | `R` |
| `SET` | `S` |
| `UNSET` | `U` |
| `ATOMIC_INC` | `A` |
| `TIMESTAMP` | `T` |

The reply from dict server is in the same format.

```
<result short status>(<optional extra values separated with TAB>)
```

Result statuses relevant for each command and their corresponding short name
explained in each command section.

Command parameters and extra result values are tab-escaped using the dovecot's
generic tab-escaping. Escaping is described in more details in
[[link,design_auth_protocol]].

After responses to certain commands, an execution duration summary line is also
sent to the client containing timestamp information about how long the command
took to finish. The commands that trigger this timestamp response are `LOOKUP`,
`ITERATE`, and `COMMIT`. Format of this line is as follows:

```
TAB<start sec>TAB<start usec>TAB<end sec>TAB<end usec>
```

Where the unix timestamp is `<sec>.<usec>` for each pair.

The connection starts by the client sending a `HELLO` message. The message
contains the initial handshake information.

```
C: H<major>TAB<minor>TAB<value type>TAB<obsolete user>TAB<dict name>
```

::: info
In older dict protocol versions, `user` was included in the initial handshake
but it's currently not used and the field is empty.
:::

The server validates the client's protocol version and checks that the
requested dictionary is configured. If validation fails (unsupported major
version, unconfigured dictionary name, or malformed message), the server
closes the connection. Otherwise the server accepts the handshake and the
client proceeds to send commands immediately — no response is sent by the
server for the `HELLO` command.

Currently, Dovecot's client and server check that they support the same major
version number. Minor version is not currently checked and can differ between
client and server.

The minor version is `1` since protocol v4.1, which adds the optional
[trace context](#trace-context) fields.

Other dict commands and their line format is described as follows.

## `LOOKUP` Command

Used to lookup a key value from dict.

```
C: L<key>TAB<user>[TAB<trace id>TAB<parent span id>]
```

| Result Status | Status Short Name | Description |
| ------------- | ----------------- | ----------- |
| `OK` | `O` | Lookup was performed successfully and there was a single value for the key. Value is then appended to the response line. |
| `MULTI_OK` | `M` | Lookup was successful and returned multiple values. Each value is tab-escaped individually, then joined with tabs. The entire joined string is then tab-escaped once more so it appears as a single parameter in the protocol. To recover the values, the client must first unescape the parameter to restore the tab-separated structure, then split the result by tabs and unescape each individual value. |
| `NOTFOUND` | `N` | Lookup was performed successfully but no value was found with this key. |
| `FAIL` | `F` | Lookup failed due to an error. A tab-escaped error string is appended to the response line. |

## `ITERATE` Command

Used to iterate over a key path.

```
C: I<flags>TAB<max rows>TAB<path>TAB<user>[TAB<trace id>TAB<parent span id>]
```

The iteration flag is a integer with following options, which can be `OR`ed
together.

| Flag | Value | Description |
| ---- | ----- | ----------- |
| `RECURSE` | `0x01` | Recurse to all the sub-hierarchies |
| `SORT_BY_KEY` | `0x02` | Sort returned results by key |
| `SORT_BY_VALUE` | `0x04` | Sort returned results by value |
| `NO_VALUE` | `0x08` | Don't return values, only keys |
| `EXACT_KEY` | `0x10` | Don't recurse at all. This is basically the same as LOOKUP command but it will return all of the rows instead of only the first one. |
| `FLAG_ASYNC` | `0x20` | Perform iteration asynchronously |

Possible responses include:

| Result Status | Status Short Name | Description |
| ------------- | ----------------- | ----------- |
| `OK` | `O` | Iteration was done successfully. Note that for each key-value pair A separate OK status is appended to the response line with the key following immediately and all values associated to it joined with tabs. |
| `FAIL` | `F` | Iteration failed due to an error. A tab-escaped error string is appended to the response line. |
| `ITER_FINISHED` | `<empty line>` | Iteration completed. This is sent after all key value pairs are added to the response. |

## `BEGIN` Command

Begins a dict transaction with the given ID.

```
C: B<id>TAB<user>TAB<expire secs>[TAB<trace id>TAB<parent span id>]
```

The `<expire secs>` field is `0` if the transaction has no expiration.

::: warning
The trace fields of `BEGIN` come after `<expire secs>`, not after `<user>`.
A server of an older version reads the third field as `<expire secs>` and
fails the transaction if it isn't a number.
:::

Note that transactions commands don't have replies with the exception of `COMMIT`.
After a transaction is successfully started, transaction operations i.e.
`SET`, `UNSET`, `ATOMIC_INC`, and `TIMESTAMP` can be used.

## `COMMIT` Command

Commit the transaction corresponding to the given ID.

```
C: C<transaction id>[TAB<flag>...]
```

Note that the transaction is looked up from the ID so no username is required.

Optional flags can be added after the transaction ID, each separated by a
TAB:

| Flag | Description |
| ---- | ----------- |
| `non-atomic` | [[added,dict_protocol_non_atomic_added]] The transaction doesn't need to be atomic. If the commit fails, it's acceptable that only some of the transaction's changes have been written. Currently only dict-sql with Cassandra driver does anything with this: the transaction is committed as an `UNLOGGED` batch instead of a `LOGGED` batch. |

Possible responses include:

| Result Status | Status Short Name | Description |
| ------------- | ----------------- | ----------- |
| `OK` | `O` | Commit was done successfully and all transaction operations completed. |
| `NOTFOUND` | `N` | Transaction ID specified in the commit was not found. |
| `WRITE_UNCERTAIN` | `W` | The transaction may or may not have succeeded (e.g. a write timeout occurred or the connection to dict driver was closed by the backend server). A tab-escaped error string is appended to the response line. |
| `FAIL` | `F` | Iteration failed due to an error. A tab-escaped error string is appended to the response line. |

## `ROLLBACK` Command

Rollback changes made in the transaction.

```
C: R<transaction id>
```

## `SET` Command

Set a value for the given key.

```
C: S<transaction id>TAB<key>TAB<value>
```

## `UNSET` Command

Unset a record in the dictionary given the key.

```
C: U<transaction id>TAB<key>
```

## `ATOMIC_INC` Command

Atomically increment numeric value of a key with the given increment value.
Note that the value is changed when transaction is being committed, so it's not
known beforehand what the value will become. The value is updated only
if it already exists.

```
C: A<transaction id>TAB<key>TAB<increment>
```

## `TIMESTAMP` Command

Set the unix timestamp for the given transaction. Note that this will set the
timestamp for the entire transaction. This must be set before any changes are
done and can't be changed afterwards. Currently only dict-sql with Cassandra
driver does anything with this.

```
C: T<transaction id>TAB<sec>TAB<nsec>
```

## Trace Context

[[added,trace_context_added]] The `LOOKUP`, `ITERATE` and `BEGIN` commands
can have two optional fields at the end of the line, after all the other
fields:

| Field | Description |
| ----- | ----------- |
| `<trace id>` | The trace id of the client's operation, 32 hexadecimal characters. An empty field means that there is no trace. |
| `<parent span id>` | The id of the client's span that is the parent of the server's spans, 16 hexadecimal characters. May be empty. |

The client sends the fields only if its event has a trace id, so a client
without a trace sends the same lines as before. A server that doesn't know
the fields ignores them.

The server continues the trace of the command: its events and the events of
the dict it proxies to belong to the trace, with the given span as the
parent. If the command has no valid trace id, the server generates a new trace
id for it. An invalid trace id or span id is ignored and the command is served
as if the fields were not sent.

The trace of `BEGIN` is used for the whole transaction. The `SET`, `UNSET`,
`ATOMIC_INC`, `TIMESTAMP`, `COMMIT` and `ROLLBACK` commands don't have the
fields, and the server never generates a new trace for them.

See [[link,event_export_opentelemetry]] for more information about traces.
